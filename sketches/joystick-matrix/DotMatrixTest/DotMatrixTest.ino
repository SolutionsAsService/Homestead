// Falling Sand Matrix Test
// Spawns grains at the top of an 8x8 LED matrix and drops them down or diagonally every
// 150 ms (random left/right order). When the top row is full the matrix is cleared.
// Board: Arduino-compatible board or ESP32.
// Wiring: Adafruit 8x8 LED matrix with HT16K33 backpack on I2C at 0x70 (SDA/SCL pins of
//   the board). On non-ESP32 boards analog pin 0 is left unconnected to seed the RNG.
// Libraries (Library Manager): Adafruit GFX Library, Adafruit LED Backpack Library.
// Nothing to configure. Limits: blocking delay(150) per frame (animation only).

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_LEDBackpack.h>

Adafruit_8x8matrix matrix = Adafruit_8x8matrix();

bool grid[8][8];

void setup() {
  matrix.begin(0x70); // Default I2C address
#if defined(ARDUINO_ARCH_ESP32)
  randomSeed(esp_random());
#else
  randomSeed(analogRead(0));
#endif
}

void loop() {
  spawnSand();
  updatePhysics();
  drawGrid();
  delay(150);
  if (topRowFull()) {          // pile reached the top: pause, then start over
    delay(1000);
    memset(grid, 0, sizeof(grid));
  }
}

bool topRowFull() {
  for (int col = 0; col < 8; col++) {
    if (!grid[0][col]) return false;
  }
  return true;
}

void spawnSand() {
  if (random(0, 3) == 0) {
    int col = random(0, 8);
    if (!grid[0][col]) {
      grid[0][col] = true;
    }
  }
}

void updatePhysics() {
  for (int row = 6; row >= 0; row--) {
    for (int col = 0; col < 8; col++) {
      if (grid[row][col]) {

        // Try down
        if (!grid[row + 1][col]) {
          grid[row][col] = false;
          grid[row + 1][col] = true;
        }
        // Diagonals: try a random side first so piles do not lean one way
        else {
          int d1 = random(2) ? -1 : 1;
          int c1 = col + d1;
          int c2 = col - d1;
          if (c1 >= 0 && c1 < 8 && !grid[row + 1][c1]) {
            grid[row][col] = false;
            grid[row + 1][c1] = true;
          } else if (c2 >= 0 && c2 < 8 && !grid[row + 1][c2]) {
            grid[row][col] = false;
            grid[row + 1][c2] = true;
          }
        }
      }
    }
  }
}

void drawGrid() {
  matrix.clear();
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      if (grid[row][col]) {
        matrix.drawPixel(col, row, LED_ON);
      }
    }
  }
  matrix.writeDisplay();
}
