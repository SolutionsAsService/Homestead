// wifi-check-serial: Wi-Fi connection diagnostic. Tries for up to 15 s (30 x 500 ms), printing WiFi.status() each
// attempt, then prints the IP or "Failed to connect!".
// Board:    ESP32. Hardware: none. Serial monitor at 115200 baud.
// Libraries: none to install (WiFi ships with the core).
// Configure: copy secrets.example.h to secrets.h and set WIFI_SSID and WIFI_PASSWORD.
// Limits:   runs once from setup(); loop() is empty, so reset the board to try again.

#include <WiFi.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

void setup() {
    Serial.begin(115200);
    WiFi.disconnect(true);
    delay(1000);

    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, password);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        Serial.print("WiFi Status: ");
        Serial.println(WiFi.status());
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nConnected!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nFailed to connect!");
    }
}


void loop() {}
