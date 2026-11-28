/*
  BasicNameGen: RFID fantasy name generator.
  Each time a card is tapped, shows a random prefix+middle+suffix name on the OLED
  for 3 s, then the ready message. The name is random; the card UID is not used.
  Board: ESP32. No WiFi.
  Wiring: OLED SSD1306 128x32 I2C 0x3C on SDA GPIO21, SCL GPIO22.
    RC522: SDA(CS) GPIO5, RST GPIO4, SCK 18, MISO 19, MOSI 23 (default SPI), 3.3V.
    A0 (unconnected analog pin) seeds the random generator. See ../README.md.
  Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306, MFRC522.
  Limits: a card tapped during the 3 s message is ignored.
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

// Fantasy name components
const char* namePrefixes[] = {
  "Aer", "Drak", "Eld", "Gor", "Thal", "Xan", "Zar", "Mor", "Syl", "Val", "Orin", "Krev", "Fael"
};
const char* nameMiddles[] = {
  "dor", "gath", "ion", "mir", "thas", "zar", "lun", "grim", "rith", "mon", "rik", "vell", "dorn"
};
const char* nameSuffixes[] = {
  "ian", "os", "ael", "eth", "orn", "ix", "ul", "an", "ar", "en", "is", "on", "ius"
};

// Show the name for this long without blocking the loop
const unsigned long SHOW_MS = 3000;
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
  display.setCursor(0, 0);
  display.print("Fantasy Name Gen Ready");
  display.display();

  // Initialize SPI for RFID module
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("RFID reader initialized");

  // Random seed initialization
  randomSeed(analogRead(A0));
}

void loop() {
  // Clear the name after SHOW_MS; cards tapped while it is showing are ignored
  if (showing) {
    if ((long)(millis() - showUntil) >= 0) {
      resetDisplay();
      showing = false;
    }
    return;
  }

  // Look for a new RFID card
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  // Generate and display a random fantasy name
  generateFantasyName();
  mfrc522.PICC_HaltA();        // done with this card
  mfrc522.PCD_StopCrypto1();
  showing = true;
  showUntil = millis() + SHOW_MS;
}

void generateFantasyName() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);

  // Generate a random name using prefix, middle, and suffix
  String name = String(namePrefixes[random(sizeof(namePrefixes) / sizeof(namePrefixes[0]))]) +
                String(nameMiddles[random(sizeof(nameMiddles) / sizeof(nameMiddles[0]))]) +
                String(nameSuffixes[random(sizeof(nameSuffixes) / sizeof(nameSuffixes[0]))]);

  display.print("Name: ");
  display.print(name);
  display.display();
}

void resetDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("Fantasy Name Gen Ready");
  display.display();
}
