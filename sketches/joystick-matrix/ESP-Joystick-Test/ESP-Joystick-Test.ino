// ESP32 Joystick And Buttons Test
// Reads an analog joystick and three buttons, draws a direction arrow on a 128x64 SSD1306
// OLED (I2C 0x3C) and shows raw X/Y values and button states (P = pressed, R = released).
// The joystick centre is read at power-up (keep the stick at rest); the larger axis wins.
// Board: ESP32 dev board.
// Wiring: joystick X to GPIO34, Y to GPIO35 (input-only ADC pins); buttons GPIO32, 33, 25
//   to GND (internal pull-ups); OLED SDA GPIO21, SCL GPIO22.
// Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306.
// Limits: up/down polarity depends on how the joystick is mounted (not verified); screen
//   refresh is every 100 ms with no debounce, so very short taps can be missed.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Joystick pins
#define JOY_X 34
#define JOY_Y 35
#define BTN_B 32
#define BTN_V 33
#define BTN_G 25

// Joystick: dead band around the centre read at start-up (ESP32 ADC is 0-4095)
#define DEADBAND 1000
int joyCenterX = 2048;
int joyCenterY = 2048;

enum Dir { DIR_CENTER, DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };

void setup() {
  pinMode(BTN_B, INPUT_PULLUP);
  pinMode(BTN_V, INPUT_PULLUP);
  pinMode(BTN_G, INPUT_PULLUP);

  Serial.begin(115200);

  // Initialize OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("5-Button Joystick ESP32");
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

  bool bPressed = digitalRead(BTN_B) == LOW;
  bool vPressed = digitalRead(BTN_V) == LOW;
  bool gPressed = digitalRead(BTN_G) == LOW;

  // Determine joystick direction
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

  if(direction == DIR_UP)
    display.fillTriangle(centerX, centerY - arrowSize, centerX - arrowSize, centerY + arrowSize, centerX + arrowSize, centerY + arrowSize, SSD1306_WHITE);
  else if(direction == DIR_DOWN)
    display.fillTriangle(centerX, centerY + arrowSize, centerX - arrowSize, centerY - arrowSize, centerX + arrowSize, centerY - arrowSize, SSD1306_WHITE);
  else if(direction == DIR_LEFT)
    display.fillTriangle(centerX - arrowSize, centerY, centerX + arrowSize, centerY - arrowSize, centerX + arrowSize, centerY + arrowSize, SSD1306_WHITE);
  else if(direction == DIR_RIGHT)
    display.fillTriangle(centerX + arrowSize, centerY, centerX - arrowSize, centerY - arrowSize, centerX - arrowSize, centerY + arrowSize, SSD1306_WHITE);
  else
    display.fillCircle(centerX, centerY, 5, SSD1306_WHITE); // center

  // Show raw X/Y values at bottom
  display.setTextSize(1);
  display.setCursor(0, SCREEN_HEIGHT - 15);
  display.print("X: "); display.print(xVal);
  display.print(" Y: "); display.print(yVal);

  // Show button states on the top row (the arrow occupies the middle of the screen)
  display.setCursor(0, 0);
  display.print("B: "); display.print(bPressed ? "P" : "R");
  display.print(" V: "); display.print(vPressed ? "P" : "R");
  display.print(" G: "); display.println(gPressed ? "P" : "R");

  display.display();
  delay(100);
}
