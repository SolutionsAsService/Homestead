/*
  Finnhub stock and weather clock (Powered by Finnhub, https://finnhub.io)
  Board: ESP32. Display: SSD1306 128x32 OLED, I2C 0x3C, default pins (SDA GPIO21, SCL GPIO22).
  Line 1 time/date (NTP, US Mountain Time with DST), line 2 Taos temperature (F) and description,
  line 3 humidity and wind (mph) from OpenWeatherMap every 10 min (HTTPS), line 4 a scrolling
  price line for AAPL GOOGL MSFT AMZN TSLA NFLX from Finnhub (one symbol every 10 s, so each
  symbol refreshes once a minute: 6 calls/min of the free 60/min).
  Libraries (Library Manager): ArduinoJson (v6 or v7), Adafruit SSD1306, Adafruit GFX Library.
  Configure: secrets.h with WIFI_SSID, WIFI_PASSWORD, OWM_API_KEY, FINNHUB_API_KEY.
  Limits: HTTPS uses setInsecure() (encrypted, server certificate not verified).
*/
// Finance Clock with Finnhub API – Powered by Finnhub  
// Attribution required by Finnhub: https://finnhub.io

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <time.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// —— User Config —— //
const char* ssid       = WIFI_SSID;
const char* password   = WIFI_PASSWORD;
const char* city       = "Taos";
const char* country    = "US";
const char* owmKey     = OWM_API_KEY;
const char* fhKey      = FINNHUB_API_KEY;
const char* ntpServer  = "pool.ntp.org";
const char* timezone   = "MST7MDT,M3.2.0,M11.1.0";  // Mountain time with US DST rule

// —— Intervals —— //
const unsigned long WEATHER_INTERVAL = 10UL * 60UL * 1000UL;  // 10 min
const unsigned long NTP_INTERVAL     = 30UL * 60UL * 1000UL;  // 30 min
const unsigned long STOCK_INTERVAL   =  1UL * 60UL * 1000UL;  // 1 min

// —— OLED config —— //
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// —— State —— //
unsigned long lastWeather = 0, lastNTP = 0, lastStock = 0;
float   tempF = 0.0;
int     humidity = 0;
float   windSpeed = 0.0;
String  weatherDesc = "";
String  scrollText = "";
int16_t scrollX = 0, scrollW = 0;

// —— Six stock symbols —— //
const char* symbols[] = {
  "AAPL", "GOOGL", "MSFT", "AMZN", "TSLA", "NFLX"
};
const uint8_t symbolCount = sizeof(symbols) / sizeof(symbols[0]);
String quotes[sizeof(symbols) / sizeof(symbols[0])];   // last good "SYM:$price" per symbol
uint8_t stockIdx = 0;                                  // next symbol to fetch

// ── Prototypes ───────────────────────────────────
void connectWiFi();
void ensureWiFi();
bool syncTime();
void fetchWeather();
void fetchStocks();
void drawDisplay();

void setup() {
  Serial.begin(115200);
  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("[ERROR] OLED init failed");
    while (true);
  }
  display.clearDisplay();

  connectWiFi();
  syncTime();            // initial NTP sync
  fetchWeather();        // immediate weather
  for (uint8_t i = 0; i < symbolCount; i++) fetchStocks();   // immediate stocks (one symbol per call)
}

void loop() {
  ensureWiFi();
  unsigned long now = millis();
  if (now - lastNTP     > NTP_INTERVAL)     syncTime();
  if (now - lastWeather > WEATHER_INTERVAL) fetchWeather();
  if (now - lastStock   > STOCK_INTERVAL / symbolCount) fetchStocks();   // one symbol per pass keeps the scroll moving
  drawDisplay();
  delay(100);
}

// ── Wi‑Fi & NTP ─────────────────────────────────
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.printf("WiFi connecting \"%s\"…\n", ssid);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(500);
    Serial.print('.');
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nWiFi up, IP=%s\n",
      WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nWiFi failed");
  }
}

// Re-join Wi-Fi if the link dropped (tried at most every 15 s)
void ensureWiFi() {
  static unsigned long lastTry = 0;
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastTry < 15000UL) return;
  lastTry = millis();
  Serial.println("WiFi down, reconnecting");
  WiFi.disconnect();
  WiFi.begin(ssid, password);
}

