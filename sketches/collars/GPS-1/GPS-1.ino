/*
  GPS-1: show GPS latitude/longitude on an OLED.
  Reads NMEA sentences from a NEO-6M style GPS module with TinyGPSPlus and prints
  the position on a 128x32 SSD1306 OLED, refreshed once a second.
  Board: ESP32 (uses hardware UART2, so no SoftwareSerial library is needed).
  Wiring: GPS TX -> GPIO16 (ESP32 RX2), GPS RX -> GPIO17 (ESP32 TX2), 9600 baud,
    GPS VCC/GND per your module; OLED I2C 0x3C on SDA GPIO21, SCL GPIO22.
  Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306, TinyGPSPlus
    (by Mikal Hart; may be listed as "TinyGPSPlus"). Wire comes with the core.
  Limits: GPIO16/17 are used by PSRAM on WROVER boards; pick other pins there.
    A position older than 5 s is shown as "No GPS Fix" (stale fix).
*/
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <TinyGPSPlus.h>

// OLED Display settings for a 128x32 mini OLED
#define SCREEN_WIDTH 128 
#define SCREEN_HEIGHT 32 
#define OLED_RESET    -1   // Not used for many mini OLEDs
#define SCREEN_ADDRESS 0x3C // Common I2C address

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// GPS Module (Neo-6M) settings
#define RXPin 16   // Connect GPS TX to ESP32 GPIO16 (RX)
#define TXPin 17   // Connect GPS RX to ESP32 GPIO17 (TX)
#define GPSBaud 9600

// GPS on the ESP32's hardware UART2 (Serial2); no SoftwareSerial needed
TinyGPSPlus gps;
unsigned long lastDisplay = 0;

void setup() {
  Serial.begin(115200);
  Serial2.begin(GPSBaud, SERIAL_8N1, RXPin, TXPin);

  // Initialize the OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);  // Halt if display initialization fails
  }
  
  display.clearDisplay();
  display.setTextSize(1); // Small text for one-line display
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Waiting for GPS...");
  display.display();
}

void loop() {
  // Read incoming data from the GPS module on Serial2
  while (Serial2.available() > 0) {
    gps.encode(Serial2.read());
  }
  // Redraw once a second (also shows the stale/no-fix state when data stops)
  if (millis() - lastDisplay >= 1000) {
    lastDisplay = millis();
    displayGPSData();
  }
}

void displayGPSData() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  
  // isValid() stays true after a fix is lost, so also require a recent update
  if (gps.location.isValid() && gps.location.age() < 5000) {
    display.print("Lat: ");
    display.print(gps.location.lat(), 6);
    display.setCursor(0, 10);
    display.print("Lon: ");
    display.print(gps.location.lng(), 6);
  } else {
    display.print("No GPS Fix");
    if (millis() > 5000 && gps.charsProcessed() < 10) {
      display.setCursor(0, 10);
      display.print("No data: check wiring");
    }
  }
  
  display.display();
}
