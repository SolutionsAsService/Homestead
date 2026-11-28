/*
  NTP daily task scheduler (serial only, no display)
  Board: ESP32 (the include guard also allows ESP8266). No extra hardware or pins.
  Connects to Wi-Fi, syncs NTP (pool.ntp.org, time.nist.gov), prints the local time every
  second and calls dailyTask() once a day at 16:05 local time. dailyTask() is an empty
  placeholder: put your own code there. Re-syncs NTP every 30 minutes.
  Libraries: none beyond the board core (WiFi, time.h).
  Configure: secrets.h with WIFI_SSID, WIFI_PASSWORD; set `timezone` (POSIX TZ) for your
  location. It is Europe/Lisbon here; the other sketches use Mountain time
  ("MST7MDT,M3.2.0,M11.1.0").
  Limits: restarts if Wi-Fi does not connect in 20 s; NTP wait is bounded to 10 s.
*/
/*  
  Rui Santos & Sara Santos - Random Nerd Tutorials
  https://RandomNerdTutorials.com/esp32-esp8266-run-daily-task/
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files.
  The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
*/
#include <Arduino.h>
#if defined(ESP32)
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif
#include <time.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// Replace with your network credentials
const char* ssid     = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// Timezone string for your region, example: https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
const char* timezone = "WET0WEST,M3.5.0/1,M10.5.0"; // WET0WEST,M3.5.0/1,M10.5.0 = Europe/Lisbon

// Time that the daily task runs in 24 hour format
const int taskHour = 16;   // Hour example in 24 hour format: 16 = 4 PM
const int taskMinute = 5;  // 5 minutes

// Store the day when the task last ran to ensure it only runs once per day
int lastRunDay = -1;

unsigned long lastNTPUpdate = 0; // Timestamp for the last NTP sync
const unsigned long ntpSyncInterval = 30UL * 60UL * 1000UL; // Sync every 30 minutes (in ms)

void dailyTask();   // defined below

void syncTime() {
  Serial.print("Synchronizing time with NTP server...");
  configTime(0, 0, "pool.ntp.org", "time.nist.gov"); // UTC offset set to 0
  time_t now = time(nullptr);
  unsigned long start = millis();
  while (now < 24 * 3600 && millis() - start < 10000) { // Wait until time is valid, at most 10 s
    delay(100);
    now = time(nullptr);
  }
  if (now < 24 * 3600) {
    Serial.println(" no NTP reply, will retry in 1 minute");
    lastNTPUpdate = millis() - ntpSyncInterval + 60000UL;   // make the next re-sync due in 60 s
  } else {
    Serial.println(" Time synchronized!");
    lastNTPUpdate = millis();
  }
  
  // Set timezone
  setenv("TZ", timezone, 1);
  tzset();
}

void setup() {
  Serial.begin(115200);
  
  // Connect to Wi-Fi
  Serial.print("Connecting to ");
  Serial.println(ssid);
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
  Serial.println("");
  Serial.println("WiFi connected.");

  syncTime();
}

void loop() {
  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);

  if (now < 24 * 3600) {   // time not set yet: do not run the task on 1970 dates
    if (millis() - lastNTPUpdate > ntpSyncInterval) syncTime();
    delay(1000);
    return;
  }

  // Current time and date
  Serial.printf("Current time: %02d:%02d:%02d, Date: %04d-%02d-%02d\n",
              timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec,
              timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday);

  // Check if it's time to run the daily task
  if (timeinfo.tm_hour == taskHour && timeinfo.tm_min == taskMinute && lastRunDay != timeinfo.tm_mday) {
    dailyTask();
    // Set the day to ensure it only runs once per day
    lastRunDay = timeinfo.tm_mday;
  }

  // Resynchronize with NTP every 30 minutes
  if (millis() - lastNTPUpdate > ntpSyncInterval) {
    syncTime();
  }

  delay(1000); // Run loop every second
}

void dailyTask() {
  Serial.println("#########\nDoing daily task...\n#########");
  // ENTER YOUR TASK HERE
}
