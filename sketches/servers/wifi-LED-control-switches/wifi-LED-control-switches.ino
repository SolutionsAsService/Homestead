// wifi-LED-control-switches: web page with three toggle switches (red, green, blue). Each switch POSTs to
// /<colour>/on or /<colour>/off; the page polls GET /state every 3 s and reverts a switch if the board did not confirm.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x).
// Hardware: red LED GPIO25, green LED GPIO26, "blue" = onboard LED GPIO2 (LEDs need series resistors);
//           SSD1306 128x32 OLED (optional) on SDA GPIO21, SCL GPIO22, shows the states and IP.
// Libraries (Library Manager): "Adafruit GFX Library", "Adafruit SSD1306". WiFi, WebServer and Wire ship with the ESP32 core.
// Configure: copy secrets.example.h to secrets.h and set WIFI_SSID and WIFI_PASSWORD.
// Limits:   no authentication: trusted network only. LED state is not saved; all LEDs start off. Wi-Fi retry every 10 s.

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <pgmspace.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// Wi-Fi credentials
const char* ssid     = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// OLED setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
#define OLED_ADDR     0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool displayOk = false;   // false if the OLED did not answer; the LED server does not need it

// LED pin assignments
const int redLedPin   = 25;
const int greenLedPin = 26;
const int blueLedPin  = 2;  // Onboard LED

// LED states
bool redState   = false;
bool greenState = false;
bool blueState  = false;

// Web server
WebServer server(80);

// HTML content
static const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 LED Control</title>
  <style>
    body { font-family: Arial; text-align: center; padding-top: 30px; }
    .switch { position: relative; display: inline-block; width: 60px; height: 34px; }
    .switch input { display: none; }
    .slider {
      position: absolute; cursor: pointer;
      top: 0; left: 0; right: 0; bottom: 0;
      background-color: #ccc;
      transition: .4s; border-radius: 34px;
    }
    .slider:before {
      position: absolute; content: "";
      height: 26px; width: 26px;
      left: 4px; bottom: 4px;
      background-color: white;
      transition: .4s; border-radius: 50%;
    }
    input:checked + .slider {
      background-color: #4CAF50;
    }
    input:checked + .slider:before {
      transform: translateX(26px);
    }
  </style>
</head><body>
  <h1>ESP32 LED Control</h1>
  <p>Red LED: <label class="switch">
    <input type="checkbox" id="redSwitch" %RED_CHECKED% onchange="toggleLED('red', this.checked)">
    <span class="slider"></span>
  </label></p>
  <p>Green LED: <label class="switch">
    <input type="checkbox" id="greenSwitch" %GREEN_CHECKED% onchange="toggleLED('green', this.checked)">
    <span class="slider"></span>
  </label></p>
  <p>Blue LED: <label class="switch">
    <input type="checkbox" id="blueSwitch" %BLUE_CHECKED% onchange="toggleLED('blue', this.checked)">
    <span class="slider"></span>
  </label></p>
  <script>
    // State changes are POST; if the board does not confirm, put the switch back.
    function toggleLED(color, state) {
      var box = document.getElementById(color + 'Switch');
      fetch('/' + color + '/' + (state ? 'on' : 'off'), {method: 'POST'})
        .then(function(r) { if (!r.ok) throw new Error('HTTP ' + r.status); })
        .catch(function() { box.checked = !state; });
    }
    // Pick up changes made by other clients.
    function syncState() {
      fetch('/state')
        .then(function(r) { return r.json(); })
        .then(function(j) {
          ['red', 'green', 'blue'].forEach(function(c) {
            document.getElementById(c + 'Switch').checked = !!j[c];
          });
        })
        .catch(function() {});
    }
    setInterval(syncState, 3000);
  </script>
</body></html>
)rawliteral";

// OLED IP + status display
void updateOLED() {
  if (!displayOk) return;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.printf("Red:   %s\n", redState   ? "ON" : "OFF");
  display.printf("Green: %s\n", greenState ? "ON" : "OFF");
  display.printf("Blue:  %s\n", blueState  ? "ON" : "OFF");
  display.printf("IP: %s\n", WiFi.localIP().toString().c_str());
  display.display();
}

// Serve main HTML
void handleRoot() {
  String page = FPSTR(htmlPage);
  page.replace("%RED_CHECKED%",   redState   ? "checked" : "");
  page.replace("%GREEN_CHECKED%", greenState ? "checked" : "");
  page.replace("%BLUE_CHECKED%",  blueState  ? "checked" : "");
  server.send(200, "text/html", page);
}

// Toggle any LED state
void setLEDState(int pin, bool& state, bool newState) {
  state = newState;
  digitalWrite(pin, newState ? HIGH : LOW);
  updateOLED();
  server.send(200, "text/plain", newState ? "ON" : "OFF");
}

// Current LED states as JSON, polled by the page
void handleState() {
  String json = String("{\"red\":") + (redState ? "true" : "false") +
                ",\"green\":" + (greenState ? "true" : "false") +
                ",\"blue\":" + (blueState ? "true" : "false") + "}";
  server.send(200, "application/json", json);
}

// Individual handlers
void handleRedOn()    { setLEDState(redLedPin,   redState,   true); }
void handleRedOff()   { setLEDState(redLedPin,   redState,   false); }
void handleGreenOn()  { setLEDState(greenLedPin, greenState, true); }
void handleGreenOff() { setLEDState(greenLedPin, greenState, false); }
void handleBlueOn()   { setLEDState(blueLedPin,  blueState,  true); }
void handleBlueOff()  { setLEDState(blueLedPin,  blueState,  false); }

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  displayOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (!displayOk) {
    Serial.println("OLED init failed; continuing without display");
  }

  if (displayOk) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("Connecting WiFi...");
    display.display();
  }

  pinMode(redLedPin,   OUTPUT);
  pinMode(greenLedPin, OUTPUT);
  pinMode(blueLedPin,  OUTPUT);
  digitalWrite(redLedPin,   LOW);
  digitalWrite(greenLedPin, LOW);
  digitalWrite(blueLedPin,  LOW);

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
    display.setCursor(0, 0);
    display.println("WiFi Connected");
    display.print("IP: ");
    display.println(WiFi.localIP());
    display.display();
  }

  // Route setup
  server.on("/",         HTTP_GET, handleRoot);
  server.on("/state",    HTTP_GET, handleState);
  server.on("/red/on",   HTTP_POST, handleRedOn);
  server.on("/red/off",  HTTP_POST, handleRedOff);
  server.on("/green/on", HTTP_POST, handleGreenOn);
  server.on("/green/off",HTTP_POST, handleGreenOff);
  server.on("/blue/on",  HTTP_POST, handleBlueOn);
  server.on("/blue/off", HTTP_POST, handleBlueOff);
  server.begin();

  Serial.println("Web server started");
  Serial.println(WiFi.localIP());

  updateOLED();
}

void loop() {
  // one reconnect try every 10 s, not one per loop pass
  static unsigned long lastReconnect = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - lastReconnect > 10000) {
    lastReconnect = millis();
    WiFi.reconnect();
  }
  server.handleClient();
}
