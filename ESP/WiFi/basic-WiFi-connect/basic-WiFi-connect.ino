#include <WiFi.h>  // Use <ESP8266WiFi.h> if using an ESP8266 board
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// Replace with your network credentials
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  unsigned long _wifiStart = millis();   // give up after 20 s instead of waiting forever
  while (WiFi.status() != WL_CONNECTED && millis() - _wifiStart < 20000) {
    Serial.print('.');
    delay(1000);
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWi-Fi did not connect; restarting to try again");
    delay(1000);
    ESP.restart();
  }
  Serial.println();
  Serial.print("Connected! IP Address: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  delay(100); // Small delay for serial monitor readiness
  initWiFi();
}

void loop() {
  // Get the current RSSI (signal strength)
  long rssi = WiFi.RSSI();
  
  // Print the RSSI value to the serial monitor
  Serial.print("RSSI: ");
  Serial.println(rssi);
  
  // Wait for 1 second
  delay(1000);
}
