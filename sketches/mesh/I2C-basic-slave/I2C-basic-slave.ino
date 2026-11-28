// I2C-basic-slave: I2C slave at address 0x55. Prints received bytes to Serial and answers each request with
// "<packet count> Packets.". Pair with I2C-basic-master.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x).
// Wiring:   SDA GPIO21, SCL GPIO22 shared with the master, common GND, pull-ups to 3.3 V if needed.
// Libraries: none to install (Wire ships with the core). Serial monitor at 115200 baud.
// Limits:   change I2C_DEV_ADDR for each extra slave on the same bus.

/*********
  Slave code for ESP32 I2C communication.
  
  Note: If you intend to have multiple slaves on the same bus, each must have a unique address.
  
  Required library:
    - Wire.h
*********/

#include <Wire.h>

#define I2C_DEV_ADDR 0x55  // Change this for each slave if you have more than one

uint32_t packetCount = 0;

void onRequest() {
  // When the master requests data, send the current packet count and a message
  Wire.print(packetCount);
  Wire.print(" Packets.");
  Serial.println("onRequest triggered");
  packetCount++;
}

void onReceive(int len) {
  Serial.printf("onReceive[%d]: ", len);
  while (Wire.available()) {
    Serial.write(Wire.read());
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Wire.onReceive(onReceive);
  Wire.onRequest(onRequest);
  Wire.begin((uint8_t)I2C_DEV_ADDR);
  Serial.printf("Slave started at address 0x%X\n", I2C_DEV_ADDR);
}

void loop() {
  // The slave simply waits for I2C communication from the master.
}
