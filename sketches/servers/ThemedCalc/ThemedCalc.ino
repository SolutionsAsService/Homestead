// ThemedCalc: CalcServer plus a light/dark checkbox (class "dark" on body, saved in the browser's localStorage).
// GET / serves the page; GET /calculate?num1=&op=&num2= returns JSON ({"equation","result"} or {"error"} with HTTP 400).
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x).
// Hardware: SSD1306 128x32 OLED (optional: the calculator runs without it).
// Wiring:   OLED SDA -> GPIO21, SCL -> GPIO22 (I2C address 0x3C).
// Libraries (Library Manager): "Adafruit GFX Library", "Adafruit SSD1306". WiFi, WebServer and Wire ship with the ESP32 core.
// Configure: copy secrets.example.h to secrets.h and set WIFI_SSID and WIFI_PASSWORD.
// Limits:   numbers are parsed as doubles and printed with 10 significant digits. Wi-Fi wait is 20 s, then the board restarts.
//           No authentication: trusted network only.

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// WiFi credentials
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// OLED display settings (128x32)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
#define OLED_ADDRESS  0x3C
#define OLED_SDA      21
#define OLED_SCL      22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Create a web server on port 80
WebServer server(80);

bool displayOk = false;   // false if the OLED did not answer; the calculator does not need it

// Serve the calculator page
void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>ESP32 Calculator</title>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; background-color: #f2f2f2; margin: 0; padding: 20px; transition: background-color 0.3s ease; color: #333; }";
  html += "h1 { text-align: center; color: #333; }";
  html += "form { background-color: #fff; padding: 20px; margin: auto; width: 90%; max-width: 400px; border-radius: 8px; box-shadow: 0 0 10px rgba(0,0,0,0.1); transition: background-color 0.3s ease; }";
  html += "input[type='text'], select { padding: 10px; margin: 10px 0; width: 100%; border: 1px solid #ccc; border-radius: 4px; }";
  html += "input[type='submit'] { padding: 10px; width: 100%; background-color: #4CAF50; border: none; color: white; font-size: 16px; border-radius: 4px; cursor: pointer; }";
  html += "input[type='submit']:hover { background-color: #45a049; }";
  html += "#result { text-align: center; font-size: 18px; margin-top: 20px; color: #333; }";
  html += ".switch { position: fixed; bottom: 20px; left: 50%; transform: translateX(-50%); }";
  html += ".switch input { display: none; }";
  html += ".switch-label { font-size: 18px; color: #333; cursor: pointer; padding: 10px; border-radius: 50px; background-color: #ccc; }";
  html += ".switch input:checked + .switch-label { background-color: #4CAF50; color: white; }";
  // dark theme rules (the toggle adds class 'dark' to body)
  html += "body.dark { background-color: #121212; color: #eee; }";
  html += "body.dark h1, body.dark #result, body.dark .switch-label { color: #eee; }";
  html += "body.dark form { background-color: #1e1e1e; color: #eee; }";
  html += "body.dark input[type='text'], body.dark select { background-color: #2a2a2a; color: #eee; border-color: #555; }";
  html += "body.dark .switch-label { background-color: #444; }";
  html += "body.dark .switch input:checked + .switch-label { background-color: #4CAF50; color: white; }";
  html += "</style>";
  html += "</head><body>";
  html += "<h1>ESP32 Calculator</h1>";
  html += "<form id='calcForm'>";
  html += "Number 1:<br> <input type='text' name='num1' required><br>";
  html += "Operator:<br> <select name='op'>";
  html += "<option value='+'>+</option>";
  html += "<option value='-'>-</option>";
  html += "<option value='*'>*</option>";
  html += "<option value='/'>/</option>";
  html += "</select><br>";
  html += "Number 2:<br> <input type='text' name='num2' required><br>";
  html += "<input type='submit' value='Calculate'>";
  html += "</form>";
  html += "<div id='result'></div>";
  
  // Theme toggle switch
  html += "<div class='switch'>";
  html += "<input type='checkbox' id='themeToggle' onchange='toggleTheme()'>";
  html += "<label class='switch-label' for='themeToggle'>Light/Dark</label>";
  html += "</div>";
  
  html += "<script>";
  html += "let currentTheme = localStorage.getItem('theme') || 'light';";
  html += "if (currentTheme === 'dark') { document.body.classList.add('dark'); document.getElementById('themeToggle').checked = true; }";
  html += "function toggleTheme() {";
  html += "  if (document.getElementById('themeToggle').checked) {";
  html += "    document.body.classList.add('dark');";
  html += "    localStorage.setItem('theme', 'dark');";
  html += "  } else {";
  html += "    document.body.classList.remove('dark');";
  html += "    localStorage.setItem('theme', 'light');";
  html += "  }";
  html += "}";
  html += "document.getElementById('calcForm').addEventListener('submit', function(e){";
  html += "  e.preventDefault();";
  html += "  var formData = new FormData(this);";
  html += "  var num1 = formData.get('num1');";
  html += "  var op = formData.get('op');";
  html += "  var num2 = formData.get('num2');";
  html += "  fetch('/calculate?num1=' + encodeURIComponent(num1) + '&op=' + encodeURIComponent(op) + '&num2=' + encodeURIComponent(num2))";
  html += "    .then(response => response.json())";
  html += "    .then(data => {";
  html += "       if (data.error) { document.getElementById('result').textContent = 'Error: ' + data.error; return; }";
  html += "       document.getElementById('result').innerHTML = '<p>' + data.equation + ' = ' + data.result + '</p>';";
  html += "    })";
  html += "    .catch(err => {";
  html += "       document.getElementById('result').innerHTML = '<p>Error: ' + err + '</p>';";
  html += "    });";
  html += "});";
  html += "</script>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

