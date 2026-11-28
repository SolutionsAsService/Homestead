/*
  BlockchainRCP: RFID tag log on an OLED (a plain list, NOT a real blockchain:
  there are no hashes or links between entries, and the list is lost on reset).
  Each scanned RC522 tag UID is appended as a numbered entry; the OLED scrolls
  through the most recent MAX_BLOCKS entries (older ones are dropped) and jumps
  to the newest entry after each scan. A green LED lights for 2 s per scan.
  Board: ESP32. No WiFi.
  Wiring: OLED SSD1306 128x32 I2C 0x3C on SDA GPIO21, SCL GPIO22.
    RC522 SDA(CS) GPIO5, RST GPIO4, SCK 18, MISO 19, MOSI 23 (default SPI), 3.3V.
    RGB LED (common cathode, add resistors) R GPIO25, G GPIO26, B GPIO27.
  Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306, MFRC522.
  Limits: the UID is only logged, never checked; a UID can be cloned.
*/
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MFRC522.h>

// OLED display settings (128x32)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
#define OLED_ADDRESS  0x3C  // Common OLED I2C address
#define OLED_SDA      21
#define OLED_SCL      22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// RFID RC522 settings (RST moved off GPIO2, a boot strapping pin)
#define RFID_SS_PIN 5   // SDA (CS)
#define RFID_RST_PIN 4  // RST
MFRC522 mfrc522(RFID_SS_PIN, RFID_RST_PIN);

// Keyes RGB LED settings (moved off GPIO12, a boot strapping pin)
#define LED_RED_PIN   25
#define LED_GREEN_PIN 26
#define LED_BLUE_PIN  27

// Tag log: only the newest MAX_BLOCKS entries are kept, so memory stays bounded
#define MAX_BLOCKS 12
String blocks[MAX_BLOCKS];  // tag UIDs, oldest first
int blockLen = 0;           // entries stored
int firstBlockNo = 1;       // number of blocks[0]; entry 1 is the Genesis block

// Variables for scrolling text on OLED
#define MAX_SCROLL_LINES 50
String scrollLines[MAX_SCROLL_LINES]; // wrapped lines (title + entries)
int totalScrollLines = 0;  // Number of lines stored
int scrollOffset = 0;      // Current scroll offset
unsigned long lastScrollTime = 0;
const unsigned long scrollInterval = 2000; // scroll update every 2 seconds
const int visibleLines = 4;  // With 32px height and text size 1, we have 4 lines
const int lineChars = 21;    // 21 chars * 6 px = 126 px, fits 128 px at x = 0

// Non-blocking scan feedback: 0 idle, 1 showing the scanned tag, 2 LED on
int phase = 0;
unsigned long phaseUntil = 0;
String pendingTag = "";

void pushBlock(const String& tag) {
  if (blockLen == MAX_BLOCKS) {          // drop the oldest entry
    for (int i = 0; i < MAX_BLOCKS - 1; i++) blocks[i] = blocks[i + 1];
    blockLen--;
    firstBlockNo++;
  }
  blocks[blockLen++] = tag;
}

// Rebuilds the wrapped display lines from the stored entries.
void updateScrollLines() {
  int index = 0;
  scrollLines[index++] = "Tag log (" + String(firstBlockNo + blockLen - 1) + " blocks)";
  scrollLines[index++] = "---------------------";
  for (int b = 0; b < blockLen; b++) {
    String line = "#" + String(firstBlockNo + b) + " " + blocks[b];
    for (int start = 0; start < (int)line.length() && index < MAX_SCROLL_LINES; start += lineChars) {
      int end = start + lineChars;
      if (end > (int)line.length()) end = line.length();
      scrollLines[index++] = line.substring(start, end);
    }
  }
  totalScrollLines = index;
  // Jump to the end so the newest entries are visible
  scrollOffset = (totalScrollLines > visibleLines) ? totalScrollLines - visibleLines : 0;
}

// Displays a "page" (visibleLines lines) from the scrollLines array, starting at scrollOffset.
void displayScrollPage() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);   // 4 lines of 8 px fill the 32 px height exactly

  for (int i = 0; i < visibleLines; i++) {
    int lineIndex = scrollOffset + i;
    if (lineIndex < totalScrollLines) {
      display.println(scrollLines[lineIndex]);
    }
  }
  display.display();
}

// Adds a new block to the log and updates the display lines.
void addBlock(const String& tagID) {
  pushBlock(tagID);
  updateScrollLines();
  displayScrollPage();
}

// Checks for RFID tag scans and starts the (non-blocking) feedback sequence.
void checkRFID() {
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    String tagID = "";
    // Build tagID string from UID bytes
    for (byte i = 0; i < mfrc522.uid.size; i++) {
      if (mfrc522.uid.uidByte[i] < 0x10) tagID += "0";
      tagID += String(mfrc522.uid.uidByte[i], HEX);
    }
    tagID.toUpperCase();

    // Halt RFID processing for this card right away
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();

    // Immediately display the scanned tag
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("RFID Scanned:");
    display.println("Tag: " + tagID);
    display.display();

    pendingTag = tagID;
    phase = 1;
    phaseUntil = millis() + 1000;   // show the tag for 1 s, then log it
  }
}

// Advances the scan feedback without blocking the loop.
void updatePhase() {
  if (phase == 1 && (long)(millis() - phaseUntil) >= 0) {
    addBlock(pendingTag);
    // Light up the LED green to indicate success
    digitalWrite(LED_RED_PIN, LOW);
    digitalWrite(LED_GREEN_PIN, HIGH);
    digitalWrite(LED_BLUE_PIN, LOW);
    phase = 2;
    phaseUntil = millis() + 2000;   // hold the green light for 2 s
    lastScrollTime = millis();
  } else if (phase == 2 && (long)(millis() - phaseUntil) >= 0) {
    digitalWrite(LED_GREEN_PIN, LOW);
    phase = 0;
  }
}

void setup() {
  Serial.begin(115200);

  // Initialize LED pins
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_BLUE_PIN, OUTPUT);
  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_BLUE_PIN, LOW);

  // Initialize I2C for OLED and OLED itself
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED allocation failed");
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.display();

  // Initialize RFID module via SPI
  SPI.begin();
  mfrc522.PCD_Init();

  // Set up initial log display with the Genesis entry
  pushBlock("Genesis Block");
  updateScrollLines();
  scrollOffset = 0;
  displayScrollPage();
  lastScrollTime = millis();
}

void loop() {
  updatePhase();

  // Only scan and scroll while no scan feedback is on screen
  if (phase != 0) return;

  // Check for RFID scans
  checkRFID();

  // Update scroll offset if enough time has passed
  if (phase == 0 && millis() - lastScrollTime > scrollInterval) {
    // Only scroll if total lines exceed the visible lines
    if (totalScrollLines > visibleLines) {
      scrollOffset++;
      if (scrollOffset > totalScrollLines - visibleLines) {
        scrollOffset = 0;
      }
      displayScrollPage();
    }
    lastScrollTime = millis();
  }
}
