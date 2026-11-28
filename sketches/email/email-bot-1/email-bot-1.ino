/*
  email-bot-1: periodic Gmail test email.
  Connects to WiFi and sends a plain-text test email through Gmail SMTP (port 465)
  to RECIPIENT_EMAIL every emailInterval (5 minutes).
  Board: ESP32 or ESP8266. No other hardware, no pins used.
  Library (Library Manager): "ESP Mail Client" by Mobizt. WiFi comes with the core.
  Configure: copy secrets.example.h to secrets.h and set WIFI_SSID, WIFI_PASSWORD,
    AUTHOR_EMAIL, AUTHOR_PASSWORD (a Gmail App Password), RECIPIENT_EMAIL.
  Limits: at most MAX_EMAILS_PER_BOOT (20) send attempts per boot, then it stops
    until reset. After a failed send the wait doubles (up to 1 hour) and returns
    to the normal interval after a success. A send blocks the loop for a few
    seconds. WiFi reconnects are tried at most every 30 s (each blocks up to 15 s).
  Based on the ESP-Mail-Client example by mobizt.
*/

#include <Arduino.h>
#if defined(ESP32)
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif
#include <ESP_Mail_Client.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)

// Wi-Fi credentials
// SMTP server details
#define SMTP_HOST       "smtp.gmail.com"
#define SMTP_PORT       465

/* The sign in credentials */
/* Recipient's email */
SMTPSession smtp;  // Global SMTPSession object

unsigned long lastEmailTime = 0;
const unsigned long emailInterval = 300000; // 300,000 ms = 5 minutes (a faster rate gets mail accounts blocked)
const unsigned long wifiTimeout   = 15000; // 15,000 ms timeout

// Hard cap on send attempts (successful or not) per boot
#define MAX_EMAILS_PER_BOOT 20
// Exponential back-off after a failed send, doubling up to this ceiling
const unsigned long maxBackoff = 3600000UL;   // 1 hour
unsigned long currentInterval = emailInterval; // grows after failures
unsigned long emailAttempts = 0;
unsigned long lastWifiTry = 0;
bool capReported = false;

// Callback function for SMTP status updates
void smtpCallback(SMTP_Status status);

// Connect to Wi-Fi only if not already connected
bool connectToWiFi() {
  if (WiFi.status() == WL_CONNECTED)
    return true;

  Serial.println("Connecting to Wi-Fi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < wifiTimeout) {
    delay(300);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected with IP: ");
    Serial.println(WiFi.localIP());
    return true;
  } else {
    Serial.println("Wi-Fi connection timed out.");
    return false;
  }
}

bool sendEmail() {
  // Set up SMTP session configuration
  Session_Config config;
  config.server.host_name = SMTP_HOST;
  config.server.port = SMTP_PORT;
  config.login.email = AUTHOR_EMAIL;
  config.login.password = AUTHOR_PASSWORD;
  config.login.user_domain = "";

  // Set NTP configuration (adjust GMT offset if needed)
  config.time.ntp_server = F("pool.ntp.org,time.nist.gov");
  config.time.gmt_offset = 3;
  config.time.day_light_offset = 0;

  // Configure email message
  SMTP_Message message;
  message.sender.name = F("ESP");
  message.sender.email = AUTHOR_EMAIL;
  message.subject = F("ESP Test Email");
  message.addRecipient(F("Dummy"), RECIPIENT_EMAIL);

  // Prepare a simple text message
  String textMsg = "Periodic test email - sent from ESP board";
  message.text.content = textMsg.c_str();
  message.text.charSet = "us-ascii";
  message.text.transfer_encoding = Content_Transfer_Encoding::enc_7bit;
  
  message.priority = esp_mail_smtp_priority::esp_mail_smtp_priority_low;
  message.response.notify = esp_mail_smtp_notify_success | 
                              esp_mail_smtp_notify_failure | 
                              esp_mail_smtp_notify_delay;

  // Connect to SMTP server
  if (!smtp.connect(&config)) {
    Serial.printf("SMTP connection error, Status Code: %d, Error Code: %d, Reason: %s\n",
                  smtp.statusCode(), smtp.errorCode(), smtp.errorReason().c_str());
    return false;
  }

  if (smtp.isLoggedIn()) {
    Serial.println("SMTP logged in.");
  } else {
    Serial.println("SMTP connected (no auth).");
  }

  // Send the email
  if (!MailClient.sendMail(&smtp, &message)) {
    Serial.printf("Error sending email, Status Code: %d, Error Code: %d, Reason: %s\n",
                  smtp.statusCode(), smtp.errorCode(), smtp.errorReason().c_str());
    smtp.closeSession();   // do not leave a half-open session behind
    return false;
  }
  return true;
}

void setup(){
  Serial.begin(115200);
  Serial.println();

  // Initial Wi-Fi connection attempt
  if (!connectToWiFi()) {
    Serial.println("Wi-Fi not connected. Restart the board to retry.");
    delay(5000);
    ESP.restart();   // try again from a clean state
  }

  // Enable automatic network reconnection for SMTP
  MailClient.networkReconnect(true);

  // Enable SMTP debugging and set callback
  smtp.debug(1);
  smtp.callback(smtpCallback);

  lastEmailTime = millis();
}

void loop(){
  // If Wi-Fi is down, retry at most every 30 s (each try blocks up to wifiTimeout)
  if (WiFi.status() != WL_CONNECTED &&
      (lastWifiTry == 0 || millis() - lastWifiTry >= 30000UL)) {
    lastWifiTry = millis();
    Serial.println("Wi-Fi disconnected. Attempting to reconnect...");
    connectToWiFi();
  }

  // Hard cap: stop sending after MAX_EMAILS_PER_BOOT attempts until reset
  if (emailAttempts >= MAX_EMAILS_PER_BOOT) {
    if (!capReported) {
      capReported = true;
      Serial.println("MAX_EMAILS_PER_BOOT reached; no more email until reset.");
    }
    delay(1000);
    return;
  }

  // Send an email every currentInterval if connected
  if (WiFi.status() == WL_CONNECTED && millis() - lastEmailTime >= currentInterval) {
    emailAttempts++;
    if (sendEmail()) {
      currentInterval = emailInterval;
    } else {
      // Exponential back-off: double the wait, up to maxBackoff
      currentInterval = (currentInterval > maxBackoff / 2) ? maxBackoff : currentInterval * 2;
    }
    lastEmailTime = millis();
  }
}

// SMTP status callback function
void smtpCallback(SMTP_Status status){
  Serial.println(status.info());
  if (status.success()){
    Serial.println("----------------");
    Serial.printf("Message sent success: %d\n", status.completedCount());
    Serial.printf("Message sent failed: %d\n", status.failedCount());
    Serial.println("----------------\n");

    // Show details for each result
    for (size_t i = 0; i < smtp.sendingResult.size(); i++){
      SMTP_Result result = smtp.sendingResult.getItem(i);
      Serial.printf("Message %d - Status: %s\n", i + 1, result.completed ? "success" : "failed");
      Serial.printf("Date/Time: %s\n", MailClient.Time.getDateTimeString(result.timestamp, "%B %d, %Y %H:%M:%S").c_str());
      Serial.printf("Recipient: %s\n", result.recipients.c_str());
      Serial.printf("Subject: %s\n", result.subject.c_str());
    }
    Serial.println("----------------\n");
    smtp.sendingResult.clear();
  }
}
