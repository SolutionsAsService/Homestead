// I2C-basic-master: every 5 s writes "Hello World! N" to the I2C slave at 0x55, then reads 16 bytes back and logs them.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x). Use I2C-basic-slave on the second board.
// Wiring:   master SDA GPIO21 <-> slave SDA GPIO21, SCL GPIO22 <-> SCL GPIO22, GND <-> GND; pull-ups to 3.3 V on SDA/SCL
//           (about 4.7 kOhm) if your boards have none.
// Libraries: none to install (Wire ships with the core). Serial monitor at 115200 baud.
// Limits:   uses Wire.printf and log_print_buf (ESP32 core only); the slave address is fixed at 0x55.

/*********
  Rui Santos & Sara Santos - Random Nerd Tutorials
  Complete project details at https://RandomNerdTutorials.com/esp32-i2c-master-slave-arduino/
  ESP32 I2C Master Example: https://github.com/espressif/arduino-esp32/blob/master/libraries/Wire/examples/WireMaster/WireMaster.ino
*********/

#include "Wire.h"

#define I2C_DEV_ADDR 0x55

uint32_t i = 0;

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Wire.begin();
}

void loop() {
  delay(5000);

  // Write message to the slave
  Wire.beginTransmission(I2C_DEV_ADDR);
  Wire.printf("Hello World! %lu", i++);
  uint8_t error = Wire.endTransmission(true);
  Serial.printf("endTransmission: %u\n", error);

  // Read 16 bytes from the slave
  uint8_t bytesReceived = Wire.requestFrom(I2C_DEV_ADDR, 16);
  
  Serial.printf("requestFrom: %u\n", bytesReceived);
  if ((bool)bytesReceived) {  //If received more than zero bytes
    uint8_t temp[bytesReceived];
    Wire.readBytes(temp, bytesReceived);
    log_print_buf(temp, bytesReceived);
  }
}
