// RSSI-server: small hand-written HTTP server on port 80. GET / serves a status page that polls GET /status
// ({"ip":..,"rssi":..}) every 2 s; other paths get 404. The OLED shows status, IP and RSSI.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x).
// Hardware: SSD1306 128x32 OLED (optional: the server runs without it).
// Wiring:   OLED SDA -> GPIO21, SCL -> GPIO22 (I2C address 0x3C).
// Libraries (Library Manager): "Adafruit GFX Library", "Adafruit SSD1306". WiFi and Wire ship with the ESP32 core.
// Configure: copy secrets.example.h to secrets.h and set WIFI_SSID and WIFI_PASSWORD.
// Limits:   one client at a time; the request line is read for at most 300 ms and 95 characters. Wi-Fi retry every 10 s.
//           No authentication: trusted network only.

#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// ——— Your Wi‑Fi credentials here ———
const char* ssid     = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// ——— OLED settings ———
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1       // not used
#define OLED_ADDR     0x3C     // 0x3C for 128×32 SSD1306
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ——— Web server on port 80 ———
WiFiServer server(80);

// ——— Simple HTML page ———
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>ESP32 Status</title>
  <style>
    body { font-family: sans-serif; text-align:center; margin-top:2em; }
    h1 { color: #0077cc; }
    p { font-size:1.1em; }
  </style>
</head>
<body>
  <h1>ESP32 Web Server</h1>
  <p>Status: <span id="status">Online</span></p>
  <p>IP: <span id="ip">...</span></p>
  <p>RSSI: <span id="rssi">...</span> dBm</p>
  <script>
    function update() {
      fetch('/status')
        .then(r => r.json())
        .then(j => {
          document.getElementById('ip').textContent = j.ip;
          document.getElementById('rssi').textContent = j.rssi;
        })
        .catch(console.error);
    }
    setInterval(update, 2000);
    update();
  </script>
</body>
</html>
)rawliteral";

bool displayOk = false;   // false if the OLED did not answer; the server does not need it

void setup() {
  Serial.begin(115200);

  // Init OLED
  Wire.begin(21, 22);
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);  // SSD1306_SWITCHCAPVCC, address 0x3C
  if (!displayOk) {
    Serial.println("OLED init failed; continuing without display");
  }
  if (displayOk) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Connect to Wi‑Fi
    display.setCursor(0,0);
    display.println("Connecting to Wi-Fi...");
    display.display();
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() != WL_CONNECTED) {
    if (displayOk) {
      display.clearDisplay();
      display.setCursor(0,0);
      display.println("WiFi Failed!");
      display.display();
    }
    // Let loop() handle reconnects
  } else {
    if (displayOk) {
      display.clearDisplay();
      display.setCursor(0,0);
      display.println("WiFi Connected");
      display.print("IP: ");
      display.println(WiFi.localIP());
      display.display();
    }
  }

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  // Reconnect Wi‑Fi if dropped: one attempt every 10 s, never blocking the loop
  static unsigned long lastReconnect = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - lastReconnect > 10000) {
    lastReconnect = millis();
    WiFi.reconnect();
  }

  // Update OLED every second
  static unsigned long lastOled = 0;
  if (displayOk && millis() - lastOled > 1000) {
    lastOled = millis();
    display.clearDisplay();
    display.setCursor(0,0);
    if (WiFi.status() == WL_CONNECTED) {
      display.println("Status: Online");
      display.print("IP: ");
      display.println(WiFi.localIP());
      display.print("RSSI:");
      display.println(WiFi.RSSI());    // real‑time RSSI
    } else {
      display.println("Status: Offline");
      display.println("Reconnecting...");
    }
    display.display();
  }

  // Handle HTTP clients
  WiFiClient client = server.available();
  if (client) {
    // Read only the request line, capped at 95 chars and 300 ms, so an idle or hostile
    // client cannot stall the loop or grow a String.
    char line[96];
    size_t n = 0;
    unsigned long t0 = millis();
    while (client.connected() && millis() - t0 < 300 && n < sizeof(line) - 1) {
      if (client.available()) {
        char c = (char)client.read();
        if (c == '\r' || c == '\n') break;
        line[n++] = c;
      } else {
        delay(1);
      }
    }
    line[n] = '\0';
    client.flush();

    // Serve JSON status
    if (strncmp(line, "GET /status ", 12) == 0 || strncmp(line, "GET /status?", 12) == 0) {
      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: application/json");
      client.println("Connection: close");
      client.println();
      client.printf("{\"ip\":\"%s\",\"rssi\":%d}", WiFi.localIP().toString().c_str(), WiFi.RSSI());
    }
    // Serve main page
    else if (strncmp(line, "GET / ", 6) == 0 || strncmp(line, "GET /?", 6) == 0) {
      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: text/html");
      client.println("Connection: close");
      client.println();
      client.print(htmlPage);
    }
    // Anything else (favicon, other paths, other methods)
    else {
      client.println("HTTP/1.1 404 Not Found");
      client.println("Connection: close");
      client.println();
    }
    delay(1);
    client.stop();
  }
}
