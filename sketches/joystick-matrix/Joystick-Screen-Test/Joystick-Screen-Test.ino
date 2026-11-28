// Joystick Direction Arrow Test
// Reads an analog joystick and its button, draws a direction arrow on a 128x64 SSD1306
// OLED (I2C 0x3C) and prints raw X/Y and button state on the screen. The joystick centre
// is read at power-up (keep the stick at rest); the larger axis wins on diagonals.
// Board: Arduino Uno/Nano class (10-bit ADC); an ESP32 also builds (12-bit range is
//   selected automatically, but A0/A1 map to board-specific pins there).
// Wiring: joystick X to A0, Y to A1, button to pin 2 and GND (internal pull-up);
//   OLED on the default I2C pins.
// Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306.
// Limits: on a 2 KB AVR the 128x64 display buffer takes 1 KB of RAM; up/down polarity
//   is not verified; no button debounce (display only).

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Joystick pins
#define JOY_X A0
#define JOY_Y A1
#define JOY_BUTTON 2

// Joystick: dead band around the centre read at start-up (about 30% of the ADC range)
#if defined(ARDUINO_ARCH_ESP32)
  #define ADC_RANGE 4096
#else
  #define ADC_RANGE 1024   // 10-bit ADC on Uno/Nano class boards
#endif
#define DEADBAND (ADC_RANGE * 3 / 10)
int joyCenterX = ADC_RANGE / 2;
int joyCenterY = ADC_RANGE / 2;

enum Dir { DIR_CENTER, DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };

void setup() {
  pinMode(JOY_BUTTON, INPUT_PULLUP);

  Serial.begin(9600);

  // Initialize OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("Joystick Test");
  display.display();
  delay(1000);

  // Calibrate the centre: average 16 readings with the stick at rest
  long sx = 0, sy = 0;
  for (int i = 0; i < 16; i++) {
    sx += analogRead(JOY_X);
    sy += analogRead(JOY_Y);
    delay(5);
  }
  joyCenterX = sx / 16;
  joyCenterY = sy / 16;
}

void loop() {
  int xVal = analogRead(JOY_X);
  int yVal = analogRead(JOY_Y);
  int buttonState = digitalRead(JOY_BUTTON);

  // The axis with the larger deflection wins, so diagonals follow the dominant axis
  Dir direction = DIR_CENTER;
  int dx = xVal - joyCenterX;
  int dy = yVal - joyCenterY;
  if (abs(dx) >= abs(dy)) {
    if (dx < -DEADBAND) direction = DIR_LEFT;
    else if (dx > DEADBAND) direction = DIR_RIGHT;
  } else {
    if (dy < -DEADBAND) direction = DIR_UP;
    else if (dy > DEADBAND) direction = DIR_DOWN;
  }

  display.clearDisplay();

  // Draw arrow based on direction
  int centerX = SCREEN_WIDTH / 2;
  int centerY = SCREEN_HEIGHT / 2;
  int arrowSize = 15;

  if (direction == DIR_UP) {
      display.fillTriangle(centerX, centerY - arrowSize, 
                           centerX - arrowSize, centerY + arrowSize, 
                           centerX + arrowSize, centerY + arrowSize, SSD1306_WHITE);
  }
  else if (direction == DIR_DOWN) {
      display.fillTriangle(centerX, centerY + arrowSize, 
                           centerX - arrowSize, centerY - arrowSize, 
                           centerX + arrowSize, centerY - arrowSize, SSD1306_WHITE);
  }
  else if (direction == DIR_LEFT) {
      display.fillTriangle(centerX - arrowSize, centerY, 
                           centerX + arrowSize, centerY - arrowSize, 
                           centerX + arrowSize, centerY + arrowSize, SSD1306_WHITE);
  }
  else if (direction == DIR_RIGHT) {
      display.fillTriangle(centerX + arrowSize, centerY, 
                           centerX - arrowSize, centerY - arrowSize, 
                           centerX - arrowSize, centerY + arrowSize, SSD1306_WHITE);
  }
  else {
      display.fillCircle(centerX, centerY, 5, SSD1306_WHITE); // center
  }

  // Show raw values and button state at bottom
  display.setTextSize(1);
  display.setCursor(0, SCREEN_HEIGHT - 15);
  display.print("X: "); display.print(xVal);
  display.print(" Y: "); display.print(yVal);
  display.print(" Btn: "); display.println(buttonState == LOW ? "Pressed" : "Released");

  display.display();

  delay(100);
}
