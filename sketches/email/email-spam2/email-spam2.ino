/*
  ESP32 OLED Email Test Bot (email-spam2)
  Sends a plain-text test email through Gmail SMTP (port 465) to RECIPIENT_EMAIL
  every EMAIL_INTERVAL_SECONDS (300 = 5 min) and shows status/countdown on an OLED.
  Board: ESP32. Hardware: SSD1306 128x64 OLED, I2C 0x3C, SDA GPIO21, SCL GPIO22.
  Libraries (Library Manager): Adafruit GFX Library, Adafruit SSD1306,
    "ESP Mail Client" by Mobizt. WiFi and Wire come with the core.
  Configure: copy secrets.example.h to secrets.h and set WIFI_SSID, WIFI_PASSWORD,
    AUTHOR_EMAIL, AUTHOR_PASSWORD (a Gmail App Password, not the account password),
    RECIPIENT_EMAIL.
  Limits: at most MAX_EMAILS_PER_BOOT (20) send attempts per boot, then it stops
    until reset. After a failed send the wait doubles (up to 1 hour) and returns
    to the normal interval after a success. Sending blocks the loop for a few
    seconds. Do not set the interval low: mail providers block fast senders.
*/

#include <Arduino.h>

#if defined(ESP32)
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP_Mail_Client.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in (not committed)


// ============================================================
// OLED CONFIGURATION
// ============================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_SDA 21
#define OLED_SCL 22

#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);


// ============================================================
// WIFI CONFIGURATION
// ============================================================

// ============================================================
// SMTP CONFIGURATION
// ============================================================

#define SMTP_HOST       "smtp.gmail.com"
#define SMTP_PORT       465

// ============================================================
// EASY RATE LIMIT
// ============================================================
//
// Change ONLY this number to change the interval.
//
// Examples:
//
//   10  = every 10 seconds
//   30  = every 30 seconds
//   60  = every minute
//   300 = every 5 minutes
//   600 = every 10 minutes
//
// ============================================================

#define EMAIL_INTERVAL_SECONDS 300   // 5 minutes; do not set this low, mail providers block fast senders


// Convert seconds to milliseconds
const unsigned long EMAIL_INTERVAL =
  (unsigned long)EMAIL_INTERVAL_SECONDS * 1000UL;

// Hard cap on send attempts (successful or not) per boot
#define MAX_EMAILS_PER_BOOT 20

// Exponential back-off after a failed send: the wait doubles, up to this ceiling
const unsigned long MAX_BACKOFF_MS = 3600000UL;   // 1 hour

// Do not retry the blocking WiFi connect more often than this while offline
const unsigned long WIFI_RETRY_INTERVAL = 30000UL;


// WiFi timeout
const unsigned long WIFI_TIMEOUT = 15000;


// OLED refresh interval
const unsigned long OLED_UPDATE_INTERVAL = 500;


// ============================================================
// SMTP OBJECT
// ============================================================

SMTPSession smtp;


// ============================================================
// GLOBAL STATE
// ============================================================

unsigned long lastEmailTime = 0;
unsigned long currentInterval = EMAIL_INTERVAL;   // grows after failures
unsigned long emailAttempts = 0;                  // counts toward MAX_EMAILS_PER_BOOT
unsigned long lastWifiTry = 0;
bool capReported = false;
unsigned long lastOLEDUpdate = 0;

bool smtpConnected = false;   // set when an SMTP session opens, cleared when it closes
unsigned long emailsSent = 0;
unsigned long emailsFailed = 0;

String currentStatus = "BOOTING";
String lastError = "";


// ============================================================
// FUNCTION DECLARATIONS
// ============================================================

void smtpCallback(SMTP_Status status);

bool connectToWiFi();

bool sendEmail();

void updateOLED();

void showBootScreen();


// ============================================================
// OLED BOOT SCREEN
// ============================================================

void showBootScreen()
{
  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);

  display.setCursor(10, 5);
  display.println("EMAIL");

  display.setCursor(10, 27);
  display.println("BOT");

  display.setTextSize(1);

  display.setCursor(10, 50);
  display.println("Starting...");

  display.display();
}


// ============================================================
// OLED STATUS SCREEN
// ============================================================

