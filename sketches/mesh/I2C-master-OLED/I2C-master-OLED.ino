// I2C-master-OLED: scans I2C addresses 0x08-0x77 once per second and shows the number of devices (the OLED at
// 0x3C is not counted) and their addresses on an SSD1306 128x32 OLED and on Serial.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x).
// Wiring:   OLED and the devices to scan on SDA GPIO21, SCL GPIO22 (default Wire pins).
// Libraries (Library Manager): "Adafruit GFX Library", "Adafruit SSD1306". Wire ships with the core.
// Limits:   the OLED shows at most 12 addresses (hex, then "+N"); Serial lists every device. Runs without the OLED.

/*********
  Master code that continuously scans the I2C bus and displays a live node count
  and connected device addresses on an OLED.
  
  Required libraries:
    - Wire.h
    - Adafruit_GFX.h
    - Adafruit_SSD1306.h
*********/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_ADDR     0x3C
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool displayOk = false;   // false if the OLED did not answer; the scan still logs to Serial

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);

  // Initialize I2C bus
  Wire.begin();
  
  // Initialize OLED display
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (!displayOk) {
    Serial.println(F("SSD1306 init failed; scanning to Serial only"));
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
  }
}

void loop() {
  uint8_t found[16];          // first 16 peers; the count keeps going past that
  int nodeCount = 0;
  
  // Scan common I2C address range (0x08 to 0x77)
  for (uint8_t address = 8; address < 120; address++) {
    Wire.beginTransmission(address);
    uint8_t error = Wire.endTransmission();
    if (error == 0 && address != OLED_ADDR) {   // the OLED is this board's own display, not a peer node
      if (nodeCount < 16) found[nodeCount] = address;
      nodeCount++;
      Serial.printf("I2C device found at address 0x%X\n", address);
    }
  }
  
  // Update OLED display: 4 lines of 21 characters fit, so show at most 12 addresses
  // (6 per line, two digits hex) and "+N" for the rest.
  if (displayOk) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("I2C Live Scan:");
    display.print("Count: ");
    display.println(nodeCount);
    int shown = nodeCount < 12 ? nodeCount : 12;
    for (int i = 0; i < shown; i++) {
      display.printf("%02X ", found[i]);
      if (i == 5) display.println();   // second line of addresses
    }
    if (nodeCount > 12) {
      display.print("+");
      display.print(nodeCount - 12);
    }
    display.display();
  }
  
  // Debug output to serial monitor
  Serial.printf("Total nodes detected: %d\n", nodeCount);
  
  // Update scan every second for a real-time display
  delay(1000);
}
