// basic-slave: joins Wi-Fi with static IP 192.168.1.101 and answers every TCP connection on port 5000 with
// "OK", then closes it. Pair with basic-master.
// Board:    ESP32 (arduino-esp32 core 2.x or 3.x). Hardware: none. Serial monitor at 115200 baud.
// Libraries: none to install (WiFi ships with the core).
// Configure: copy secrets.example.h to secrets.h (WIFI_SSID, WIFI_PASSWORD); set a different local_IP for each peer
//           and edit gateway/subnet if your network is not 192.168.1.x.
// Limits:   wait for Wi-Fi is 20 s, then the board restarts. No authentication on the TCP port.

/******************************
 * Peer Node – Mesh Connection
 *
 * This sketch connects to WiFi with a static IP,
 * starts a TCP server on port 5000, and waits for 
 * connection requests from the master node.
 *
 * When the master connects, it responds with "OK"
 * and logs the connection in the serial monitor.
 ******************************/

#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiServer.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

//-------------------------
// WiFi & Network Settings
//-------------------------
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// Assign a unique static IP for this peer (assumes a 192.168.1.x network: edit to match your router)
IPAddress local_IP(192,168,1,101);  // Change this for each peer
IPAddress gateway(192,168,1,1);
IPAddress subnet(255,255,255,0);

WiFiServer server(5000);

//-------------------------
// Setup
//-------------------------
void setup() {
  Serial.begin(115200);
  delay(100);
  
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
}

//-------------------------
// Main Loop
//-------------------------
void loop() {
  // If Wi-Fi drops, retry every 10 s without blocking
  static unsigned long lastReconnect = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - lastReconnect > 10000) {
    lastReconnect = millis();
    WiFi.reconnect();
  }

  WiFiClient client = server.available();
  
  if (client) {
    Serial.println("Master connected.");
    
    // Send response to master
    client.println("OK");
    
    // Wait briefly before closing connection
    delay(50);
    client.stop();
    Serial.println("Connection closed.");
  }
  
  delay(10);
}
