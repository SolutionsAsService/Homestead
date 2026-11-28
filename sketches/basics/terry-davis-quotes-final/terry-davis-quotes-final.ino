// Scrolling Terry Davis Quotes
// Picks a random hard-coded line attributed to Terry Davis and scrolls it right to left
// across a 128x32 SSD1306 OLED, with a 1 s pause between lines, forever. Scrolling is
// timed with millis(), not blocking delay().
// Board: ESP32 dev board (uses esp_random()).
// Wiring: OLED at I2C 0x3C, SDA GPIO21, SCL GPIO22.
// Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306.
// Nothing to configure. Limits: the lines are unsourced and unverified; halts if the
//   OLED is not found.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Define display dimensions for the mini OLED (128x32)
#define SCREEN_WIDTH 128 
#define SCREEN_HEIGHT 32 
#define OLED_RESET    -1    // Not used for many mini OLEDs
#define SCREEN_ADDRESS 0x3C // Common I2C address for these OLEDs

// Create the OLED display object
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Lines ATTRIBUTED to Terry Davis. None is sourced here, so treat them as unverified
// paraphrases from memory, not exact quotes. Two lines that looked invented were removed.
const char* quotes[] = {
  "It's good to be king, wait, maybe - I think maybe I'm just a bizarre person who walks back and forth, whatever.",
  "I think teeth remind us of mortality.",
  "I am the temple. I walk back and forth."
};
const int numQuotes = sizeof(quotes) / sizeof(quotes[0]);

// Scroll parameters
const int scrollSpeed = 2;    // Pixels per iteration
const int scrollDelay = 30;   // Delay in milliseconds

void setup() {
  // Initialize I2C on ESP32: SDA = GPIO21, SCL = GPIO22
  Wire.begin(21, 22);
  Serial.begin(115200);
  
  // Initialize the OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;); // Halt if display initialization fails
  }
  
  // Clear display and set text properties
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);           // Small text for one-line display
  display.setTextWrap(false);       // Disable automatic text wrapping
  
  // Seed from the ESP32 hardware RNG (analogRead(0) is a strapping pin, near-constant)
  randomSeed(esp_random());
}

// Non-blocking scroller state: loop() advances one step every scrollDelay ms.
const char* currentText = nullptr;
int scrollX = 0;
int scrollY = 0;
int scrollWidth = 0;
bool scrolling = false;
unsigned long lastStep = 0;
unsigned long pauseUntil = 0;   // when the pause between quotes ends

void startScroll(const char* text) {
  int16_t x1, y1;
  uint16_t textWidth, textHeight;
  display.getTextBounds(text, 0, 0, &x1, &y1, &textWidth, &textHeight);
  currentText = text;
  scrollWidth = (int)textWidth;
  scrollX = SCREEN_WIDTH;                           // start off-screen to the right
  scrollY = (SCREEN_HEIGHT - (int)textHeight) / 2;  // centre vertically
  scrolling = true;
  lastStep = millis();
}

void loop() {
  unsigned long now = millis();
  if (!scrolling) {
    if ((long)(now - pauseUntil) < 0) return;       // still pausing between quotes
    startScroll(quotes[random(numQuotes)]);
    return;
  }
  if (now - lastStep < (unsigned long)scrollDelay) return;
  lastStep = now;

  display.clearDisplay();
  display.setCursor(scrollX, scrollY);
  display.print(currentText);
  display.display();
  scrollX -= scrollSpeed;

  if (scrollX <= -scrollWidth) {                    // fully off the left side
    display.clearDisplay();
    display.display();
    scrolling = false;
    pauseUntil = millis() + 1000;                   // 1 s between quotes
  }
}
