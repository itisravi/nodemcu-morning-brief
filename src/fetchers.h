#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"
#include "net_client.h"

inline unsigned long lastBgRefreshMs = 0;

inline String wmoCodeToText(int code) {
  switch (code) {
    case 0:  return "Clear sky";
    case 1:  return "Mainly clear";
    case 2:  return "Partly cloudy";
    case 3:  return "Overcast";
    case 45:
    case 48: return "Fog";
    case 51:
    case 53:
    case 55: return "Drizzle";
    case 56:
    case 57: return "Freezing drizzle";
    case 61:
    case 63:
    case 65: return "Rain";
    case 66:
    case 67: return "Freezing rain";
    case 71:
    case 73:
    case 75: return "Snow";
    case 77: return "Snow grains";
    case 80:
    case 81:
    case 82: return "Rain showers";
    case 85:
    case 86: return "Snow showers";
    case 95: return "Thunderstorm";
    case 96:
    case 99: return "Thunderstorm w/ hail";
    default: return "Code " + String(code);
  }
}

inline bool refreshWeather(const String& city) {
  if (!weather.valid || weather.lastCityQueried != city) {
    String geoUrl = "https://geocoding-api.open-meteo.com/v1/search?name=" + urlEncode(city) + "&count=1";
    JsonDocument geoDoc;
    if (!httpsGetJson(geoUrl, geoDoc, &weather.lastError)) return false;

    JsonObject first = geoDoc["results"][0];
    if (first.isNull()) {
      weather.lastError = "City not found";
      return false;
    }

    weather.lat = first["latitude"] | 0.0f;
    weather.lon = first["longitude"] | 0.0f;
    weather.resolvedCity = String(first["name"] | city.c_str());
    weather.lastCityQueried = city;
  }

  String wxUrl = "https://api.open-meteo.com/v1/forecast?latitude=" + String(weather.lat, 4) +
                 "&longitude=" + String(weather.lon, 4) +
                 "&current=temperature_2m,weather_code,wind_speed_10m";
  JsonDocument wxDoc;
  if (!httpsGetJson(wxUrl, wxDoc, &weather.lastError)) return false;

  JsonObject cur = wxDoc["current"];
  if (cur.isNull()) {
    weather.lastError = "Missing current field";
    return false;
  }

  weather.tempC = cur["temperature_2m"] | 0.0f;
  weather.windKmh = cur["wind_speed_10m"] | 0.0f;
  weather.code = cur["weather_code"] | -1;
  weather.valid = true;
  weather.lastError = "";
  weather.lastUpdatedMs = millis();
  return true;
}

inline int parseTickers(const String& raw, String outSyms[MAX_STOCKS]) {
  int count = 0;
  int start = 0;

  while (start <= (int)raw.length() && count < MAX_STOCKS) {
    int comma = raw.indexOf(',', start);
    String token = (comma >= 0) ? raw.substring(start, comma) : raw.substring(start);
    token.trim();
    token.toUpperCase();

    if (token.length() > 0) {
      bool duplicate = false;
      for (int i = 0; i < count; i++) {
        if (outSyms[i] == token) {
          duplicate = true;
          break;
        }
      }
      if (!duplicate) {
        outSyms[count++] = token;
      }
    }

    if (comma < 0) break;
    start = comma + 1;
  }

  if (count == 0) {
    outSyms[0] = "AAPL";
    outSyms[1] = "GOOGL";
    return 2;
  }
  return count;
}

inline void fetchStockQuote(int idx, const String& symbol) {
  String sym = symbol;
  sym.trim();
  sym.toUpperCase();

  bool sameSymbol = (stockQuotes[idx].symbol == sym && stockQuotes[idx].valid);
  stockQuotes[idx].symbol = sym;
  stockQuotes[idx].err = "";

  String url = "https://query1.finance.yahoo.com/v8/finance/chart/" +
               urlEncode(sym) + "?interval=1d&range=1d";

  JsonDocument doc;
  String fetchErr;
  int httpCode = 0;
  if (!httpsGetJson(url, doc, &fetchErr, &httpCode)) {
    stockQuotes[idx].err = fetchErr;
    if (!sameSymbol) stockQuotes[idx].valid = false;
    return;
  }

  JsonObject meta = doc["chart"]["result"][0]["meta"];
  if (meta.isNull()) {
    stockQuotes[idx].err = "Missing meta";
    if (!sameSymbol) stockQuotes[idx].valid = false;
    return;
  }

  float price = meta["regularMarketPrice"] | 0.0f;
  float prev  = meta["chartPreviousClose"] | price;
  const char* curr = meta["currency"] | "USD";

  if (price <= 0.0f) {
    stockQuotes[idx].err = "No price";
    if (!sameSymbol) stockQuotes[idx].valid = false;
    return;
  }

  stockQuotes[idx].currency = String(curr);
  stockQuotes[idx].price = String(price, 2);
  stockQuotes[idx].changePct = (prev > 0.0f)
      ? ((price >= prev ? "+" : "") + String(((price - prev) / prev) * 100.0f, 2) + "%")
      : "N/A";
  stockQuotes[idx].valid = true;
  stockQuotes[idx].err = "";
  stockQuotes[idx].lastUpdatedMs = millis();
}

inline void refreshStocks() {
  String syms[MAX_STOCKS];
  int count = parseTickers(cfg.tickers, syms);

  for (int i = count; i < MAX_STOCKS; i++) {
    stockQuotes[i] = StockQuote{};
  }
  activeStockCount = count;

  for (int i = 0; i < activeStockCount; i++) {
    fetchStockQuote(i, syms[i]);
    if (i + 1 < activeStockCount) {
      yield();
      delay(300);
    }
  }
}

inline bool refreshNews() {
  String url = "https://hn.algolia.com/api/v1/search?tags=front_page&hitsPerPage=3";
  String payload;
  String err;
  if (!httpsGetString(url, payload, &err)) {
    news.lastError = err;
    return false;
  }

  JsonDocument filter;
  filter["hits"][0]["title"] = true;
  filter["hits"][0]["url"] = true;
  filter["hits"][0]["objectID"] = true;

  JsonDocument doc;
  DeserializationError jerr = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (jerr) {
    news.lastError = String("JSON: ") + jerr.c_str();
    return false;
  }

  JsonArray hits = doc["hits"].as<JsonArray>();
  if (hits.isNull() || hits.size() == 0) {
    news.lastError = "No hits";
    return false;
  }

  int loaded = 0;
  for (int i = 0; i < 3; i++) {
    news.items[i].valid = false;
    if (i >= (int)hits.size()) continue;

    JsonObject hit = hits[i];
    const char* title = hit["title"];
    const char* hitUrl = hit["url"];
    const char* oid = hit["objectID"];

    if (title && strlen(title) > 0) {
      news.items[i].title = String(title);
      news.items[i].url = (hitUrl && strlen(hitUrl) > 0)
          ? String(hitUrl)
          : ("https://news.ycombinator.com/item?id=" + String(oid ? oid : ""));
      news.items[i].valid = true;
      loaded++;
    }
  }

  if (loaded > 0) {
    news.valid = true;
    news.lastError = "";
    news.lastUpdatedMs = millis();
    return true;
  }

  news.lastError = "No valid stories";
  return false;
}

inline void refreshAll() {
  if (cfg.showNews) {
    refreshNews();
    delay(300);
    yield();
  }
  if (cfg.showWeather) {
    refreshWeather(cfg.city);
    delay(300);
    yield();
  }
  if (cfg.showStocks) {
    refreshStocks();
    yield();
  }
  lastBgRefreshMs = millis();
}