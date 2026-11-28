/*
  weather-clock-OLED-2: NTP clock plus OpenWeatherMap weather on a 128x32 OLED.
  Shows time and date, temperature in C and F, description, humidity, wind and a
  small weather icon. Weather refreshes every 10 min (retry after 60 s on failure),
  time re-syncs every 30 min (retry after 5 min on failure).
  Board: ESP32 (uses WiFi.h, HTTPClient.h). Needs WiFi.
  Hardware: SSD1306 128x32 OLED, I2C 0x3C, SDA GPIO21, SCL GPIO22.
  Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306, ArduinoJson.
  Configure: secrets.h with WIFI_SSID, WIFI_PASSWORD, OWM_API_KEY; set city, country
    and the POSIX time-zone string tzString below (default is Mountain time, Taos US).
  Limits: weather is fetched over HTTPS WITHOUT certificate checking (setInsecure),
    so the key is encrypted but the server is not verified; the display call can
    block up to 1 s per second while no time is known.
*/

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <WiFiClientSecure.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// —— User Config —— //
const char* ssid       = WIFI_SSID;
const char* password   = WIFI_PASSWORD;
const char* city       = "Taos";
const char* country    = "US";
const char* owmApiKey  = OWM_API_KEY;
const char* ntpServer  = "pool.ntp.org";
const char* tzString   = "MST7MDT,M3.2.0,M11.1.0"; // Mountain time with US DST rule (a bare "MST7MDT" has no rule)

// —— Intervals —— //
const unsigned long WEATHER_INTERVAL = 10UL * 60UL * 1000UL; // 10 min
const unsigned long NTP_INTERVAL     = 30UL * 60UL * 1000UL; // 30 min

// —— OLED config —— //
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_ADDR     0x3C
#define OLED_RESET    -1
#define SDA_PIN       21
#define SCL_PIN       22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// —— State —— //
unsigned long lastWeatherTry = 0;   // time of the last weather attempt (success or not)
bool          weatherOk      = false; // last attempt succeeded
unsigned long lastNTP        = 0;   // time of the last NTP attempt (success or not)
bool          ntpOk          = false;
const unsigned long RETRY_WEATHER_MS = 60UL * 1000UL;
const unsigned long RETRY_NTP_MS     = 5UL * 60UL * 1000UL;
const unsigned long WIFI_RETRY_MS    = 30UL * 1000UL;

float   tempC       = 0.0;
float   tempF       = 0.0;
int     humidity    = 0;
float   windSpeed   = 0.0;
String  weatherDesc = "";
String  iconCode    = "";

// —— Prototypes —— //
void connectWiFi();
void ensureWiFi();
bool syncTimeBlocking();
bool fetchWeather();
void retryWeatherFetch();
void retryTimeSync();
void drawDisplay();
void drawWeatherIcon(const String& ic, int x, int y);

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  // OLED init
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("ERROR: SSD1306 init failed");
    while (1) delay(1000);
  }
  display.clearDisplay();
  display.display();

  connectWiFi();
  if (!syncTimeBlocking()) {
    Serial.println("Error: initial NTP sync failed");
  }
  retryWeatherFetch(); // get weather immediately (one attempt; loop() retries)
}

void loop() {
  unsigned long now = millis();
  ensureWiFi();

  // Failed attempts retry sooner than the normal interval, successes wait the full one
  if (now - lastNTP > (ntpOk ? NTP_INTERVAL : RETRY_NTP_MS)) retryTimeSync();
  if (WiFi.status() == WL_CONNECTED &&
      now - lastWeatherTry > (weatherOk ? WEATHER_INTERVAL : RETRY_WEATHER_MS)) retryWeatherFetch();

  drawDisplay();
  delay(1000);
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.printf("Connecting to Wi‑Fi \"%s\"…\n", ssid);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    Serial.print('.');
    delay(500);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nConnected, IP=%s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nWi‑Fi failed; will retry in loop");
  }
}

void ensureWiFi() {
  // connectWiFi() blocks up to 10 s, so while offline try at most every WIFI_RETRY_MS
  static unsigned long lastTry = 0;
  if (WiFi.status() != WL_CONNECTED && (lastTry == 0 || millis() - lastTry >= WIFI_RETRY_MS)) {
    lastTry = millis();
    Serial.println("Wi‑Fi lost—reconnecting");
    WiFi.disconnect();
    connectWiFi();
  }
}

bool syncTimeBlocking() {
  Serial.println("Syncing NTP time…");
  configTzTime(tzString, ntpServer);
  struct tm tm;
  bool ok = false;
  for (int retries = 0; retries < 3 && !ok; retries++) {
    if (getLocalTime(&tm, 5000)) {
      ok = true;
    } else {
      Serial.printf("  retrying NTP (%d/3)…\n", retries+1);
      delay(1000);
    }
  }
  lastNTP = millis();   // stamp every attempt so a failure does not re-block on every loop pass
  ntpOk = ok;
  if (!ok) {
    Serial.println("NTP sync failed");
    return false;
  }
  Serial.printf("Time now: %04d-%02d-%02d %02d:%02d:%02d\n",
                tm.tm_year+1900, tm.tm_mon+1, tm.tm_mday,
                tm.tm_hour, tm.tm_min, tm.tm_sec);
  return true;
}