void updateOLED()
{
  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  // ----------------------------------------------------------
  // HEADER
  // ----------------------------------------------------------

  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("ESP EMAIL BOT");

  display.drawLine(
    0,
    9,
    127,
    9,
    SSD1306_WHITE
  );


  // ----------------------------------------------------------
  // WIFI STATUS
  // ----------------------------------------------------------

  display.setCursor(0, 13);
  display.print("WiFi: ");

  if (WiFi.status() == WL_CONNECTED)
  {
    display.println("OK");
  }
  else
  {
    display.println("OFF");
  }


  // ----------------------------------------------------------
  // IP ADDRESS
  // ----------------------------------------------------------

  if (WiFi.status() == WL_CONNECTED)
  {
    display.setCursor(0, 23);

    display.print(
      WiFi.localIP().toString()
    );
  }


  // ----------------------------------------------------------
  // STATUS
  // ----------------------------------------------------------

  display.setCursor(0, 34);

  display.print("STATUS: ");

  String status = currentStatus;

  if (status.length() > 13)
  {
    status = status.substring(0, 13);
  }

  display.println(status);


  // ----------------------------------------------------------
  // SEND COUNTER
  // ----------------------------------------------------------

  display.setCursor(0, 44);

  display.print("SENT: ");
  display.print(emailsSent);

  display.print("  ERR: ");
  display.print(emailsFailed);


  // ----------------------------------------------------------
  // COUNTDOWN
  // ----------------------------------------------------------

  unsigned long now = millis();

  unsigned long elapsed =
    now - lastEmailTime;

  unsigned long remaining = 0;

  if (elapsed < currentInterval)
  {
    remaining =
      (currentInterval - elapsed) / 1000;
  }

  display.setCursor(0, 55);

  display.print("NEXT: ");

  if (emailAttempts >= MAX_EMAILS_PER_BOOT)
  {
    display.print("CAP");   // send cap reached, reset to continue
  }
  else
  {
    display.print(remaining);

    display.print("s");
  }


  // ----------------------------------------------------------
  // DISPLAY
  // ----------------------------------------------------------

  display.display();
}


// ============================================================
// WIFI CONNECTION
// ============================================================

bool connectToWiFi()
{
  if (WiFi.status() == WL_CONNECTED)
  {
    return true;
  }

  currentStatus = "WIFI...";

  updateOLED();

  Serial.println();
  Serial.println("Connecting to WiFi...");

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  unsigned long startAttemptTime =
    millis();


  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - startAttemptTime < WIFI_TIMEOUT
  )
  {
    delay(300);

    Serial.print(".");
  }

  Serial.println();


  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println(
      "WiFi connected."
    );

    Serial.print(
      "IP address: "
    );

    Serial.println(
      WiFi.localIP()
    );

    currentStatus = "WIFI OK";

    updateOLED();

    return true;
  }


  Serial.println(
    "WiFi connection timed out."
  );

  currentStatus = "WIFI FAIL";

  updateOLED();

  return false;
}


// ============================================================
// SEND EMAIL
// ============================================================

