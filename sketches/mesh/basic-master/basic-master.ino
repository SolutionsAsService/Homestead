// basic-master: joins Wi-Fi with static IP 192.168.1.100, runs a TCP server on port 5000 that closes every
// connection, and every 5 s tries to connect to the peers 192.168.1.101 and .102 (300 ms timeout each).
// Shows "Nodes: N" (itself plus responding peers) on the OLED. Pair with basic-slave on the peers.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x).
// Hardware: SSD1306 128x32 OLED (optional) on SDA GPIO21, SCL GPIO22.
// Libraries (Library Manager): "Adafruit GFX Library", "Adafruit SSD1306". WiFi and Wire ship with the core.
// Configure: copy secrets.example.h to secrets.h (WIFI_SSID, WIFI_PASSWORD); edit local_IP, gateway, subnet and peers[]
//           in this file if your network is not 192.168.1.x.
// Limits:   wait for Wi-Fi is 20 s, then the board restarts. No authentication on the TCP port.

/******************************
 * Master Node – Mesh Connection Display
 *
 * This sketch connects to WiFi with a static IP,
 * starts a TCP server on port 5000, and then every 5 seconds 
 * attempts to connect to peer nodes. It displays the total number 
 * of nodes (master + peers that respond) on an OLED.
 *
 * OLED Wiring (I²C 4-pin):
 *   VCC -> 3.3V (or 5V if supported)
 *   GND -> GND
 *   SDA -> GPIO21
 *   SCL -> GPIO22
 ******************************/

#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

//-------------------------
// OLED Setup (I²C on GPIO21/22)
//-------------------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//-------------------------
// WiFi & Network Settings
//-------------------------
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// Master static IP. These addresses assume a 192.168.1.x network: edit them to match your router.
IPAddress local_IP(192,168,1,100);
IPAddress gateway(192,168,1,1);
IPAddress subnet(255,255,255,0);

//-------------------------
// Peer Node Settings
//-------------------------
// Define an array of peer node IP addresses
IPAddress peers[] = {
  IPAddress(192,168,1,101),
  IPAddress(192,168,1,102)
};
const int numPeers = sizeof(peers) / sizeof(peers[0]);

WiFiServer server(5000);

bool displayOk = false;   // false if the OLED did not answer; the node keeps working without it

//-------------------------
// Timing Variables
//-------------------------
unsigned long lastDisplayUpdate = 0;
const unsigned long updateInterval = 5000;  // update every 5 seconds

//-------------------------
// Check connectivity to peer nodes
//-------------------------
int checkConnectedPeers() {
  int count = 0;
  WiFiClient client;
  for (int i = 0; i < numPeers; i++) {
    if (client.connect(peers[i], 5000, 300)) {  // port 5000, 300 ms timeout so an absent peer cannot stall the loop
      count++;
      client.stop();
      delay(20);  // brief pause between connections
    }
  }
  return count;
}

//-------------------------
// Update the OLED display
//-------------------------
void updateDisplay() {
  int peerCount = checkConnectedPeers();
  int totalNodes = 1 + peerCount;  // count self as 1
  Serial.printf("Nodes: %d\n", totalNodes);
  if (!displayOk) return;
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2);
  display.print("Nodes: ");
  display.println(totalNodes);
  display.setTextSize(1);
  display.print("Peers: ");
  display.print(peerCount);
  display.print("/");
  display.println(numPeers);
  display.display();
}

//-------------------------
// Setup
//-------------------------
void setup() {
  Serial.begin(115200);
  delay(100);
  
  // Initialize I²C for OLED on GPIO21 (SDA) and GPIO22 (SCL)
  Wire.begin(21, 22);
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!displayOk) {
    Serial.println("OLED initialization failed; continuing without display");
  } else {
    display.clearDisplay();
    display.display();
  }
  
  // Configure WiFi with static IP and connect
  WiFi.mode(WIFI_STA);
  if (!WiFi.config(local_IP, gateway, subnet)) {
    Serial.println("WiFi.config failed: static IP not applied");
  }
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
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
  Serial.println();
  Serial.print("Connected. IP: ");
  Serial.println(WiFi.localIP().toString());
  
  // Start TCP server
  server.begin();
  Serial.println("TCP server started on port 5000");
  
  // Initial display update
  updateDisplay();
  lastDisplayUpdate = millis();
}

//-------------------------
// Main Loop
//-------------------------
void loop() {
  unsigned long now = millis();
  
  // Update OLED display every updateInterval milliseconds
  if (now - lastDisplayUpdate >= updateInterval) {
    updateDisplay();
    lastDisplayUpdate = now;
  }
  
  // Accept incoming TCP connections and close them at once (peers only test that connect works);
  // nothing is read, so a silent client cannot block the loop.
  WiFiClient client = server.available();
  if (client) {
    client.stop();
  }

  // If Wi-Fi drops, retry every 10 s without blocking
  static unsigned long lastReconnect = 0;
  if (WiFi.status() != WL_CONNECTED && now - lastReconnect > 10000) {
    lastReconnect = now;
    WiFi.reconnect();
  }
  
  delay(10);
}
