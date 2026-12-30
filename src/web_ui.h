#pragma once

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include "config.h"
#include "net_client.h"
#include "fetchers.h"

extern ESP8266WebServer server;

inline String buildBriefingHtml() {
  String html;
  html.reserve(6800);
  html += "<!DOCTYPE html><html><head>";
  html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<meta http-equiv='refresh' content='" + String(cfg.refreshSec) + "'>";
  html += "<title>Morning Briefing</title>";
  html += "<style>";
  html += "body{font-family:sans-serif;max-width:540px;margin:1.5rem auto;padding:0 1rem;line-height:1.45;color:#222}";
  html += ".topbar{display:flex;align-items:center;justify-content:space-between;gap:.75rem;margin-bottom:.75rem}";
  html += ".topbar h1{margin:0}";
  html += ".menu-btn{font-size:1.25rem;padding:.35rem .65rem;line-height:1;border:1px solid #d0d7de;border-radius:6px;background:#fff;cursor:pointer}";
  html += ".drawer{display:none;margin-bottom:1rem}";
  html += ".drawer.open{display:block}";
  html += ".card{border:1px solid #d0d7de;border-radius:8px;padding:1rem;margin-bottom:1rem;background:#fff}";
  html += ".meta{color:#666;font-size:0.85em}";
  html += "ul{margin:.4rem 0;padding-left:1.2rem}li{margin:.35rem 0}";
  html += "a{color:#0969da;text-decoration:none}a:hover{text-decoration:underline}";
  html += "label{display:block;margin:.5rem 0}input[type=text],input[type=number]{width:100%;padding:.4rem;box-sizing:border-box}";
  html += "button{padding:.55rem 1rem;cursor:pointer;margin-right:.5rem}";
  html += "</style></head><body>";

  html += "<div class='topbar'>";
  html += "<h1>Morning Briefing</h1>";
  html += "<button type='button' class='menu-btn' aria-label='Toggle settings' onclick='toggleMenu()'>&#9776;</button>";
  html += "</div>";

  html += "<div id='settingsDrawer' class='drawer'>";
  html += "<form class='card' method='POST' action='/save'>";
  html += "<h2>Settings</h2>";
  html += "<label><input type='checkbox' name='weather'" + String(cfg.showWeather ? " checked" : "") + "> Weather</label>";
  html += "<label><input type='checkbox' name='stocks'" + String(cfg.showStocks ? " checked" : "") + "> Stocks</label>";
  html += "<label><input type='checkbox' name='news'" + String(cfg.showNews ? " checked" : "") + "> Tech News (HN)</label>";
  html += "<label>City <input type='text' name='city' value='" + escapeHtml(cfg.city) + "'></label>";
  html += "<label>Tickers (up to 10, comma-separated) <input type='text' name='tickers' value='" + escapeHtml(cfg.tickers) + "'></label>";
  html += "<label>Page reload interval (sec) <input type='number' min='10' max='3600' name='refresh_sec' value='" + String(cfg.refreshSec) + "'></label>";
  html += "<button type='submit'>Save Settings</button>";
  html += "</form>";
  html += "</div>";

  html += "<div class='card'>";
  html += "<p class='meta'><strong>Time:</strong> " + escapeHtml(formatLocalTime()) +
          " &nbsp;|&nbsp; <strong>Uptime:</strong> " + String(millis() / 1000) +
          " s &nbsp;|&nbsp; <strong>Auto-fetch:</strong> every 30m</p>";

  if (cfg.showWeather) {
    html += "<p><strong>Weather (" + escapeHtml(weather.valid ? weather.resolvedCity : cfg.city) + "):</strong> ";
    if (weather.valid && weather.lastCityQueried == cfg.city) {
      html += String(weather.tempC, 1) + " &deg;C, " + escapeHtml(wmoCodeToText(weather.code)) +
              ", Wind " + String(weather.windKmh, 1) + " km/h";
      html += " <span class='meta'>(" + formatAge(weather.lastUpdatedMs) + ")</span>";
    } else if (weather.lastError.length() > 0) {
      html += "Unavailable (" + escapeHtml(weather.lastError) + ")";
    } else {
      html += "Not fetched yet";
    }
    html += "</p>";
  }

  if (cfg.showStocks) {
    html += "<p><strong>Stocks:</strong>";
    unsigned long latest = 0;
    bool anyValid = false;

    if (activeStockCount <= 0) {
      html += " Not fetched yet</p>";
    } else if (activeStockCount <= 2) {
      html += " ";
      for (int i = 0; i < activeStockCount; i++) {
        if (i > 0) html += " &nbsp;|&nbsp; ";
        String sym = stockQuotes[i].symbol.length() > 0 ? stockQuotes[i].symbol : "N/A";
        html += escapeHtml(sym) + ": ";
        if (stockQuotes[i].valid) {
          anyValid = true;
          if (stockQuotes[i].lastUpdatedMs > latest) latest = stockQuotes[i].lastUpdatedMs;
          html += escapeHtml(stockQuotes[i].price) + " " + escapeHtml(stockQuotes[i].currency) +
                  " (" + escapeHtml(stockQuotes[i].changePct) + ")";
          if (stockQuotes[i].err.length() > 0) {
            html += " <span class='meta'>[" + escapeHtml(stockQuotes[i].err) + "]</span>";
          }
        } else if (stockQuotes[i].err.length() > 0) {
          html += escapeHtml(stockQuotes[i].err);
        } else {
          html += "N/A";
        }
      }
      if (anyValid) {
        html += " <span class='meta'>(" + formatAge(latest) + ")</span>";
      }
      html += "</p>";
    } else {
      html += "</p><ul>";
      for (int i = 0; i < activeStockCount; i++) {
        String sym = stockQuotes[i].symbol.length() > 0 ? stockQuotes[i].symbol : "N/A";
        html += "<li><strong>" + escapeHtml(sym) + "</strong>: ";
        if (stockQuotes[i].valid) {
          anyValid = true;
          if (stockQuotes[i].lastUpdatedMs > latest) latest = stockQuotes[i].lastUpdatedMs;
          html += escapeHtml(stockQuotes[i].price) + " " + escapeHtml(stockQuotes[i].currency) +
                  " (" + escapeHtml(stockQuotes[i].changePct) + ")";
          if (stockQuotes[i].err.length() > 0) {
            html += " <span class='meta'>[" + escapeHtml(stockQuotes[i].err) + "]</span>";
          }
        } else if (stockQuotes[i].err.length() > 0) {
          html += escapeHtml(stockQuotes[i].err);
        } else {
          html += "N/A";
        }
        html += "</li>";
      }
      html += "</ul>";
      if (anyValid) {
        html += "<p class='meta'>Updated " + formatAge(latest) + "</p>";
      }
    }
  }

  if (cfg.showNews) {
    html += "<p><strong>Tech News (HN):</strong>";
    if (news.valid) {
      html += " <span class='meta'>(" + formatAge(news.lastUpdatedMs) + ")</span></p><ul>";
      for (int i = 0; i < 3; i++) {
        if (!news.items[i].valid) continue;
        html += "<li><a href='" + escapeHtml(news.items[i].url) + "' target='_blank' rel='noopener'>" +
                escapeHtml(news.items[i].title) + "</a></li>";
      }
      html += "</ul>";
    } else if (news.lastError.length() > 0) {
      html += " Unavailable (" + escapeHtml(news.lastError) + ")</p>";
    } else {
      html += " Not fetched yet</p>";
    }
  }

  html += "<form method='GET' action='/refresh' style='display:inline;margin-top:.5rem'>";
  html += "<button type='submit'>Refresh Now</button>";
  html += "</form>";
  html += "</div>";

  html += "<script>function toggleMenu(){document.getElementById('settingsDrawer').classList.toggle('open');}</script>";
  html += "</body></html>";
  return html;
}

