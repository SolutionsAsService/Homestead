/*
  TrumpOrHitlerQuote: RFID quote guessing game.
  Tapping any card shows a random quote from one of two hard-coded lists (long
  quotes are paged, 3 s per page); after at least 5 s an RGB LED gives the answer
  (green = Trump, red = Hitler) for 2 s, then the sketch is ready again. The tag
  is only a button: its UID is not read. The quotes are unverified (see below).
  Board: ESP32. No WiFi.
  Wiring: OLED SSD1306 128x32 I2C 0x3C on SDA GPIO21, SCL GPIO22.
    RC522: SDA(CS) GPIO5, RST GPIO4, SCK 18, MISO 19, MOSI 23 (default SPI), 3.3V.
    RGB LED, common cathode, resistor each: R GPIO25, G GPIO26, B GPIO27.
    A0 (unconnected analog pin) seeds the random generator. See ../README.md.
  Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306, MFRC522.
*/
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MFRC522.h>

// OLED display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// RFID RC522 settings
#define RST_PIN 4   // RC522 RST on GPIO4 (GPIO2 is a boot strapping pin)
#define SS_PIN  5
MFRC522 mfrc522(SS_PIN, RST_PIN);

// RGB LED pins (common cathode assumed; use a resistor per colour).
// Not GPIO12/15 (boot strapping pins). Must match ../README.md.
#define RED_PIN   25
#define GREEN_PIN 26
#define BLUE_PIN  27

// Quotes arrays.
// NOTE: none of these has a checked source, date or venue in this file; treat
// them as unverified. A line often attributed to Goebbels ("If you tell a big
// enough lie...") was removed because that attribution is disputed.
const char* trumpQuotes[] = {
  "I will be the greatest jobs president that God ever created.",
  "I have a great relationship with the blacks. I've always had a great relationship with the blacks.",
  "I know words, I have the best words."
};

const char* hitlerQuotes[] = {
  "The great masses of the people will more easily fall victims to a big lie than to a small one.",
  "He alone, who owns the youth, gains the future."
};

// A 128x32 OLED shows 4 lines of 21 chars = 84 chars, so long quotes are split
// into pages of CHARS_PER_PAGE characters shown PAGE_MS each.
const int CHARS_PER_PAGE = 84;
const unsigned long PAGE_MS = 3000;
const unsigned long MIN_QUOTE_MS = 5000;   // quote time before the LED answer
const unsigned long LED_MS = 2000;         // LED time before returning to ready

// State machine (no blocking delays): 0 idle, 1 showing quote, 2 LED on
int state = 0;
int speaker = 0;                 // 0 = Trump, 1 = Hitler
const char* quote = "";
int quotePages = 1;
int currentPage = 0;
unsigned long stateStart = 0;

void setup() {
  Serial.begin(115200);

  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;) delay(1000);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("RFID System Ready");
  display.display();

  // Initialize SPI for RFID module
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("RFID reader initialized");

  // Initialize RGB LED pins
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  turnOffLEDs();
  
  // Initialize random seed
  randomSeed(analogRead(A0));
}

void loop() {
  unsigned long now = millis();

  if (state == 0) {
    // The tag is only a "button": its UID is not read or used.
    if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) {
      return;
    }
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();

    // Pick a random speaker and quote, then show the first page
    speaker = random(2); // 0 for Trump, 1 for Hitler
    pickQuote(speaker);
    currentPage = 0;
    showQuotePage();
    stateStart = now;
    state = 1;
  } else if (state == 1) {
    // Advance pages while the quote is long
    int page = (int)((now - stateStart) / PAGE_MS);
    if (page >= quotePages) page = quotePages - 1;
    if (page != currentPage) {
      currentPage = page;
      showQuotePage();
    }
    // Show the answer once the whole quote was shown (at least MIN_QUOTE_MS)
    unsigned long quoteMs = (unsigned long)quotePages * PAGE_MS;
    if (quoteMs < MIN_QUOTE_MS) quoteMs = MIN_QUOTE_MS;
    if (now - stateStart >= quoteMs) {
      lightUpLED(speaker);
      stateStart = now;
      state = 2;
    }
  } else {
    if (now - stateStart >= LED_MS) {
      resetDisplay();
      turnOffLEDs();
      state = 0;
    }
  }
}

void pickQuote(int who) {
  if (who == 0) { // Trump quote
    quote = trumpQuotes[random(0, sizeof(trumpQuotes) / sizeof(trumpQuotes[0]))];
  } else {        // Hitler quote
    quote = hitlerQuotes[random(0, sizeof(hitlerQuotes) / sizeof(hitlerQuotes[0]))];
  }
  int len = strlen(quote);
  quotePages = (len + CHARS_PER_PAGE - 1) / CHARS_PER_PAGE;
  if (quotePages < 1) quotePages = 1;
}

// Draws page currentPage of the current quote (up to 84 characters).
void showQuotePage() {
  char buf[CHARS_PER_PAGE + 1];
  int len = strlen(quote);
  int start = currentPage * CHARS_PER_PAGE;
  int n = len - start;
  if (n < 0) n = 0;
  if (n > CHARS_PER_PAGE) n = CHARS_PER_PAGE;
  memcpy(buf, quote + start, n);
  buf[n] = '\0';

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(buf);
  display.display();
}

void lightUpLED(int who) {
  // Plain on/off, so digitalWrite works on both core 2.x and 3.x (analogWrite is core 3 only)
  if (who == 0) {
    // Green for Trump
    digitalWrite(RED_PIN, LOW);
    digitalWrite(GREEN_PIN, HIGH);
    digitalWrite(BLUE_PIN, LOW);
  } else {
    // Red for Hitler
    digitalWrite(RED_PIN, HIGH);
    digitalWrite(GREEN_PIN, LOW);
    digitalWrite(BLUE_PIN, LOW);
  }
}

void turnOffLEDs() {
  digitalWrite(RED_PIN, LOW);
  digitalWrite(GREEN_PIN, LOW);
  digitalWrite(BLUE_PIN, LOW);
}

void resetDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("RFID System Ready");
  display.display();
}
