// online-LED-control: web page with ON/OFF buttons for a red and a green LED. Buttons POST to /red/on, /red/off,
// /green/on, /green/off and the board answers 303 back to /. The OLED shows the IP.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x).
// Hardware: red LED on GPIO25, green LED on GPIO26 (each with a series resistor; use a transistor above ~12 mA);
//           SSD1306 128x32 OLED (optional) on SDA GPIO21, SCL GPIO22.
// Libraries (Library Manager): "Adafruit GFX Library", "Adafruit SSD1306". WiFi, WebServer and Wire ship with the ESP32 core.
// Configure: copy secrets.example.h to secrets.h and set WIFI_SSID and WIFI_PASSWORD.
// Limits:   no authentication: trusted network only. LED state is not saved; both LEDs start off. Wi-Fi retry every 10 s.

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <pgmspace.h>  // for PROGMEM/FPSTR
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// ——— Wi‑Fi credentials ———
const char* ssid     = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// ——— OLED setup ———
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
#define OLED_ADDR     0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool displayOk = false;   // false if the OLED did not answer; the LED server does not need it

// ——— LED pins & state ———
const int redLedPin   = 25;
const int greenLedPin = 26;
bool redState   = false;
bool greenState = false;

// ——— Synchronous web server ———
WebServer server(80);

// ——— HTML page stored in flash ———
static const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 LED Control</title>
  <style>
    body { font-family: Arial; text-align: center; margin-top: 2em; }
    .button { padding: 16px 40px; margin: 8px; font-size: 24px; cursor: pointer; border: none; }
    form { display: inline; }
    .on  { background-color: #4CAF50; color: white; }
    .off { background-color: #f44336; color: white; }
  </style>
</head><body>
  <h1>ESP32 LED Control</h1>
  <p>Red LED: %RED%</p>
  <p>
    <form method="POST" action="/red/on"><button class="button on">ON</button></form>
    <form method="POST" action="/red/off"><button class="button off">OFF</button></form>
  </p>
  <p>Green LED: %GREEN%</p>
  <p>
    <form method="POST" action="/green/on"><button class="button on">ON</button></form>
    <form method="POST" action="/green/off"><button class="button off">OFF</button></form>
  </p>
</body></html>
)rawliteral";

// ——— Handlers ———
void handleRoot() {
  // Load template from flash, replace placeholders, send it
  String page = FPSTR(htmlPage);                      // FPSTR casts PROGMEM to FlashStringHelper
  page.replace("%RED%",   redState   ? "ON" : "OFF");
  page.replace("%GREEN%", greenState ? "ON" : "OFF");
  server.send(200, "text/html", page);
}

void handleRedOn() {
  redState = true;
  digitalWrite(redLedPin, HIGH);
  server.sendHeader("Location", "/", true);
  server.send(303, "text/plain", "");   // 303: browser re-GETs "/" after the POST
}

void handleRedOff() {
  redState = false;
  digitalWrite(redLedPin, LOW);
  server.sendHeader("Location", "/", true);
  server.send(303, "text/plain", "");   // 303: browser re-GETs "/" after the POST
}

void handleGreenOn() {
  greenState = true;
  digitalWrite(greenLedPin, HIGH);
  server.sendHeader("Location", "/", true);
  server.send(303, "text/plain", "");   // 303: browser re-GETs "/" after the POST
}

void handleGreenOff() {
  greenState = false;
  digitalWrite(greenLedPin, LOW);
  server.sendHeader("Location", "/", true);
  server.send(303, "text/plain", "");   // 303: browser re-GETs "/" after the POST
}

void setup() {
  Serial.begin(115200);

  // OLED init (I²C on 21=SDA, 22=SCL)
  Wire.begin(21, 22);
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (!displayOk) {
    Serial.println("OLED init failed; continuing without display");
  }
  if (displayOk) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
  }

  // LED pins (if >12 mA each, drive via MOSFET)
  pinMode(redLedPin,   OUTPUT);
  pinMode(greenLedPin, OUTPUT);
  digitalWrite(redLedPin,   LOW);
  digitalWrite(greenLedPin, LOW);

  // Connect to Wi‑Fi
  if (displayOk) {
    display.clearDisplay();
    display.setCursor(0,0);
    display.println("Connecting WiFi...");
    display.display();
  }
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
  if (displayOk) {
    display.clearDisplay();
    display.setCursor(0,0);
    display.println("WiFi Connected");
    display.print("IP: "); display.println(WiFi.localIP());
    display.display();
  }

  // Route setup
  server.on("/",         HTTP_GET, handleRoot);
  server.on("/red/on",   HTTP_POST, handleRedOn);
  server.on("/red/off",  HTTP_POST, handleRedOff);
  server.on("/green/on", HTTP_POST, handleGreenOn);
  server.on("/green/off",HTTP_POST, handleGreenOff);

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  // Keep Wi‑Fi alive: one retry every 10 s instead of one per loop pass
  static unsigned long lastReconnect = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - lastReconnect > 10000) {
    lastReconnect = millis();
    WiFi.reconnect();
  }
  server.handleClient();  // process HTTP requests
}
