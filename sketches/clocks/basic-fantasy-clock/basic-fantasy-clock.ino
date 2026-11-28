/*
  Fantasy moon clock
  Board: ESP32. Display: SSD1306 128x32 OLED, I2C 0x3C, default pins (SDA GPIO21, SCL GPIO22).
  Shows 12-hour time and MM/DD/YYYY date with a static moon bitmap and a rounded border.
  Time comes from SNTP (pool.ntp.org) via configTzTime, US Mountain Time with DST.
  Libraries (Library Manager): Adafruit SSD1306, Adafruit GFX Library. (NTPClient is no longer needed.)
  Configure: copy secrets.example.h to secrets.h and set WIFI_SSID, WIFI_PASSWORD.
  Limits: restarts if Wi-Fi does not connect in 20 s; shows "Syncing time" until NTP answers.
*/
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// OLED Display setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
#define OLED_ADDR     0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Wi-Fi credentials
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// US Mountain Time with daylight saving (POSIX TZ), synced by the core's SNTP client
const char* TZ_RULE = "MST7MDT,M3.2.0,M11.1.0";

// Moon (more of a diamond rn)  icon bitmap
const uint8_t moonIcon[] PROGMEM = {
  0x00, 0x00, 0x0C, 0x00, 0x1E, 0x00, 0x3E, 0x00, 0x3F, 0x00, 0x3F, 0x80, 0x7F, 0xC0, 0x7F, 0xC0,
  0x7F, 0xC0, 0x3F, 0x80, 0x3F, 0x00, 0x3E, 0x00, 0x1E, 0x00, 0x0C, 0x00, 0x00, 0x00,
  0x00, 0x00   // 16th row (was missing: drawBitmap reads 32 bytes)
};

void setup() {
  Serial.begin(115200);

  // Initialize display (default I2C pins)
  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 initialization failed");
    while (true);
  }
  display.clearDisplay();
  
  // Connect to WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  unsigned long _wifiStart = millis();   // give up after 20 s instead of waiting forever
  while (WiFi.status() != WL_CONNECTED && millis() - _wifiStart < 20000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWi-Fi did not connect; restarting to try again");
    delay(1000);
    ESP.restart();
  }
  Serial.println(" Connected!");

  // Start NTP time sync (also sets the timezone)
  configTzTime(TZ_RULE, "pool.ntp.org");
}

void loop() {
  struct tm tmNow;
  if (!getLocalTime(&tmNow, 0)) {   // no time yet: do not show 1970
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(30, 12);
    display.print("Syncing time");
    display.display();
    delay(500);
    return;
  }

  int hour = tmNow.tm_hour;
  int minute = tmNow.tm_min;
  
  // Convert to 12-hour format
  bool isPM = hour >= 12;
  hour = (hour == 0) ? 12 : (hour > 12 ? hour - 12 : hour);

  int month = tmNow.tm_mon + 1;
  int day = tmNow.tm_mday;
  int year = tmNow.tm_year + 1900;

  // Format date string (MM/DD/YYYY)
  char dateStr[16];
  sprintf(dateStr, "%02d/%02d/%04d", month, day, year);

  // Format time string (HH:MM AM/PM)
  char timeStr[16];
  sprintf(timeStr, "%02d:%02d %s", hour, minute, isPM ? "PM" : "AM");

  // Clear and draw elements
  display.clearDisplay();
  display.drawRoundRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 5, SSD1306_WHITE); // Border
  display.drawBitmap(5, 5, moonIcon, 16, 16, SSD1306_WHITE); // Moon icon
  
  // Display time
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(30, 5);
  display.println(timeStr);
  
  // Display date
  display.setTextSize(1);
  display.setCursor(34, 24);
  display.println(dateStr);
  
  display.display();
  delay(1000);
}
