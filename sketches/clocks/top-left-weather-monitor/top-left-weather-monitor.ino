/*
  Weather monitor with top-left icons
  Board: ESP32. Display: SSD1306 128x32 OLED, I2C 0x3C, SDA GPIO21, SCL GPIO22.
  Taos weather from OpenWeatherMap (HTTPS, refreshed every 10 min): two small icons top left
  (now, and the next-but-one 3-hour slot), temperature (F) and humidity, description,
  the forecast temperature and description, and the high/low over the next 24 h.
  Libraries (Library Manager): ArduinoJson (v6 or v7), Adafruit SSD1306, Adafruit GFX Library.
  Configure: secrets.h with WIFI_SSID, WIFI_PASSWORD, OWM_API_KEY.
  Limits: HTTPS uses setInsecure() (encrypted, server certificate not verified). No clock.
*/
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// —— User Config —— //
const char* ssid      = WIFI_SSID;
const char* password  = WIFI_PASSWORD;
const char* city      = "Taos";
const char* country   = "US";
const char* owmApiKey = OWM_API_KEY;

// —— Intervals —— //
const unsigned long WEATHER_INTERVAL = 10UL * 60UL * 1000UL;
const int DESC_MAX = 12;   // description length: "3h:xxxF " + 12 chars fits 21 columns

// —— OLED config —— //
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_ADDR     0x3C
#define OLED_RESET    -1
#define SDA_PIN       21
#define SCL_PIN       22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// —— State —— //
unsigned long lastWeather = 0;
float currTempC, currTempF;
int   currHumidity;
String currDesc, currIcon;
bool haveCurrent = false, haveForecast = false;   // false until the first successful fetch

float nextTempC, nextTempF;
String nextDesc, nextIcon;

float todayHighC, todayLowC;
float todayHighF, todayLowF;

// —— Prototypes —— //
void connectWiFi();
void fetchWeather();
void drawDisplay();
void drawWeatherIcon(const String& ic, int x, int y);

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed");
    while (1) delay(1000);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  connectWiFi();
  fetchWeather();
}

void loop() {
  if (millis() - lastWeather > WEATHER_INTERVAL) {
    fetchWeather();
  }
  drawDisplay();
  delay(1000);
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  unsigned long start = millis();
  Serial.print("Wi-Fi connecting");
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    Serial.print('.');
    delay(500);
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("Wi-Fi OK, IP=%s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("Wi-Fi FAIL");
  }
}

void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    if (WiFi.status() != WL_CONNECTED) {
      lastWeather = millis() - WEATHER_INTERVAL + 30000UL;   // no Wi-Fi: retry in 30 s
      return;
    }
  }

  bool ok = true;
  WiFiClientSecure client;
  client.setInsecure();   // key is encrypted; server certificate not verified
  HTTPClient http;
  http.setTimeout(8000);

  // Current weather
  {
    String url = String("https://api.openweathermap.org/data/2.5/weather?q=")
               + city + "," + country
               + "&units=metric&appid=" + owmApiKey;
    http.begin(client, url);
    int code = http.GET();
    if (code == HTTP_CODE_OK) {
      DynamicJsonDocument doc(3072);
      DeserializationError err = deserializeJson(doc, http.getString());
      if (!err) {
        currTempC    = doc["main"]["temp"].as<float>();
        currTempF    = currTempC * 9.0 / 5.0 + 32.0;
        currHumidity = doc["main"]["humidity"].as<int>();
        currDesc     = String(doc["weather"][0]["description"] | "").substring(0,DESC_MAX);
        currIcon     = String(doc["weather"][0]["icon"] | "");
        haveCurrent  = true;
      } else {
        Serial.printf("[JSON] weather: %s\n", err.c_str());
        ok = false;
      }
    } else {
      Serial.printf("[HTTP] weather err %d\n", code);
      ok = false;
    }
    http.end();
  }

  // Forecast: next 24 h (8 slots of 3 h). A JSON filter keeps only the fields used.
  {
    String url = String("https://api.openweathermap.org/data/2.5/forecast?q=")
               + city + "," + country
               + "&units=metric&cnt=8&appid=" + owmApiKey;
    http.begin(client, url);
    int code = http.GET();
    if (code == HTTP_CODE_OK) {
      DynamicJsonDocument filter(512);
      filter["list"][0]["main"]["temp"]     = true;
      filter["list"][0]["main"]["temp_min"] = true;
      filter["list"][0]["main"]["temp_max"] = true;
      filter["list"][0]["weather"][0]["description"] = true;
      filter["list"][0]["weather"][0]["icon"]        = true;
      DynamicJsonDocument doc(4096);
      DeserializationError err = deserializeJson(doc, http.getString(), DeserializationOption::Filter(filter));
      JsonArray list = doc["list"].as<JsonArray>();
      if (!err && list.size() > 1) {
        JsonVariant e = list[1];   // the slot after the next one: about 3-6 h ahead
        nextTempC = e["main"]["temp"].as<float>();
        nextTempF = nextTempC * 9.0 / 5.0 + 32.0;
        nextDesc  = String(e["weather"][0]["description"] | "").substring(0,DESC_MAX);
        nextIcon  = String(e["weather"][0]["icon"] | "");

        // High/low over the next 24 h (not just one slot)
        float hi = -1000.0, lo = 1000.0;
        for (JsonVariant slot : list) {
          float mx = slot["main"]["temp_max"].as<float>();
          float mn = slot["main"]["temp_min"].as<float>();
          if (mx > hi) hi = mx;
          if (mn < lo) lo = mn;
        }
        todayHighC = hi;
        todayLowC  = lo;
        todayHighF = todayHighC * 9.0 / 5.0 + 32.0;
        todayLowF  = todayLowC  * 9.0 / 5.0 + 32.0;
        haveForecast = true;
      } else {
        Serial.printf("[JSON] forecast: %s\n", err ? err.c_str() : "empty list");
        ok = false;
      }
    } else {
      Serial.printf("[HTTP] forecast err %d\n", code);
      ok = false;
    }
    http.end();
  }

  // On failure retry in 30 s instead of waiting a full interval
  lastWeather = ok ? millis() : millis() - WEATHER_INTERVAL + 30000UL;
}

