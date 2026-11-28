// Copy this file to secrets.h next to a sketch (scripts/setup_secrets.py does it for every sketch that needs it)
// and fill in your own values. secrets.h is listed in .gitignore and must never be committed.
#pragma once

#define WIFI_SSID            "your-network-name"
#define WIFI_PASSWORD        "your-network-password"

// OpenWeatherMap: https://openweathermap.org/api (free key)
#define OWM_API_KEY          "your-openweathermap-key"
// Alpha Vantage: https://www.alphavantage.co/support/#api-key
#define ALPHAVANTAGE_API_KEY "your-alpha-vantage-key"
// Finnhub: https://finnhub.io/
#define FINNHUB_API_KEY      "your-finnhub-key"

// Email sketches: use an app password (Gmail: Google Account > Security > App passwords), never your normal password.
#define AUTHOR_EMAIL         "you@example.com"
#define AUTHOR_PASSWORD      "your-app-password"
#define RECIPIENT_EMAIL      "someone@example.com"