void retryTimeSync() {
  if (!syncTimeBlocking()) {
    Serial.println("Periodic NTP sync failed");
  }
}

// One weather request. Returns true only if fresh data was parsed and stored.
bool fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No Wi‑Fi—skipping weather");
    return false;
  }
  String url = String("https://api.openweathermap.org/data/2.5/weather?q=")
               + city + "," + country
               + "&units=metric&appid=" + owmApiKey;
  WiFiClientSecure client;
  client.setInsecure();          // hobby build: encrypts the key but does not verify the server
  HTTPClient http;
  http.setTimeout(8000);
  bool ok = false;
  if (http.begin(client, url)) {
    int code = http.GET();
    if (code == HTTP_CODE_OK) {
      String body = http.getString();
      DynamicJsonDocument doc(4096);
      DeserializationError err = deserializeJson(doc, body);
      if (!err && !doc["main"]["temp"].isNull()) {
        tempC       = doc["main"]["temp"].as<float>();
        tempF       = tempC * 9.0 / 5.0 + 32.0;
        humidity    = doc["main"]["humidity"].as<int>();
        windSpeed   = doc["wind"]["speed"].as<float>();
        weatherDesc = String((const char*)(doc["weather"][0]["description"] | ""))
                         .substring(0, 16);
        iconCode    = String((const char*)(doc["weather"][0]["icon"] | ""));
        Serial.println("Weather updated");
        ok = true;
      } else {
        Serial.println("JSON parse error or missing fields");
      }
    } else {
      Serial.printf("HTTP error: %d\n", code);   // the URL (with the key) is never printed
    }
    http.end();
  } else {
    Serial.println("HTTP begin failed");
  }
  return ok;
}

// A single attempt per call: the timestamp is set on every attempt, and weatherOk
// selects the retry delay in loop() (60 s after a failure, 10 min after a success).
void retryWeatherFetch() {
  weatherOk = fetchWeather();
  lastWeatherTry = millis();
  if (!weatherOk) {
    Serial.println("Weather fetch failed; will retry in 60 s");
  }
}

void drawDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  struct tm tm;
  char timeBuf[16], dateBuf[16];
  if (getLocalTime(&tm, 1000)) {
    strftime(timeBuf, sizeof(timeBuf), "%I:%M %p", &tm);   // 12‑hr w/ AM/PM
    strftime(dateBuf, sizeof(dateBuf), "%m-%d-%Y", &tm);

    display.setCursor(2, 0);   // Line 1
    display.print(timeBuf);
    display.print(" ");
    display.print(dateBuf);
  } else {
    display.setCursor(2, 0);
    display.print("Time N/A");
  }

  display.setCursor(2, 8);    // Line 2: both temps
  display.printf("T:%.1fC  %.1fF", tempC, tempF);

  display.setCursor(2, 16);   // Line 3
  display.print(weatherDesc);
  drawWeatherIcon(iconCode, SCREEN_WIDTH - 12, 16);

  display.setCursor(2, 24);   // Line 4: humidity & wind
  display.printf("H:%d%%  W:%.1fm/s", humidity, windSpeed);

  display.display();
}

void drawWeatherIcon(const String& ic, int x, int y) {
  if (ic.startsWith("01")) {
    // sun
    display.drawCircle(x+4, y+4, 3, SSD1306_WHITE);
    display.drawLine(x+4, y+0, x+4, y+2, SSD1306_WHITE);
    display.drawLine(x+4, y+6, x+4, y+8, SSD1306_WHITE);
    display.drawLine(x+0, y+4, x+2, y+4, SSD1306_WHITE);
    display.drawLine(x+6, y+4, x+8, y+4, SSD1306_WHITE);
  }
  else if (ic.startsWith("02") || ic.startsWith("03") || ic.startsWith("04")) {
    // cloud
    display.fillCircle(x+3, y+4, 3, SSD1306_WHITE);
    display.fillCircle(x+6, y+4, 3, SSD1306_WHITE);
    display.fillRect  (x+3, y+4, 6, 4, SSD1306_WHITE);
  }
  else if (ic.startsWith("09") || ic.startsWith("10")) {
    // rain
    display.fillCircle(x+3, y+4, 3, SSD1306_WHITE);
    display.fillCircle(x+6, y+4, 3, SSD1306_WHITE);
    display.fillRect  (x+3, y+4, 6, 4, SSD1306_WHITE);
    display.drawLine  (x+4, y+9, x+4, y+11, SSD1306_WHITE);
    display.drawLine  (x+6, y+9, x+6, y+11, SSD1306_WHITE);
  }
  else {
    // default cloud
    display.fillCircle(x+3, y+4, 3, SSD1306_WHITE);
    display.fillCircle(x+6, y+4, 3, SSD1306_WHITE);
    display.fillRect  (x+3, y+4, 6, 4, SSD1306_WHITE);
  }
}
