/*
  ImprovedFantasyNameGen: RFID two-part fantasy name generator.
  Each time a card is tapped, shows a random first and last name on two OLED lines
  for 5 s and prints the card UID to Serial (115200 baud). The name is random;
  the UID does not influence it.
  Board: ESP32. No WiFi.
  Wiring: OLED SSD1306 128x32 I2C 0x3C on SDA GPIO21, SCL GPIO22.
    RC522: SDA(CS) GPIO5, RST GPIO4, SCK 18, MISO 19, MOSI 23 (default SPI), 3.3V.
    A0 (unconnected analog pin) seeds the random generator. See ../README.md.
  Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306, MFRC522.
  Limits: a card tapped during the 5 s message is ignored.
*/
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MFRC522.h>

// OLED display settings for a 128x32 mini OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// RFID RC522 settings
#define RST_PIN 4   // RC522 RST on GPIO4 (GPIO2 is a boot strapping pin)
#define SS_PIN  5
MFRC522 mfrc522(SS_PIN, RST_PIN);

// Fantasy name components
const char* firstPrefixes[] = {
  "Aer", "Drak", "Eld", "Gor", "Thal", "Xan", "Zar", "Mor", "Syl", "Val", "Orin", "Krev", "Fael"
};
const char* firstSuffixes[] = {
  "ion", "dor", "an", "en", "ar", "us", "iel", "or", "ith", "ius"
};

const char* lastPrefixes[] = {
  "Storm", "Shadow", "Iron", "Moon", "Frost", "Night", "Dawn", "Stone", "Wolf", "Dragon", "Silver", "Golden", "Blood"
};
const char* lastSuffixes[] = {
  "blade", "singer", "runner", "breaker", "watcher", "ward", "keeper", "forge", "heart", "bane", "song", "helm", "crest"
};

String generateFantasyName() {
  // Generate first name
  int fp = random(0, sizeof(firstPrefixes) / sizeof(firstPrefixes[0]));
  int fs = random(0, sizeof(firstSuffixes) / sizeof(firstSuffixes[0]));
  String firstName = String(firstPrefixes[fp]) + String(firstSuffixes[fs]);
  
  // Generate last name
  int lp = random(0, sizeof(lastPrefixes) / sizeof(lastPrefixes[0]));
  int ls = random(0, sizeof(lastSuffixes) / sizeof(lastSuffixes[0]));
  String lastName = String(lastPrefixes[lp]) + String(lastSuffixes[ls]);
  
  return firstName + " " + lastName;
}

// Show the name for this long without blocking the loop
const unsigned long SHOW_MS = 5000;
bool showing = false;
unsigned long showUntil = 0;

void setup() {
  Serial.begin(115200);
  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(2, 2);
  display.print("RFID Fantasy Name Gen Ready");
  display.display();
  
  // Initialize SPI for RFID module and the RFID reader
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("RFID reader initialized");
  
  // Seed random generator using analog read (unconnected analog pin)
  randomSeed(analogRead(A0));
}

void loop() {
  // Return to the idle message after SHOW_MS; cards tapped meanwhile are ignored
  if (showing) {
    if ((long)(millis() - showUntil) >= 0) {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.print("RFID Fantasy Name Gen Ready");
      display.display();
      showing = false;
    }
    return;
  }

  // Look for a new RFID card
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }
  
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }
  
  // Generate a random fantasy name and display it
  String fullName = generateFantasyName();
  displayFantasyName(fullName);
  
  // Optionally, print UID to Serial Monitor
  Serial.print("Card UID:");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    Serial.print(" ");
    if (mfrc522.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
  }
  Serial.println();
  
  // Halt the card and stop encryption
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  
  // Keep the name on screen for SHOW_MS (cleared by the check at the top of loop)
  showing = true;
  showUntil = millis() + SHOW_MS;
}

void displayFantasyName(String name) {
  // Clear the display and prepare for two-line output
  display.clearDisplay();
  display.setTextSize(1);
  
  // Find the space in the name (first name and last name separator)
  int spaceIndex = name.indexOf(' ');
  String firstName = name.substring(0, spaceIndex);
  String lastName = name.substring(spaceIndex + 1);
  
  // Display first name on the first line
  display.setCursor(4, 2);
  display.print(firstName);
  // Display last name on the second line (approx. 16 pixels down)
  display.setCursor(4, 18);
  display.print(lastName);
  display.display();
}