inline void handleRoot() {
  server.send(200, "text/html", buildBriefingHtml());
}

inline void handleRefresh() {
  refreshAll();
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "Refreshed");
}

inline void handleSave() {
  String prevCity = cfg.city;
  String prevTickers = cfg.tickers;
  bool prevNews = cfg.showNews;

  cfg.showWeather = server.hasArg("weather");
  cfg.showStocks  = server.hasArg("stocks");
  cfg.showNews    = server.hasArg("news");

  if (server.hasArg("city")) {
    cfg.city = server.arg("city");
    cfg.city.trim();
    if (cfg.city.length() == 0) cfg.city = "Bengaluru";
  }
  if (server.hasArg("tickers")) {
    cfg.tickers = server.arg("tickers");
    cfg.tickers.trim();
  }
  if (server.hasArg("refresh_sec")) {
    int v = server.arg("refresh_sec").toInt();
    if (v >= 10 && v <= 3600) cfg.refreshSec = v;
  }

  saveConfig();

  if (cfg.showNews && (!news.valid || !prevNews)) refreshNews();
  if (cfg.showWeather && (!weather.valid || cfg.city != prevCity)) refreshWeather(cfg.city);
  if (cfg.showStocks && cfg.tickers != prevTickers) refreshStocks();

  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "Saved");
}

inline void handleNotFound() {
  server.send(404, "text/plain", "404: Not found");
}

inline void registerWebRoutes() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/refresh", HTTP_GET, handleRefresh);
  server.on("/save", HTTP_POST, handleSave);
  server.onNotFound(handleNotFound);
  server.begin();
}