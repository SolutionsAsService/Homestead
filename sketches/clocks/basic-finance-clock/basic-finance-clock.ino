/*
  Weather and stock ticker clock
  Board: ESP32. Display: SSD1306 128x32 OLED, I2C 0x3C, default pins (SDA GPIO21, SCL GPIO22).
  Line 1 time/date (NTP, US Mountain Time with DST), line 2 Taos temperature C/F and
  line 3 description, humidity, wind (m/s) from OpenWeatherMap (every 10 min, HTTPS),
  line 4 a scrolling price line for AAPL, GOOGL, MSFT, AMZN from Alpha Vantage.
  Libraries (Library Manager): ArduinoJson (v6 or v7), Adafruit SSD1306, Adafruit GFX Library.
  Configure: secrets.h with WIFI_SSID, WIFI_PASSWORD, OWM_API_KEY, ALPHAVANTAGE_API_KEY.
  Limits: Alpha Vantage free tier is 25 calls/day; 4 symbols every 4 h is 24 calls, and each
  reboot spends 4 more. HTTPS uses setInsecure() (encrypted, server not verified).
*/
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
const char* avKey      = ALPHAVANTAGE_API_KEY;
const char* ntpServer  = "pool.ntp.org";
const char* timezone   = "MST7MDT,M3.2.0,M11.1.0"; // Mountain time with US DST rule

// —— Intervals —— //
const unsigned long WEATHER_INTERVAL = 10UL * 60UL * 1000UL;  // 10 min
const unsigned long NTP_INTERVAL     = 30UL * 60UL * 1000UL;  // 30 min
const unsigned long STOCK_INTERVAL   = 4UL * 60UL * 60UL * 1000UL;   // 4 h: the free Alpha Vantage tier allows 25 calls a day and each refresh makes one per symbol

// —— OLED config —— //
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// —— State —— //
unsigned long lastWeather = 0, lastNTP = 0, lastStock = 0;
float   tempC=0, tempF=0; 
int     humidity=0; 
float   windSpeed=0;
String  weatherDesc="";
String  scrollText="";
int16_t scrollX=0, scrollW=0;

// Stock symbols
const char* symbols[] = { "AAPL", "GOOGL", "MSFT", "AMZN" };
const uint8_t symbolCount = sizeof(symbols)/sizeof(symbols[0]);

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
  // OLED init
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("[ERROR] OLED init failed");
    while (1);
  }
  display.clearDisplay();
  connectWiFi();
  syncTime();           // initial sync
  fetchWeather();       // immediate weather
  fetchStocks();        // immediate stocks
}

void loop() {
  ensureWiFi();
  unsigned long now = millis();
  if (now - lastNTP   > NTP_INTERVAL)   syncTime();
  if (now - lastWeather > WEATHER_INTERVAL) fetchWeather();
  if (now - lastStock   > STOCK_INTERVAL)   fetchStocks();
  drawDisplay();
  delay(100);
}

// ── Wi‑Fi & NTP ─────────────────────────────────
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.printf("WiFi connecting \"%s\"…\n", ssid);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis()-start < 10000) {
    delay(500);
    Serial.print('.');
  }
  if (WiFi.status()==WL_CONNECTED) {
    Serial.printf("\nWiFi up, IP=%s\n", WiFi.localIP().toString().c_str());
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
  int retries=0;
  while (!getLocalTime(&tm) && retries<3) {
    Serial.println("  retry NTP");
    delay(2000);
    retries++;
  }
  lastNTP = millis();
  return retries<3;
}

// ── Fetch Weather ─────────────────────────────────
void fetchWeather() {
  if (WiFi.status()!=WL_CONNECTED) {
    lastWeather = millis() - WEATHER_INTERVAL + 30000UL;   // no Wi-Fi: retry in 30 s
    return;
  }
  String url = String("https://api.openweathermap.org/data/2.5/weather?q=")
             + city + "," + country
             + "&units=metric&appid=" + owmKey;
  WiFiClientSecure client; client.setInsecure();   // key is encrypted; server certificate not verified
  HTTPClient http; http.setTimeout(8000); http.begin(client, url);
  int code = http.GET();
  if (code==HTTP_CODE_OK) {
    String body = http.getString();
    DynamicJsonDocument doc(4096);
    if (!deserializeJson(doc, body)) {
      tempC     = doc["main"]["temp"].as<float>();
      tempF     = tempC * 9/5 + 32;
      humidity  = doc["main"]["humidity"].as<int>();
      windSpeed = doc["wind"]["speed"].as<float>();
      weatherDesc = String((const char*)doc["weather"][0]["description"]).substring(0,10);
      Serial.println("Weather updated");
    }
  }
  http.end();
  lastWeather = millis();
}

// ── Fetch Stocks & Prepare Scroll ────────────────
void fetchStocks() {
  if (WiFi.status()!=WL_CONNECTED) {
    lastStock = millis() - STOCK_INTERVAL + 60000UL;   // no Wi-Fi: retry in 1 min (no API calls used)
    return;
  }
  String newText = "";   // built aside so a failed refresh keeps the old ticker
  for (uint8_t i=0; i<symbolCount; i++) {
    const char* s = symbols[i];
    String url = String("https://www.alphavantage.co/query?function=GLOBAL_QUOTE&symbol=")
               + s + "&apikey=" + avKey;
    WiFiClientSecure client; client.setInsecure();
    HTTPClient http; http.setTimeout(8000); http.begin(client, url);
    int code = http.GET();
    if (code==HTTP_CODE_OK) {
      String body = http.getString();
      DynamicJsonDocument doc(1024);   // "Global Quote" has 10 members
      if (!deserializeJson(doc, body)) {
        const char* p = doc["Global Quote"]["05. price"].as<const char*>();
        if (p) newText += String(s) + ":$" + p + "   ";   // rate-limit replies have no price
      }
    }
    http.end();
    delay(200);
  }
  if (newText.length() > 0) scrollText = newText;
  // compute scroll width
  int16_t x1,y1; uint16_t w,h;
  display.setTextSize(1);
  display.getTextBounds(scrollText, 0, 0, &x1, &y1, &w, &h);
  scrollW = w;
  scrollX = SCREEN_WIDTH;
  lastStock = millis();
}

// ── Draw All Lines ───────────────────────────────
void drawDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  // Line 1: Time & Date
  struct tm tm;
  char buf1[20];
  if (getLocalTime(&tm, 0)) {   // 0 ms timeout: never stall the scroll
    strftime(buf1, sizeof(buf1), "%I:%M %p %m-%d-%y", &tm);
  } else strcpy(buf1, "Time N/A");
  display.setCursor(0,0);
  display.print(buf1);

  // Line 2: Temp C & F
  display.setCursor(0,8);
  display.printf("T:%.1fC/%.1fF", tempC, tempF);

  // Line 3: Weather | Humidity | Wind
  display.setCursor(0,16);
  display.printf("%.8s H:%d%% W:%.0f",   // max 20 chars; wind in m/s
                 weatherDesc.c_str(), humidity, windSpeed);

  // Line 4: Scrolling Finance
  display.setCursor(scrollX, 24);
  display.print(scrollText);
  scrollX--;
  if (scrollX < -scrollW) scrollX = SCREEN_WIDTH;

  display.display();
}
