// Button Press OLED Test
// Shows "Pressed!" or "Release" on a 128x32 SSD1306 OLED (I2C 0x3C) when a button changes
// state; the button is read with a 20 ms debounce. Serial 115200 reports an OLED failure.
// Board: ESP32 dev board.
// Wiring: button between GPIO15 and GND (internal pull-up; GPIO15 is a strapping pin, so
//   do not hold the button while resetting; GPIO27 or GPIO32 would avoid that);
//   OLED SDA GPIO21, SCL GPIO22 (default I2C pins).
// Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306.
// Nothing to configure. Limits: halts if the OLED is not found.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128            // OLED width in pixels
#define SCREEN_HEIGHT 32            // OLED height in pixels
#define OLED_ADDR 0x3C              // I2C address
#define OLED_RESET -1               // Reset pin (not used)

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

const int BUTTON_PIN = 15;          // Use GPIO15 for the button
bool lastPressed = false;           // Track last (debounced) button state
bool rawLast = false;               // last raw reading, for debounce
unsigned long rawChangedAt = 0;     // when the raw reading last changed

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);  // HIGH when released, LOW when pressed

  // Initialize OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed");
    while (true);
  }

  // Set contrast to maximum (command 0x81, value 0xFF)
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(0xFF);

  // Initial display
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 8);
  display.println("Release");
  display.display();
}

void loop() {
  bool raw = (digitalRead(BUTTON_PIN) == LOW);
  if (raw != rawLast) {                 // restart the 20 ms debounce timer
    rawLast = raw;
    rawChangedAt = millis();
  }
  bool pressed = (millis() - rawChangedAt >= 20) ? raw : lastPressed;

  // Only update when the debounced state changes
  if (pressed != lastPressed) {
    display.clearDisplay();
    display.setCursor(0, 8);
    if (pressed) {
      display.println("Pressed!");
    } else {
      display.println("Release");
    }
    display.display();
    lastPressed = pressed;
  }
  // No delay needed—updates occur only on change
}