bool syncTime() {
  Serial.println("Syncing NTP…");
  configTzTime(timezone, ntpServer);
  struct tm tm;
  int retries = 0;
  while (!getLocalTime(&tm) && retries < 3) {
    Serial.println("  retry NTP");
    delay(2000);
    retries++;
  }
  lastNTP = millis();
  return (retries < 3);
}

// ── Fetch Weather (Imperial) ─────────────────────
void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    lastWeather = millis() - WEATHER_INTERVAL + 30000UL;   // no Wi-Fi: retry in 30 s
    return;
  }
  String url = String("https://api.openweathermap.org/data/2.5/weather?q=")
             + city + "," + country
             + "&units=imperial&appid=" + owmKey;
  WiFiClientSecure client; client.setInsecure();   // key is encrypted; server certificate not verified
  HTTPClient http; http.setTimeout(8000); http.begin(client, url);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    String body = http.getString();
    DynamicJsonDocument doc(2048);
    if (!deserializeJson(doc, body)) {
      tempF       = doc["main"]["temp"].as<float>();     // °F
      humidity    = doc["main"]["humidity"].as<int>();   // %
      windSpeed   = doc["wind"]["speed"].as<float>();    // mph (units=imperial)
      weatherDesc = String((const char*)doc["weather"][0]["description"])
                     .substring(0, 12);                  // desc
      Serial.println("Weather updated");
    }
  } else {
    Serial.printf("[HTTP] Weather err: %d\n", code);
  }
  http.end();
  lastWeather = millis();
}

// ── Fetch ONE Stock per call & rebuild the scroll ─
void fetchStocks() {
  if (WiFi.status() != WL_CONNECTED) return;
  const char* s = symbols[stockIdx];
  uint8_t idx = stockIdx;
  stockIdx = (stockIdx + 1) % symbolCount;
  String url = String("https://finnhub.io/api/v1/quote?symbol=")
             + s + "&token=" + fhKey;                // Finnhub quote (URL holds the key: never printed)
  WiFiClientSecure client; client.setInsecure();     // encrypted; server certificate not verified
  HTTPClient http; http.setTimeout(8000); http.begin(client, url);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    String body = http.getString();
    DynamicJsonDocument doc(512);
    if (!deserializeJson(doc, body)) {
      float price = doc["c"].as<float>();             // current price
      if (price > 0) quotes[idx] = String(s) + ":$" + String(price, 2) + "   ";
    }
  } else {
    Serial.printf("[HTTP] Stock err %d for %s\n", code, s);
  }
  http.end();
  lastStock = millis();

  // Rebuild the scroll text from the last good quotes (a failed call keeps the old one)
  String newText = "";
  for (uint8_t i = 0; i < symbolCount; i++) newText += quotes[i];
  bool wasEmpty = (scrollText.length() == 0);
  scrollText = newText;
  int16_t x1, y1; uint16_t w, h;
  display.setTextSize(1);
  display.getTextBounds(scrollText, 0, 0, &x1, &y1, &w, &h);
  scrollW = w;
  if (wasEmpty) scrollX = SCREEN_WIDTH;
}

// ── Draw All Lines ───────────────────────────────
void drawDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  // Line 1: Time & Date
  struct tm tm; char buf1[20];
  if (getLocalTime(&tm, 0)) {   // 0 ms timeout: never stall the scroll
    strftime(buf1, sizeof(buf1), "%I:%M %p %m-%d-%y", &tm);
  } else {
    strcpy(buf1, "Time N/A");
  }
  display.setCursor(0, 0);
  display.print(buf1);

  // Line 2: Temp °F + Weather
  display.setCursor(0, 8);
  display.printf("T:%.0f%cF %s", tempF, (char)247, weatherDesc.c_str());   // (char)247 is the degree sign in the default font

  // Line 3: Humidity & Wind
  display.setCursor(0, 16);
  display.printf("H:%d%% W:%.1f mph", humidity, windSpeed);

  // Line 4: Scrolling Finance
  display.setCursor(scrollX, 24);
  display.print(scrollText);
  if (--scrollX < -scrollW) scrollX = SCREEN_WIDTH;

  display.display();
}