void drawDisplay() {
  display.clearDisplay();
  if (!haveCurrent || !haveForecast) {   // show a status instead of zeros
    display.setCursor(0, 0);
    display.print(WiFi.status() == WL_CONNECTED ? "Loading weather..." : "No Wi-Fi...");
    display.display();
    return;
  }

  // Top row: icons side by side
  drawWeatherIcon(currIcon, 0, 0);
  drawWeatherIcon(nextIcon, 12, 0);

  // Line 1: Now and humidity (to right of icons)
  display.setCursor(28, 0);
  display.printf("Now:%3.0fF H:%2d%%", currTempF, currHumidity);

  // Line 2: current description
  display.setCursor(28, 8);   // right of the icons, which reach down to y=11
  display.print(currDesc);

  // Line 3: forecast temp and description
  display.setCursor(0, 16);
  display.printf("3h:%3.0fF ", nextTempF);
  display.print(nextDesc);

  // Line 4: high/low
  display.setCursor(0, 24);
  display.printf("H:%2.0fF L:%2.0fF", todayHighF, todayLowF);

  display.display();
}

void drawWeatherIcon(const String& ic, int x, int y) {
  // 8×8 icons
  if (ic.startsWith("01")) {
    // sun
    display.fillCircle(x+4, y+4, 2, SSD1306_WHITE);
    const int rx[8] = {4,7,8,7,4,1,0,1}, ry[8] = {0,1,4,7,8,7,4,1};
    for (int i=0; i<8; i++) display.drawLine(x+4, y+4, x+rx[i], y+ry[i], SSD1306_WHITE);
  }
  else if (ic.startsWith("02") || ic.startsWith("03") || ic.startsWith("04")) {   // few, scattered, broken clouds (09 and 10 are rain, tested below)
    // clouds
    display.fillCircle(x+3, y+5, 3, SSD1306_WHITE);
    display.fillCircle(x+7, y+5, 3, SSD1306_WHITE);
    display.fillRect(x+3, y+5, 7, 4, SSD1306_WHITE);
  }
  else if (ic.startsWith("09") || ic.startsWith("10")) {
    // rain
    display.fillCircle(x+3, y+4, 3, SSD1306_WHITE);
    display.fillCircle(x+7, y+4, 3, SSD1306_WHITE);
    display.fillRect(x+3, y+4, 7, 4, SSD1306_WHITE);
    display.drawLine(x+4, y+9, x+4, y+11, SSD1306_WHITE);
    display.drawLine(x+6, y+9, x+6, y+11, SSD1306_WHITE);
    display.drawLine(x+8, y+9, x+8, y+11, SSD1306_WHITE);
  }
  else if (ic.startsWith("13")) {
    // snow
    display.fillCircle(x+3, y+4, 3, SSD1306_WHITE);
    display.fillCircle(x+7, y+4, 3, SSD1306_WHITE);
    display.fillRect(x+3, y+4, 7, 4, SSD1306_WHITE);
    for (int dx=4; dx<=8; dx+=2) display.drawPixel(x+dx, y+10, SSD1306_WHITE);
  }
  else {
    // fallback cloud
    display.fillCircle(x+4, y+5, 3, SSD1306_WHITE);
    display.fillCircle(x+8, y+5, 3, SSD1306_WHITE);
    display.fillRect(x+4, y+5, 7, 4, SSD1306_WHITE);
  }
}
