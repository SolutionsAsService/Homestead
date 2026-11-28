// BasicServer: connects to Wi-Fi and serves one static HTML page on port 80.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x).
// Hardware: SSD1306 128x32 OLED at I2C address 0x3C (optional: the sketch runs without it).
// Wiring:   OLED SDA -> GPIO21, SCL -> GPIO22 (ESP32 default I2C pins).
// Libraries (Library Manager): "Adafruit GFX Library", "Adafruit SSD1306". WiFi, WebServer, Wire come with the ESP32 core.
// Configure: copy secrets.example.h to secrets.h and set WIFI_SSID and WIFI_PASSWORD.
// Limits:   Wi-Fi wait is 20 s; if it fails the server still starts but nothing retries until reset.
//           No authentication: trusted network only.

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// Replace with your network credentials
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// OLED display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Web server running on port 80
WebServer server(80);

bool displayOk = false;   // false if the OLED did not answer; the web server does not need it

// HTML content for the webpage
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
  <head>
    <meta charset="utf-8">
    <title>ESP32 Web Server</title>
    <style>
      body { font-family: Arial; text-align: center; margin-top: 50px; }
      h1 { color: #007ACC; }
    </style>
  </head>
  <body>
    <h1>Hello from ESP32!</h1>
    <p>This is a simple webpage served from an ESP32.</p>
  </body>
</html>
)rawliteral";

// Handle root URL "/"
void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

void setup() {
  Serial.begin(115200);

  // Initialize OLED display (using 0x3C as the I2C address)
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if(!displayOk) {
    Serial.println(F("SSD1306 init failed; continuing without display"));
  }
  if (displayOk) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Show initial message
    display.setCursor(0, 0);
    display.println("Connecting to Wi-Fi...");
    display.display();
  }

  // Begin Wi-Fi connection
  WiFi.begin(ssid, password);
  Serial.print("Connecting to Wi-Fi");

  // Wait up to 20 seconds
  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 40) {
    delay(500);
    Serial.print(".");
    attempt++;

    // Update OLED with attempt count and current WiFi.status() code
    if (displayOk) {
      display.clearDisplay();
      display.setCursor(2, 2);
      display.print("Attempt ");
      display.print(attempt);
      display.print(": ");
      display.println(WiFi.status());
      display.display();
    }
  }

  if (displayOk) display.clearDisplay();
  if(WiFi.status() == WL_CONNECTED) {
    if (displayOk) {
      display.setCursor(0, 0);
      display.println("Wi-Fi Connected!");
      display.print("IP: ");
      display.println(WiFi.localIP());
    }
    Serial.println("\nWi-Fi Connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    if (displayOk) {
      display.setCursor(0, 0);
      display.println("Wi-Fi Connection Failed!");
    }
    Serial.println("\nWi-Fi Connection Failed!");
  }
  if (displayOk) display.display();
  delay(2000);

  // Set up the web server
  server.on("/", handleRoot);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  // Listen for client connections
  server.handleClient();
}
