/*
  Alpha Vantage stock ticker
  Board: ESP32. Display: SSD1306 128x32 OLED, I2C 0x3C, default pins (SDA GPIO21, SCL GPIO22).
  Fetches GLOBAL_QUOTE prices for AAPL, GOOGL, MSFT, AMZN every 4 hours (plus once at boot)
  and lists them on the four lines of the display, keeping the last good price per symbol.
  Libraries (Library Manager): ArduinoJson (v6 or v7), Adafruit SSD1306, Adafruit GFX Library.
  Configure: secrets.h with WIFI_SSID, WIFI_PASSWORD, ALPHAVANTAGE_API_KEY.
  Limits: free tier is 25 calls/day; 4 symbols every 4 h is 24 calls, and each reboot spends 4
  more. HTTPS uses setInsecure() (encrypted, server certificate not verified).
*/
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// ── Credentials & API ────────────────────────────────────────────────
const char* ssid       = WIFI_SSID;
const char* password   = WIFI_PASSWORD;
const char* apiKey     = ALPHAVANTAGE_API_KEY;
const char* apiBaseURL = "https://www.alphavantage.co/query?function=GLOBAL_QUOTE&symbol=";

// ── Tickers ──────────────────────────────────────────────────────────
const char* symbols[] = { "AAPL", "GOOGL", "MSFT", "AMZN" };
const uint8_t symbolCount = sizeof(symbols) / sizeof(symbols[0]);

// ── OLED Setup ───────────────────────────────────────────────────────
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ── Timing & State ───────────────────────────────────────────────────
volatile bool wifiReady = false;
unsigned long lastUpdate = 0;
const unsigned long updateInterval = 4UL * 60UL * 60UL * 1000UL; // 4 hours: 4 symbols x 6 refreshes = 24 calls a day, inside the free Alpha Vantage limit of 25
uint8_t nextSymbolIndex = 0;
bool everConnected = false;   // fetch immediately only on the first connection
String prices[sizeof(symbols) / sizeof(symbols[0])];   // last good price per symbol ("" = none yet)

// ── Forward Declarations ────────────────────────────────────────────
void onGotIP          (WiFiEvent_t event, WiFiEventInfo_t info);
void onDisconnected   (WiFiEvent_t event, WiFiEventInfo_t info);
void initWiFi();
void fetchAndDisplay();

void setup() {
  Serial.begin(115200);
  delay(500);

  // OLED init
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("[ERROR] OLED init failed!");
    while (true);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0,0);
  display.println("Starting...");
  display.display();

  // Wi‑Fi & events
  initWiFi();
}

void loop() {
  unsigned long now = millis();
  if (wifiReady && (now - lastUpdate >= updateInterval)) {
    lastUpdate = now;
    fetchAndDisplay();
    nextSymbolIndex = (nextSymbolIndex + 1) % symbolCount;
  }
}

// ── Wi‑Fi Initialization ─────────────────────────────────────────────
void initWiFi() {
  // Clean up any old state
  WiFi.disconnect(true, true);
  wifiReady = false;

  // Register event handlers
  WiFi.onEvent(onGotIP,        ARDUINO_EVENT_WIFI_STA_GOT_IP);
  WiFi.onEvent(onDisconnected, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

  // Set up and connect
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  Serial.printf("[WiFi] Connecting to %s\n", ssid);
}

// ── Event: Got IP ────────────────────────────────────────────────────
void onGotIP(WiFiEvent_t event, WiFiEventInfo_t info) {
  Serial.print("[WiFi] CONNECTED, IP=");
  Serial.println(WiFi.localIP());
  wifiReady = true;
  // First connection only: fetch right away, then every updateInterval (reconnects must not burn API calls)
  if (!everConnected) {
    everConnected = true;
    lastUpdate = millis() - updateInterval;
  }
}

// ── Event: Disconnected ──────────────────────────────────────────────
void onDisconnected(WiFiEvent_t event, WiFiEventInfo_t info) {
  Serial.printf(
    "[WiFi] DISCONNECTED, reason=%d\n",
    info.wifi_sta_disconnected.reason
  );
  wifiReady = false;
  // Try to reconnect in background
  WiFi.reconnect();
}

// ── Fetch Quotes & Update OLED ──────────────────────────────────────
void fetchAndDisplay() {
  // Fetch every symbol; keep the previous price when a call fails
  for (uint8_t i = 0; i < symbolCount; i++) {
    String url = String(apiBaseURL) + symbols[i] + "&apikey=" + apiKey;   // never printed: it holds the key
    WiFiClientSecure client;
    client.setInsecure();   // encrypted, server certificate not verified
    HTTPClient http;
    http.setTimeout(8000);
    http.begin(client, url);
    int code = http.GET();

    if (code == HTTP_CODE_OK) {
      String payload = http.getString();
      DynamicJsonDocument doc(1024);   // "Global Quote" has 10 members
      if (deserializeJson(doc, payload) == DeserializationError::Ok) {
        const char* p = doc["Global Quote"]["05. price"].as<const char*>();
        if (p) prices[i] = p;
        else Serial.printf("[AV] %s: no price in reply (rate limit?)\n", symbols[i]);
      } else {
        Serial.println("[JSON] parse error");
      }
    } else {
      Serial.printf("[HTTP] %s err %d\n", symbols[i], code);
    }
    http.end();
    delay(200);  // respect rate limits
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  for (uint8_t line = 0; line < symbolCount; line++) {
    uint8_t idx = (nextSymbolIndex + line) % symbolCount;
    display.setCursor(0, line * 8);
    display.printf("%s: $%s", symbols[idx], prices[idx].length() ? prices[idx].c_str() : "---");
  }
  display.display();
}
