// calc-ngrok: form-based calculator for use behind an ngrok tunnel. GET / serves the form, POST /calculate
// answers with the page including the result. The OLED shows the Wi-Fi status and IP.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x).
// Hardware: SSD1306 128x32 OLED (optional: the server runs without it).
// Wiring:   OLED SDA -> GPIO21, SCL -> GPIO22 (I2C address 0x3C).
// Libraries (Library Manager): "Adafruit GFX Library", "Adafruit SSD1306". WiFi, WebServer and Wire ship with the ESP32 core.
// Configure: copy secrets.example.h to secrets.h and set WIFI_SSID and WIFI_PASSWORD.
// Run ngrok yourself on a computer, forwarding to this board's IP on port 80 (not part of the sketch).
// Limits:   no authentication and no rate limit: anyone who has the ngrok URL can use /calculate. Wi-Fi loss for 30 s restarts the board.

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

WebServer server(80);

// OLED settings
#define OLED_ADDR     0x3C
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool displayOk = false;   // false if the OLED did not answer; the server does not need it

// HTML page for the calculator app
String generateCalculatorHtml(String result = "") {
  String html = R"rawliteral(
    <!DOCTYPE HTML>
    <html>
      <head>
        <meta charset="utf-8">
        <title>ESP Calculator</title>
        <style>
          body { font-family: Arial, sans-serif; max-width: 600px; margin: auto; padding: 20px; }
          .calculator {
            background-color: #f0f0f0;
            padding: 20px;
            border-radius: 10px;
          }
          input[type="text"] { width: 200px; }
          button { margin: 5px; }
        </style>
      </head>
      <body>
        <div class="calculator">
          <h1>ESP Calculator</h1>
          <form action="/calculate" method="POST">
            <input type="text" name="num1" placeholder="Number 1"><br><br>
            <select name="op">
              <option value="+">+</option>
              <option value="-">-</option>
              <option value="*">×</option>
              <option value="/">÷</option>
            </select><br><br>
            <input type="text" name="num2" placeholder="Number 2"><br><br>
            <button type="submit">Calculate</button>
          </form>
          <p id="result">)rawliteral" + result + R"rawliteral(</p>
        </div>
      </body>
    </html>
  )rawliteral";
  return html;
}

// Parse a whole string as a finite number; false for empty, trailing junk, inf or nan.
static bool parseNumber(const String& str, double& out) {
  const char* p = str.c_str();
  char* end = nullptr;
  out = strtod(p, &end);
  if (end == p) return false;
  while (*end == ' ') end++;
  return *end == '\0' && isfinite(out);
}

// Format with up to 10 significant digits (String(double) would round to 2 decimals).
static String formatNumber(double v) {
  char buf[32];
  snprintf(buf, sizeof(buf), "%.10g", v);
  return String(buf);
}

String calculate(String num1Str, String op, String num2Str) {
  double num1, num2;
  if (!parseNumber(num1Str, num1) || !parseNumber(num2Str, num2)) return "Not a valid number!";

  double result;
  switch(op[0]) {   // op[0] on an empty String is '\0', which falls to default
    case '+': result = num1 + num2; break;
    case '-': result = num1 - num2; break;
    case '*': result = num1 * num2; break;
    case '/':
      if (num2 == 0) return "Division by zero!";
      result = num1 / num2;
      break;
    default: return "Invalid operator!";
  }
  if (!isfinite(result)) return "Result out of range!";
  return formatNumber(result);
}

void handleRoot() {
  String html = generateCalculatorHtml();
  server.send(200, "text/html", html);
}

void handleCalculate() {
  if (server.method() == HTTP_POST) {
    if (server.hasArg("num1") && server.hasArg("op") && server.hasArg("num2")) {
      String num1 = server.arg("num1");
      String op = server.arg("op");
      String num2 = server.arg("num2");
      String result = calculate(num1, op, num2);
      String html = generateCalculatorHtml(result);
      server.send(200, "text/html", html);
    } else {
      server.send(400, "text/plain", "Missing parameters");
    }
  } else {
    server.send(405, "text/plain", "Method not allowed");
  }
}

void setupDisplay() {
  // Initialize OLED display
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if(!displayOk) {
    Serial.println("SSD1306 init failed; continuing without display");
    return;
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.print("ESP Calculator");
  display.display();
}

void updateOled(String message) {
  if (!displayOk) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Device Status:");
  display.println(message);
  display.display();
}

void connectToWiFi() {
  Serial.println("Attempting to connect to Wi-Fi...");
  updateOled("Connecting WiFi...");
  
  WiFi.disconnect(true);  // clear old connections
  WiFi.begin(ssid, password);
  
  unsigned long startAttemptTime = millis();
  const unsigned long connectionTimeout = 30000; // 30 seconds timeout
  
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < connectionTimeout) {
    delay(500);
    Serial.print(".");
    // Update OLED with elapsed time for debugging
    updateOled("Connecting: " + String((millis() - startAttemptTime) / 1000) + " sec");
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWi-Fi connection failed with status: " + String(WiFi.status()));
    updateOled("WiFi failed (" + String(WiFi.status()) + ")");
    // Wait and then retry connecting
    delay(5000);
    ESP.restart();   // retry from a clean start instead of calling connectToWiFi() recursively
  } else {
    Serial.println("\nConnected to Wi-Fi!");
    String ipAddress = WiFi.localIP().toString();
    Serial.println("Local IP: " + ipAddress);
    updateOled("IP: " + ipAddress);
  }
}

void setup() {
  Serial.begin(115200);
  setupDisplay();
  connectToWiFi();

  // Set up web server endpoints
  server.on("/", handleRoot);
  server.on("/calculate", handleCalculate);
  server.begin();
  Serial.println("Web server started.");
}

void loop() {
  // Check if Wi-Fi connection is still active; if not, reconnect
  if(WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi lost. Reconnecting...");
    updateOled("WiFi lost! Reconnecting...");
    connectToWiFi();
  }
  server.handleClient();
}
