/*
  AccessGranted: RFID UID allow-list demo.
  Reads a card with an MFRC522 and shows "Access Granted" on the OLED only if its
  UID is in ALLOWED_UIDS, otherwise "Access Denied" (3 s, then "RFID Ready"). The
  list is EMPTY by default, so every card is denied until you add your own UID.
  WARNING: a card UID is NOT a secret and can be read and cloned (writable "magic"
  tags copy it). This is a demo, not real access control; do not guard anything
  valuable with it. Use authenticated sectors or challenge-response cards instead.
  Board: ESP32. No WiFi.
  Wiring: OLED SSD1306 128x32 I2C 0x3C on SDA GPIO21, SCL GPIO22.
    RC522: SDA(CS) GPIO5, RST GPIO4, SCK 18, MISO 19, MOSI 23 (default SPI), 3.3V.
  Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306, MFRC522.
  Limits: a card tapped during the 3 s message is ignored.
*/
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MFRC522.h>
#include <Fonts/FreeSans9pt7b.h>

// OLED display settings for a 128x32 mini OLED
#define SCREEN_WIDTH 128 
#define SCREEN_HEIGHT 32 
#define OLED_RESET    -1   // Not used on many mini OLEDs
#define SCREEN_ADDRESS 0x3C // I2C address for the OLED

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// RFID RC522 settings
#define RST_PIN 4  // RFID module Reset pin connected to GPIO4 (GPIO2 is a boot strapping pin)
#define SS_PIN  5  // RFID module SDA (CS) connected to GPIO5
MFRC522 mfrc522(SS_PIN, RST_PIN); // Create MFRC522 instance

// ---------------------------------------------------------------------------
// ALLOW-LIST. Empty by default, so EVERY card is shown "Denied" until you add
// your own. Tap a card, read "Card UID: ..." on the Serial Monitor (115200),
// then add it here, e.g.   { 4, { 0xDE, 0xAD, 0xBE, 0xEF } },
// (len = number of UID bytes: 4, 7 or 10). Entries with len 0 are ignored.
// ---------------------------------------------------------------------------
struct AllowedUid { byte len; byte bytes[10]; };
const AllowedUid ALLOWED_UIDS[] = {
  { 0, { 0 } }   // placeholder, never matches; replace or add entries above this line
};

const unsigned long SHOW_MS = 3000;   // how long the result stays on screen
bool showing = false;
unsigned long showUntil = 0;

bool uidAllowed() {
  for (size_t n = 0; n < sizeof(ALLOWED_UIDS) / sizeof(ALLOWED_UIDS[0]); n++) {
    const AllowedUid &a = ALLOWED_UIDS[n];
    if (a.len == 0 || a.len != mfrc522.uid.size) continue;
    if (memcmp(a.bytes, mfrc522.uid.uidByte, a.len) == 0) return true;
  }
  return false;
}

void showIdle() {
  display.clearDisplay();
  display.setFont(&FreeSans9pt7b);
  display.setCursor(0, 20);
  display.print("RFID Ready");
  display.display();
}

void showResult(bool granted) {
  display.clearDisplay();
  display.setFont(&FreeSans9pt7b);
  display.setCursor(0, 15);
  display.print("Access");
  display.setCursor(0, 30);
  display.print(granted ? "Granted" : "Denied");
  display.display();
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 2000);  // wait briefly for a serial monitor (USB-CDC boards)
  
  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;) delay(1000);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  showIdle();
  
  // Initialize SPI for RFID module and then the RFID reader
  SPI.begin();  
  mfrc522.PCD_Init();
  Serial.println("RFID reader initialized");
}

void loop() {
  // Return to the idle message after SHOW_MS; cards tapped meanwhile are ignored
  if (showing) {
    if ((long)(millis() - showUntil) >= 0) {
      showIdle();
      showing = false;
    }
    return;
  }

  // Look for a new RFID card
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }
  
  // Select one of the cards
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }
  
  // Compare the UID with the allow-list and show the result
  bool granted = uidAllowed();
  showResult(granted);
  
  // Print UID to Serial Monitor (so you can copy it into ALLOWED_UIDS)
  Serial.print("Card UID:");
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    Serial.print(" ");
    if (mfrc522.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
  }
  Serial.println(granted ? "  -> granted" : "  -> denied");
  
  // Halt the current card and stop encryption
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  
  showing = true;
  showUntil = millis() + SHOW_MS;
}
