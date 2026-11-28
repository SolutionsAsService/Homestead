// Falling Sand 8x8 Animation
// Spawns grains at the top of an 8x8 LED matrix and moves them down or diagonally each
// 60 ms frame (random diagonal order). Occasional random "wind" nudges grains sideways.
// When the top row is full the matrix is cleared and the animation restarts.
// Board: Arduino-compatible board or ESP32.
// Wiring: Adafruit 8x8 LED matrix with HT16K33 backpack on I2C at 0x70 (SDA/SCL pins of
//   the board). On non-ESP32 boards pin A0 is left unconnected to seed the RNG.
// Libraries (Library Manager): Adafruit GFX Library, Adafruit LED Backpack Library.
// Tune SPAWN_CHANCE, FRAME_DELAY, WIND_CHANCE below. Limits: blocking delay per frame.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_LEDBackpack.h>

Adafruit_8x8matrix matrix = Adafruit_8x8matrix();

bool grid[8][8];

// ===== Adjustable Parameters =====
#define SPAWN_CHANCE 40     // Lower = more sand (1 in X chance per frame)
#define FRAME_DELAY 60      // Lower = faster animation
#define WIND_CHANCE 200     // 0 = no wind, higher = rarer gusts

int windDirection = 0;      // -1 = left, 1 = right, 0 = none
unsigned long lastWindTime = 0;

void setup() {
  matrix.begin(0x70);
#if defined(ARDUINO_ARCH_ESP32)
  randomSeed(esp_random());
#else
  randomSeed(analogRead(A0));
#endif
}

void loop() {
  maybeChangeWind();
  spawnSand();
  updatePhysics();
  drawGrid();
  delay(FRAME_DELAY);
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

// ----------------------------
// Spawn new sand at top
// ----------------------------
void spawnSand() {
  if (random(SPAWN_CHANCE) == 0) {
    int col = random(8);
    if (!grid[0][col]) {
      grid[0][col] = true;
    }
  }
}

// ----------------------------
// Sand physics
// ----------------------------
void updatePhysics() {

  // Bottom to top so particles don’t move twice
  for (int row = 6; row >= 0; row--) {
    for (int col = 0; col < 8; col++) {

      if (!grid[row][col]) continue;

      // Wind: while a gust blows, one grain in three drifts diagonally in its direction
      if (windDirection != 0 && random(3) == 0 && tryDiagonal(row, col, windDirection)) {
        continue;
      }

      // Try straight down
      if (!grid[row + 1][col]) {
        moveSand(row, col, row + 1, col);
      }

      // Randomize diagonal direction for realism
      else {
        bool tryLeftFirst = random(2);

        if (tryLeftFirst) {
          if (!tryDiagonal(row, col, -1)) tryDiagonal(row, col, 1);
        } else {
          if (!tryDiagonal(row, col, 1)) tryDiagonal(row, col, -1);
        }
      }
    }
  }
}

// ----------------------------
// Try diagonal movement
// ----------------------------
bool tryDiagonal(int row, int col, int dir) {   // true if the grain moved
  int newCol = col + dir;

  if (newCol >= 0 && newCol < 8) {
    if (!grid[row + 1][newCol]) {
      moveSand(row, col, row + 1, newCol);
      return true;
    }
  }
  return false;
}

// ----------------------------
// Move particle
// ----------------------------
void moveSand(int fromRow, int fromCol, int toRow, int toCol) {
  grid[fromRow][fromCol] = false;
  grid[toRow][toCol] = true;
}

// ----------------------------
// Optional wind effect
// ----------------------------
void maybeChangeWind() {
  if (random(WIND_CHANCE) == 0) {
    windDirection = random(-1, 2);  // -1, 0, or 1
  }
}

// ----------------------------
// Draw matrix
// ----------------------------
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
