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
