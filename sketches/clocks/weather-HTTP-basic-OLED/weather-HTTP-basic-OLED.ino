/*
  Basic HTTP weather OLED
  Board: ESP32. Display: SSD1306 128x32 OLED, I2C 0x3C, default pins (SDA GPIO21, SCL GPIO22).
  Fetches Taos weather from OpenWeatherMap (metric, HTTPS) every 10 minutes and shows
  temperature (C), humidity and a description. Shows "API Error Occurred" if a call fails
  (retry after 30 s). Restarts the board if Wi-Fi does not connect within 20 s.
  Libraries (Library Manager): ArduinoJson (v6 or v7), Adafruit SSD1306, Adafruit GFX Library.
  Configure: secrets.h with WIFI_SSID, WIFI_PASSWORD, OWM_API_KEY.
  Limits: HTTPS uses setInsecure() (encrypted, server certificate not verified).
*/
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>           // For JSON parsing
#include <Adafruit_SSD1306.h>      // For OLED display
#include <Adafruit_GFX.h>          // For graphics routines
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// WiFi & API Configuration
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;
String openWeatherMapApiKey = OWM_API_KEY;
String city = "Taos"; 
String countryCode = "US";

// OLED Display Configuration for a 128x32 display
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
// For I2C, address is often 0x3C; pass -1 if no hardware reset pin is used.
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Timing for weather updates (milliseconds)
unsigned long lastTime = 0;
unsigned long timerDelay = 10UL * 60UL * 1000UL; // Update every 10 minutes (weather changes slowly)

void setup() {
  Serial.begin(115200);
  
  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED allocation failed");
    while (1); // Loop forever if OLED init fails
  }
  display.clearDisplay();
  display.display();

  WiFiConnect();
  lastTime = millis() - timerDelay;   // first fetch right away
}

void loop() {
  // If WiFi drops, attempt reconnection.
  if (WiFi.status() != WL_CONNECTED) {
    WiFiConnect();
  }

  // Update weather every timerDelay milliseconds.
  if ((millis() - lastTime) > timerDelay) {
    bool ok = UpdateWeatherDisplay();
    lastTime = ok ? millis() : millis() - timerDelay + 30000UL;   // on failure retry in 30 s
  }
}

void WiFiConnect() {
  Serial.println("Connecting to WiFi...");

  // Clear display and show initial status.
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Connecting to WiFi...");
  display.display();

  WiFi.begin(ssid, password);
  unsigned long startAttemptTime = millis();
  unsigned long elapsed = 0;

  // Attempt connection for up to 20 seconds.
  while (WiFi.status() != WL_CONNECTED && (elapsed < 20000)) {
    delay(500);
    elapsed = millis() - startAttemptTime;
    
    // Print debugging info to Serial.
    Serial.print("Elapsed: ");
    Serial.print(elapsed);
    Serial.print(" ms, WiFi Status: ");
    Serial.println(WiFi.status());
    
    // Update the OLED display with elapsed time and status code.
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Connecting to WiFi...");
    display.setCursor(0, 10);
    display.print("Time: ");
    display.print(elapsed);
    display.println(" ms");
    display.setCursor(0, 20);
    display.print("Status: ");
    display.println(WiFi.status());
    display.display();
  }

  // If still not connected after the timeout, restart the board.
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWiFi Connection Failed. Restarting...");
    ESP.restart();
  } else {
    Serial.print("\nWiFi Connected in ");
    Serial.print(elapsed);
    Serial.print(" ms, Status: ");
    Serial.println(WiFi.status());

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi Connected!");
    display.setCursor(0, 10);
    display.print("Time: ");
    display.print(elapsed);
    display.println(" ms");
    display.display();
    delay(1000);
  }
}

String httpGETRequest(const char* /*unused*/) {
  WiFiClientSecure client;
  client.setInsecure();   // key is encrypted; server certificate not verified
  HTTPClient http;
  http.setTimeout(8000);

  // Build the full URL for the OpenWeatherMap API request.
  String URL = "https://api.openweathermap.org/data/2.5/weather";
  URL += "?q=" + city + "," + countryCode;
  URL += "&units=metric";
  URL += "&APPID=" + openWeatherMapApiKey;
  
  http.begin(client, URL);
  int httpResponseCode = http.GET();
  String payload = "";   // empty means failure
  
  if (httpResponseCode == HTTP_CODE_OK) {   // a 401, 404 or 429 body is not weather data
    Serial.print("HTTP Response code: ");
    Serial.println(httpResponseCode);
    payload = http.getString();
  } else {
    Serial.print("Error code: ");
    Serial.println(httpResponseCode);
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("API Error Occurred");
    display.display();
  }
  http.end();
  return payload;
}

bool UpdateWeatherDisplay() {
  // Retrieve weather data from the API.
  String response = httpGETRequest("");
  if (response.length() == 0) return false;   // keep the "API Error Occurred" screen

  // Allocate a JSON document; adjust capacity as needed.
  DynamicJsonDocument doc(2048);
  DeserializationError error = deserializeJson(doc, response);

  if (!error) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Line 0: Header with the city.
    display.setCursor(0, 0);
    display.print(city);
    display.println(" Weather");

    // Retrieve weather data from JSON.
    float temp = doc["main"]["temp"];
    int humidity = doc["main"]["humidity"];
    const char* weatherDesc = doc["weather"][0]["description"] | "";

    // Line 1: Temperature.
    display.setCursor(0, 8);
    display.print("T: ");
    display.print(temp);
    display.println(" C");

    // Line 2: Humidity.
    display.setCursor(0, 16);
    display.print("H: ");
    display.print(humidity);
    display.println("%");

    // Line 3: Conditions (may be truncated if too long).
    display.setCursor(0, 24);
    display.print("C: ");
    display.println(String(weatherDesc).substring(0, 18));   // 21 columns minus "C: "

    display.display();
    return true;
  }
  Serial.println("Error parsing JSON. Please check the response.");
  return false;
}