bool sendEmail()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println(
      "Cannot send email: WiFi offline."
    );

    currentStatus = "NO WIFI";

    return false;
  }


  Serial.println();
  Serial.println(
    "Preparing email..."
  );


  currentStatus = "SMTP";

  updateOLED();


  // ----------------------------------------------------------
  // SMTP CONFIG
  // ----------------------------------------------------------

  Session_Config config;

  config.server.host_name =
    SMTP_HOST;

  config.server.port =
    SMTP_PORT;

  config.login.email =
    AUTHOR_EMAIL;

  config.login.password =
    AUTHOR_PASSWORD;

  config.login.user_domain = "";


  // ----------------------------------------------------------
  // TIME CONFIG
  // ----------------------------------------------------------

  config.time.ntp_server =
    F("pool.ntp.org,time.nist.gov");

  config.time.gmt_offset = -6;

  config.time.day_light_offset = 1;


  // ----------------------------------------------------------
  // MESSAGE
  // ----------------------------------------------------------

  SMTP_Message message;

  message.sender.name =
    F("ESP32 Email Bot");

  message.sender.email =
    AUTHOR_EMAIL;

  message.subject =
    F("ESP32 Test Email");

  message.addRecipient(
    F("Friend"),
    RECIPIENT_EMAIL
  );


  // ----------------------------------------------------------
  // EMAIL BODY
  // ----------------------------------------------------------

  String textMsg =
    "Hello from the ESP32!\n\n"
    "This message was generated by "
    "the ESP32 email test bot.\n\n"
    "Send interval: "
    + String(EMAIL_INTERVAL_SECONDS)
    + " seconds\n\n"
    "Send attempt this boot: "
    + String(emailAttempts + 1);


  message.text.content =
    textMsg.c_str();

  message.text.charSet =
    "us-ascii";

  message.text.transfer_encoding =
    Content_Transfer_Encoding::enc_7bit;


  // ----------------------------------------------------------
  // EMAIL PRIORITY
  // ----------------------------------------------------------

  message.priority =
    esp_mail_smtp_priority::
    esp_mail_smtp_priority_low;


  message.response.notify =
      esp_mail_smtp_notify_success
    | esp_mail_smtp_notify_failure
    | esp_mail_smtp_notify_delay;


  // ----------------------------------------------------------
  // CONNECT SMTP
  // ----------------------------------------------------------

  Serial.println(
    "Connecting to SMTP..."
  );

  if (!smtp.connect(&config))
  {
    Serial.printf(
      "SMTP connection error\n"
    );

    Serial.printf(
      "Status Code: %d\n",
      smtp.statusCode()
    );

    Serial.printf(
      "Error Code: %d\n",
      smtp.errorCode()
    );

    Serial.printf(
      "Reason: %s\n",
      smtp.errorReason().c_str()
    );


    lastError =
      smtp.errorReason();

    currentStatus =
      "SMTP ERROR";

    emailsFailed++;

    updateOLED();

    return false;
  }


  smtpConnected = true;


  if (smtp.isLoggedIn())
  {
    Serial.println(
      "SMTP logged in."
    );

    currentStatus =
      "SENDING";
  }
  else
  {
    Serial.println(
      "SMTP connected."
    );

    currentStatus =
      "SENDING";
  }


  updateOLED();


  // ----------------------------------------------------------
  // SEND
  // ----------------------------------------------------------

  Serial.println(
    "Sending email..."
  );


  if (
    !MailClient.sendMail(
      &smtp,
      &message
    )
  )
  {
    Serial.printf(
      "Error sending email\n"
    );

    Serial.printf(
      "Status Code: %d\n",
      smtp.statusCode()
    );

    Serial.printf(
      "Error Code: %d\n",
      smtp.errorCode()
    );

    Serial.printf(
      "Reason: %s\n",
      smtp.errorReason().c_str()
    );


    lastError =
      smtp.errorReason();

    currentStatus =
      "SEND ERROR";

    emailsFailed++;

    smtp.closeSession();   // do not leave a half-open session behind

    smtpConnected = false;

    updateOLED();

    return false;
  }


  // ----------------------------------------------------------
  // SUCCESS
  // ----------------------------------------------------------

  emailsSent++;

  currentStatus =
    "SENT!";

  Serial.println();
  Serial.println(
    "================================"
  );

  Serial.println(
    "EMAIL SENT SUCCESSFULLY"
  );

  Serial.print(
    "Total sent: "
  );

  Serial.println(
    emailsSent
  );

  Serial.println(
    "================================"
  );


  updateOLED();


  // ----------------------------------------------------------
  // CLOSE SMTP SESSION
  // ----------------------------------------------------------

  smtp.closeSession();

  smtpConnected = false;

  return true;
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
  Serial.begin(115200);

  delay(500);


  // ----------------------------------------------------------
  // OLED
  // ----------------------------------------------------------

  Wire.begin(
    OLED_SDA,
    OLED_SCL
  );


  if (
    !display.begin(
      SSD1306_SWITCHCAPVCC,
      OLED_ADDRESS
    )
  )
  {
    Serial.println(
      "SSD1306 OLED not found!"
    );

    while (true)
    {
      delay(1000);
    }
  }


  showBootScreen();

  delay(1000);


  // ----------------------------------------------------------
  // WIFI
  // ----------------------------------------------------------

  WiFi.mode(WIFI_STA);

  WiFi.setAutoReconnect(true);

  WiFi.persistent(false);


  if (!connectToWiFi())
  {
    Serial.println(
      "WiFi not connected."
    );

    currentStatus =
      "WIFI FAIL";

    updateOLED();
  }


  // ----------------------------------------------------------
  // SMTP NETWORK RECONNECT
  // ----------------------------------------------------------

  MailClient.networkReconnect(true);


  // ----------------------------------------------------------
  // SMTP DEBUG
  // ----------------------------------------------------------

  smtp.debug(1);

  smtp.callback(
    smtpCallback
  );


  // ----------------------------------------------------------
  // START TIMER
  // ----------------------------------------------------------

  lastEmailTime =
    millis();


  currentStatus =
    "READY";


  updateOLED();


  Serial.println();
  Serial.println(
    "================================"
  );

  Serial.println(
    "ESP32 EMAIL BOT READY"
  );

  Serial.print(
    "Email interval: "
  );

  Serial.print(
    EMAIL_INTERVAL_SECONDS
  );

  Serial.println(
    " seconds"
  );

  Serial.println(
    "================================"
  );
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
  // ----------------------------------------------------------
  // WIFI RECONNECT
  // ----------------------------------------------------------

  if (WiFi.status() != WL_CONNECTED &&
      (lastWifiTry == 0 ||
       millis() - lastWifiTry >= WIFI_RETRY_INTERVAL))
  {
    lastWifiTry = millis();

    smtpConnected = false;

    currentStatus =
      "RECONNECT";

    Serial.println(
      "WiFi disconnected."
    );

    connectToWiFi();
  }


  // ----------------------------------------------------------
  // EMAIL TIMER
  // ----------------------------------------------------------

  unsigned long currentMillis =
    millis();


  if (emailAttempts >= MAX_EMAILS_PER_BOOT)
  {
    // Hard cap reached: no more mail until the board is reset
    if (!capReported)
    {
      capReported = true;

      currentStatus = "CAP REACHED";

      Serial.println(
        "MAX_EMAILS_PER_BOOT reached; no more email until reset."
      );
    }
  }
  else if (
    currentMillis - lastEmailTime
    >= currentInterval
  )
  {
    if (WiFi.status() == WL_CONNECTED)
    {
      emailAttempts++;

      if (sendEmail())
      {
        currentInterval = EMAIL_INTERVAL;
      }
      else
      {
        // Exponential back-off: double the wait, up to MAX_BACKOFF_MS
        currentInterval =
          (currentInterval > MAX_BACKOFF_MS / 2)
            ? MAX_BACKOFF_MS
            : currentInterval * 2;
      }
    }

    lastEmailTime =
      millis();
  }


  // ----------------------------------------------------------
  // OLED UPDATE
  // ----------------------------------------------------------

  if (
    currentMillis - lastOLEDUpdate
    >= OLED_UPDATE_INTERVAL
  )
  {
    updateOLED();

    lastOLEDUpdate =
      currentMillis;
  }


  delay(10);
}


