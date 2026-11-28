// basicFunction: reads the ESP32 internal hall sensor and shows it on the OLED, on Serial and on a web page
// (GET / polls GET /hall every second).
// Board:    classic ESP32 with arduino-esp32 core 2.x. On core 3.x and on S2/S3/C3 there is no hall sensor
//           API, so the sketch compiles but /hall always reads 0.
// Hardware: SSD1306 128x32 OLED (optional) on SDA GPIO21, SCL GPIO22. The hall sensor is internal (GPIO36/39 are used by it).
// Libraries (Library Manager): "Adafruit GFX Library", "Adafruit SSD1306". WiFi, WebServer and Wire ship with the core.
// Configure: copy secrets.example.h to secrets.h and set WIFI_SSID and WIFI_PASSWORD.
// Limits:   if Wi-Fi fails at boot the server still starts and Wi-Fi is retried every 15 s. No authentication: trusted network only.

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// Replace with your Wi-Fi credentials
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// OLED display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32  // Using a 32-pixel tall display for this example
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Web server running on port 80
WebServer server(80);

int hallValue = 0; // Global variable to store hall sensor data
bool displayOk = false;   // false if the OLED did not answer; the web page does not need it

// Hall sensor read. The internal hall sensor exists only on the classic ESP32 and the Arduino
// hallRead() was removed in arduino-esp32 core 3.x, so there (and on S2/S3/C3) this returns 0.
int readHall() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  return 0;
#elif defined(CONFIG_IDF_TARGET_ESP32)
  return hallRead();
#else
  return 0;
#endif
}

// HTML page for web display
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
  <head>
    <meta charset='utf-8'>
    <title>ESP32 Edge Sensor</title>
    <style>
      body { font-family: Arial; text-align: center; margin-top: 50px; }
      h1 { color: #007ACC; }
      p { font-size: 20px; color: #333; }
    </style>
  </head>
  <body>
    <h1>ESP32 Edge Sensor</h1>
    <p>Hall Sensor Value: <span id='hall'>0</span></p>
    <script>
      setInterval(() => {
        fetch('/hall').then(response => response.text()).then(data => {
          document.getElementById('hall').innerText = data;
        });
      }, 1000);
    </script>
  </body>
</html>
)rawliteral";

// Handler for root URL "/"
void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

// Handler for "/hall" that returns the current hall sensor value
void handleHallSensor() {
  hallValue = readHall();
  server.send(200, "text/plain", String(hallValue));
}

void setup() {
  Serial.begin(115200);

  // Initialize OLED display at I2C address 0x3C
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  Serial.println("Note: no hall sensor API on arduino-esp32 core 3.x; /hall will always read 0");
#endif
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!displayOk) {
    Serial.println(F("SSD1306 init failed; continuing without display"));
  }
  if (displayOk) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 5);
    display.println("Connecting to WiFi...");
    display.display();
  }

  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 20) {
    delay(500);
    Serial.print(".");
    attempt++;
    
    // Optionally, update OLED with attempt count
    if (displayOk) {
      display.clearDisplay();
      display.setCursor(10, 5);
      display.print("Attempt ");
      display.print(attempt);
      display.print(": ");
      display.println(WiFi.status());
      display.display();
    }
  }
  
  if (displayOk) {
    display.clearDisplay();
    display.setCursor(10, 5);
  }
  if (WiFi.status() == WL_CONNECTED) {
    if (displayOk) {
      display.println("WiFi Connected!");
      display.setCursor(10, 20);
      display.print("IP: ");
      display.println(WiFi.localIP());
    }
    Serial.println("\nWiFi Connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    if (displayOk) display.println("WiFi Connection Failed!");
    Serial.println("\nWiFi Connection Failed!");
  }
  if (displayOk) {
    display.display();
    delay(2000);
    display.clearDisplay();
  }

  // Set up web server routes
  server.on("/", handleRoot);
  server.on("/hall", handleHallSensor);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();

  // Retry Wi-Fi every 15 s if it is down (non-blocking)
  static unsigned long lastWifiTry = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - lastWifiTry > 15000) {
    lastWifiTry = millis();
    WiFi.reconnect();
  }

  // Update OLED and Serial once per second; the web server is served on every pass
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();
    hallValue = readHall();

    if (displayOk) {
      // 128x32 display: one size-2 line ("Hall:" + value, up to 10 characters) fits at y=8
      display.clearDisplay();
      display.setTextSize(2);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 8);
      display.print("Hall:");
      display.print(hallValue);
      display.display();
    }

    Serial.print("Hall Sensor Value: ");
    Serial.println(hallValue);
  }
}
