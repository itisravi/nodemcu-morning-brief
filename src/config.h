#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <time.h>

#include "wifi_config.h"

constexpr const char* CONFIG_PATH = "/config.json";
constexpr int MAX_STOCKS = 10;

struct BriefingConfig {
  bool showWeather = true;
  bool showStocks = true;
  bool showNews = true;
  String city = "Bengaluru";
  String tickers = "AAPL, GOOGL";
  int refreshSec = 60;
};

struct WeatherCache {
  bool valid = false;
  float lat = 0.0f;
  float lon = 0.0f;
  String resolvedCity;
  float tempC = 0.0f;
  float windKmh = 0.0f;
  int code = -1;
  String lastCityQueried;
  String lastError;
  unsigned long lastUpdatedMs = 0;
};

struct StockQuote {
  String symbol;
  String currency = "USD";
  String price = "--";
  String changePct = "--";
  String err;
  bool valid = false;
  unsigned long lastUpdatedMs = 0;
};

struct NewsItem {
  String title;
  String url;
  bool valid = false;
};

struct NewsCache {
  NewsItem items[3];
  String lastError;
  unsigned long lastUpdatedMs = 0;
  bool valid = false;
};

inline BriefingConfig cfg;
inline WeatherCache weather;
inline StockQuote stockQuotes[MAX_STOCKS];
inline int activeStockCount = 0;
inline NewsCache news;

inline void initNtpClock() {
  configTime("IST-5:30", "pool.ntp.org", "time.nist.gov");
}

inline String formatLocalTime() {
  time_t now = time(nullptr);
  if (now < 1700000000) return "syncing...";
  struct tm info;
  localtime_r(&now, &info);
  char buf[24];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &info);
  return String(buf);
}

inline void loadConfig() {
  if (!LittleFS.exists(CONFIG_PATH)) return;
  File f = LittleFS.open(CONFIG_PATH, "r");
  if (!f) return;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    Serial.printf("Config parse failed: %s\n", err.c_str());
    return;
  }

  cfg.showWeather = doc["weather"] | true;
  cfg.showStocks  = doc["stocks"] | true;
  cfg.showNews    = doc["news"] | true;
  cfg.city        = String(doc["city"] | "Bengaluru");
  cfg.tickers     = String(doc["tickers"] | "AAPL, GOOGL");
  int r           = doc["refresh_sec"] | 60;
  cfg.refreshSec  = (r >= 10 && r <= 3600) ? r : 60;
}

inline void saveConfig() {
  JsonDocument doc;
  doc["weather"]     = cfg.showWeather;
  doc["stocks"]      = cfg.showStocks;
  doc["news"]        = cfg.showNews;
  doc["city"]        = cfg.city;
  doc["tickers"]     = cfg.tickers;
  doc["refresh_sec"] = cfg.refreshSec;

  File f = LittleFS.open(CONFIG_PATH, "w");
  if (!f) {
    Serial.println("Failed to open /config.json for writing");
    return;
  }
  serializeJson(doc, f);
  f.close();
}