// Joystick Shifts Sand Pattern
// A fixed 8x8 bit pattern on an 8x8 LED matrix is rotated (with wraparound) left/right/
// up/down while the joystick is held off-centre, one step per 150 ms. There is no sand
// physics: the pattern only rotates. Joystick centre is calibrated at power-up.
// Board: Arduino-compatible board with a 10-bit ADC (Uno/Nano class).
// Wiring: joystick X on A0, Y on A1 (keep it centred while the board starts);
//   Adafruit 8x8 matrix with HT16K33 backpack on I2C at 0x70; LED_BUILTIN blinks 3x at start.
// Libraries (Library Manager): Adafruit GFX Library, Adafruit LED Backpack Library.
// Limits: up/down and left/right polarity vs the matrix orientation is not verified;
//   Serial (9600) prints only when a direction changes.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_LEDBackpack.h>

// Create 8x8 matrix object
Adafruit_8x8matrix matrix = Adafruit_8x8matrix();

// Joystick pins
const int joyX = A0;
const int joyY = A1;

// Deadzone for joystick: +/- DEADBAND around the centre read at start-up (10-bit ADC)
const int DEADBAND = 100;
int centerX = 512;
int centerY = 512;
int lastXDir = 0;
int lastYDir = 0;

// Sand map: 8x8 array
byte sand[8] = {
  0b00011000,
  0b00011000,
  0b00011000,
  0b00011000,
  0b00011000,
  0b00011000,
  0b00011000,
  0b00011000
};

// Time tracking for smoother animation
unsigned long lastMoveTime = 0;
const unsigned long moveInterval = 150; // ms

void setup() {
  Serial.begin(9600);  // Serial debugging
  pinMode(LED_BUILTIN, OUTPUT);  // Onboard LED

  // Blink onboard LED 3 times to indicate sketch upload success
  blinkOnboardLED(3, 200);

  matrix.begin(0x70);  // Default I2C address
  matrix.clear();
  matrix.writeDisplay();
  pinMode(joyX, INPUT);
  pinMode(joyY, INPUT);

  // Calibrate the centre: average 16 readings with the stick at rest
  long sx = 0, sy = 0;
  for (int i = 0; i < 16; i++) {
    sx += analogRead(joyX);
    sy += analogRead(joyY);
    delay(5);
  }
  centerX = sx / 16;
  centerY = sy / 16;
  drawSand();
}

// Blink function: count = number of blinks, delayMs = blink speed
void blinkOnboardLED(int count, int delayMs) {
  for (int i = 0; i < count; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(delayMs);
    digitalWrite(LED_BUILTIN, LOW);
    delay(delayMs);
  }
}

void shiftSandX(int dir) {
  for (int i = 0; i < 8; i++) {
    if (dir > 0) {
      byte msb = (sand[i] & 0b10000000) >> 7; // Save bit for wraparound
      sand[i] = (sand[i] << 1) | msb;         // Shift left with wrap
    } else if (dir < 0) {
      byte lsb = sand[i] & 0b00000001;        // Save bit for wraparound
      sand[i] = (sand[i] >> 1) | (lsb << 7);  // Shift right with wrap
    }
  }
}

void shiftSandY(int dir) {
  if (dir > 0) { // Down
    byte lastRow = sand[7];
    for (int i = 7; i > 0; i--) sand[i] = sand[i - 1];
    sand[0] = lastRow; // Wrap top row
  } else if (dir < 0) { // Up
    byte firstRow = sand[0];
    for (int i = 0; i < 7; i++) sand[i] = sand[i + 1];
    sand[7] = firstRow; // Wrap bottom row
  }
}

void loop() {
  int xVal = analogRead(joyX); // 0-1023
  int yVal = analogRead(joyY);

  int xDir = 0;
  int yDir = 0;

  // Determine joystick direction with deadzone
  if (xVal < centerX - DEADBAND) xDir = -1;
  else if (xVal > centerX + DEADBAND) xDir = 1;

  if (yVal < centerY - DEADBAND) yDir = -1;
  else if (yVal > centerY + DEADBAND) yDir = 1;

  // Debug output only when the direction changes (printing every pass slowed the loop)
  if (xDir != lastXDir || yDir != lastYDir) {
    Serial.print("X: "); Serial.print(xVal);
    Serial.print(" | Y: "); Serial.print(yVal);
    Serial.print(" | xDir: "); Serial.print(xDir);
    Serial.print(" | yDir: "); Serial.println(yDir);
    lastXDir = xDir;
    lastYDir = yDir;
  }

  // Move sand at intervals
  if (millis() - lastMoveTime > moveInterval) {
    if (xDir != 0) shiftSandX(xDir);
    if (yDir != 0) shiftSandY(yDir);
    lastMoveTime = millis();
    if (xDir != 0 || yDir != 0) drawSand();   // redraw only when the pattern moved
  }
}

// Display sand
void drawSand() {
  matrix.clear();
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      if (sand[row] & (1 << col)) matrix.drawPixel(col, row, LED_ON);
    }
  }
  matrix.writeDisplay();
}