// Parse a whole string as a finite number; false for empty, trailing junk, inf or nan.
static bool parseNumber(const String& s, double& out) {
  const char* p = s.c_str();
  char* end = nullptr;
  out = strtod(p, &end);
  if (end == p) return false;
  while (*end == ' ') end++;
  return *end == '\0' && isfinite(out);
}

// Handle calculation request and return JSON
void handleCalculate() {
  if (!server.hasArg("num1") || !server.hasArg("num2") || !server.hasArg("op")) {
    server.send(400, "application/json", "{\"error\":\"Missing parameter\"}");
    return;
  }

  double num1, num2;
  if (!parseNumber(server.arg("num1"), num1) || !parseNumber(server.arg("num2"), num2)) {
    server.send(400, "application/json", "{\"error\":\"Not a valid number\"}");
    return;
  }
  String op = server.arg("op");
  double result = 0;

  if(op == "+") {
    result = num1 + num2;
  } else if(op == "-") {
    result = num1 - num2;
  } else if(op == "*") {
    result = num1 * num2;
  } else if(op == "/") {
    if(num2 == 0) {
      server.send(400, "application/json", "{\"error\":\"Division by zero\"}");
      return;
    }
    result = num1 / num2;
  } else {
    server.send(400, "application/json", "{\"error\":\"Invalid operator\"}");
    return;
  }
  if (!isfinite(result)) {   // overflow would print inf/nan, which is not valid JSON
    server.send(400, "application/json", "{\"error\":\"Result out of range\"}");
    return;
  }

  // %.10g keeps small results (1/1000 -> 0.001) that String(float) rounded to 0.00
  char a[32], b[32], r[32];
  snprintf(a, sizeof(a), "%.10g", num1);
  snprintf(b, sizeof(b), "%.10g", num2);
  snprintf(r, sizeof(r), "%.10g", result);
  String json = String("{\"equation\":\"") + a + " " + op + " " + b + "\",\"result\":" + r + "}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  
  // Initialize OLED
  Wire.begin(OLED_SDA, OLED_SCL);
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!displayOk) {
    Serial.println("OLED init failed; continuing without display");
  }
  if (displayOk) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(2, 2);
    display.println("Connecting to WiFi...");
    display.display();
  }
  
  // Connect to WiFi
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
  Serial.println("\nConnected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  
  // Display project title and hosting IP on OLED
  if (displayOk) {
    display.clearDisplay();
    display.setCursor(2, 2);
    display.println("ESP32 Calculator");
    display.println(WiFi.localIP());
    display.display();
  }
  
  // Set up web server routes
  server.on("/", handleRoot);
  server.on("/calculate", handleCalculate);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}
