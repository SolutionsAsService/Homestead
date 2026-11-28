/*
  Weather clock OLED
  Board: ESP32. Display: SSD1306 128x32 OLED, I2C 0x3C, SDA GPIO21, SCL GPIO22.
  Bordered 4-line display: date and 24 h time (NTP, US Mountain Time with DST), Taos weather
  description, temperature in C and F, humidity and wind (m/s) from OpenWeatherMap
  (HTTPS, every 10 min). NTP re-sync every 30 min; Wi-Fi is re-joined if it drops.
  Libraries (Library Manager): ArduinoJson (v6 or v7), Adafruit SSD1306, Adafruit GFX Library.
  Configure: secrets.h with WIFI_SSID, WIFI_PASSWORD, OWM_API_KEY.
  Limits: HTTPS uses setInsecure() (encrypted, server certificate not verified).
*/
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <time.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// —— User Config —— //
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;
const char* city = "Taos";
const char* country = "US";
const char* owmApiKey = OWM_API_KEY;
const char* ntpServer = "pool.ntp.org";
const char* timezone = "MST7MDT,M3.2.0,M11.1.0"; // POSIX TZ: Mountain time with US DST rule

// —— Intervals —— //
const unsigned long WEATHER_INTERVAL = 10UL * 60UL * 1000UL; // 10 min
const unsigned long NTP_INTERVAL = 30UL * 60UL * 1000UL; // 30 min

// —— OLED config —— //
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_ADDR 0x3C
#define OLED_RESET -1
#define SDA_PIN 21
#define SCL_PIN 22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// —— State —— //
unsigned long lastWeather = 0;
unsigned long lastNTP = 0;

float tempC = 0.0;
float tempF = 0.0;
int humidity = 0;
float windSpeed = 0.0;
String weatherDesc = "";

// —— Prototypes —— //
void connectWiFi();
void ensureWiFi();
bool syncTimeBlocking();
bool fetchWeather();
void drawDisplay();
void retryWeatherFetch();
void retryTimeSync();

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  // OLED init
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("ERROR: SSD1306 initialization failed");
    while (1)
      delay(1000);
  }
  display.clearDisplay();
  display.display();

  connectWiFi();

  if (!syncTimeBlocking()) {
    Serial.println("Error: Failed to synchronize time at startup.");
  }

  retryWeatherFetch(); // first weather fetch (retries in 30 s on failure)
}

void loop() {
  unsigned long now = millis();

  ensureWiFi();

  if (now - lastNTP > NTP_INTERVAL) {
    retryTimeSync();
  }
  if (now - lastWeather > WEATHER_INTERVAL) {
    retryWeatherFetch();
  }

  drawDisplay();
  delay(1000); // Update display every second
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.printf("Connecting to Wi‑Fi: \"%s\"…\n", ssid);
  
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) { // 10-second timeout
    Serial.print('.');
    delay(500);
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nConnected to Wi‑Fi, IP=%s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nWi‑Fi connection failed. Retrying in loop.");
  }
}

void ensureWiFi() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi‑Fi lost — reconnecting");
    WiFi.disconnect();
    connectWiFi();
  }
}

bool syncTimeBlocking() {
  Serial.println("Synchronizing NTP time (blocking)...");
  configTzTime(timezone, ntpServer);   // sets the POSIX time zone and starts NTP (configTime(0,0,...) would reset the zone to UTC)

  struct tm tm;
  bool ok = false;
  for (int attempt = 1; attempt <= 3 && !ok; attempt++) {   // at most about 15 s in total
    ok = getLocalTime(&tm, 5000);
    if (!ok) Serial.printf("Retrying NTP synchronization (%d/3)...\n", attempt);
  }

  if (!ok) {
    Serial.println("NTP synchronization failed after 3 attempts.");
    lastNTP = millis() - NTP_INTERVAL + 60000UL;   // try again in 1 minute, not on every loop pass
    return false;
  }

  Serial.printf("Time synchronized: %04d-%02d-%02d %02d:%02d:%02d\n",
                tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                tm.tm_hour, tm.tm_min, tm.tm_sec);
  lastNTP = millis();
  return true;
}

void retryTimeSync() {
  if (!syncTimeBlocking()) {
    Serial.println("Time synchronization failed during periodic update.");
  }
}

bool fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No Wi-Fi: skipping weather update");
    return false;
  }

  String url = String("https://api.openweathermap.org/data/2.5/weather?q=")
             + city + "," + country + "&units=metric&appid=" + owmApiKey;

  WiFiClientSecure client;
  client.setInsecure();   // key is encrypted; server certificate not verified
  HTTPClient http;
  http.setTimeout(8000);
  http.begin(client, url);
  bool ok = false;
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    String body = http.getString();
    DynamicJsonDocument doc(4096);
    DeserializationError err = deserializeJson(doc, body);
    if (!err) {
      tempC       = doc["main"]["temp"].as<float>();
      tempF       = tempC * 9.0 / 5.0 + 32.0;
      humidity    = doc["main"]["humidity"].as<int>();
      windSpeed   = doc["wind"]["speed"].as<float>();
      weatherDesc = String(doc["weather"][0]["description"] | "").substring(0, 16);
      Serial.println("Weather data updated successfully");
      ok = true;
    } else {
      Serial.print("JSON parsing error: ");
      Serial.println(err.c_str());
    }
  } else {
    Serial.printf("HTTP request failed with error code: %d\n", code);
  }
  http.end();
  return ok;
}

// Called when a refresh is due: lastWeather moves only on success; a failure retries in 30 s
void retryWeatherFetch() {
  if (fetchWeather()) lastWeather = millis();
  else lastWeather = millis() - WEATHER_INTERVAL + 30000UL;
}

void drawDisplay() {
  display.clearDisplay();
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE); // Border
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  struct tm tm;
  if (getLocalTime(&tm, 1000)) {
    char timeBuf[12], dateBuf[12];
    strftime(dateBuf, sizeof(dateBuf), "%m-%d-%y", &tm); // MM-DD-YY format
    strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", &tm); // 24-hour format with seconds

    display.setCursor(2, 0); // Top line: date and time together (17 chars)
    display.print(dateBuf);
    display.print(" ");
    display.print(timeBuf);
  } else {
    display.setCursor(2, 0);
    display.print("Time N/A");
  }

  display.setCursor(2, 8); // Second line: description (max 16 chars)
  display.print(weatherDesc);

  display.setCursor(2, 16); // Third line
  display.printf("T:%.1fC/%.1fF", tempC, tempF);

  display.setCursor(2, 24); // Fourth line
  display.printf("H:%d%% W:%.1fm/s", humidity, windSpeed);

  display.display();
}