// ============================================================
// SMTP CALLBACK
// ============================================================

void smtpCallback(
  SMTP_Status status
)
{
  Serial.println();

  Serial.println(
    status.info()
  );


  if (status.success())
  {
    Serial.println(
      "----------------"
    );

    Serial.printf(
      "Messages sent: %d\n",
      status.completedCount()
    );

    Serial.printf(
      "Messages failed: %d\n",
      status.failedCount()
    );

    Serial.println(
      "----------------"
    );


    // --------------------------------------------------------
    // PRINT INDIVIDUAL RESULTS
    // --------------------------------------------------------

    for (
      size_t i = 0;
      i < smtp.sendingResult.size();
      i++
    )
    {
      SMTP_Result result =
        smtp.sendingResult.getItem(i);


      Serial.printf(
        "Message %d - Status: %s\n",
        i + 1,
        result.completed
          ? "SUCCESS"
          : "FAILED"
      );


      Serial.printf(
        "Date/Time: %s\n",
        MailClient.Time.getDateTimeString(
          result.timestamp,
          "%B %d, %Y %H:%M:%S"
        ).c_str()
      );


      Serial.printf(
        "Recipient: %s\n",
        result.recipients.c_str()
      );


      Serial.printf(
        "Subject: %s\n",
        result.subject.c_str()
      );
    }


    Serial.println(
      "----------------"
    );


    smtp.sendingResult.clear();
  }
}
