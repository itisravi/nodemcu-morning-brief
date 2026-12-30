#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <LittleFS.h>
#include "config.h"
#include "net_client.h"
#include "fetchers.h"

constexpr unsigned long BG_REFRESH_INTERVAL_MS = 30UL * 60UL * 1000UL;

ESP8266WebServer server(80);

#include "web_ui.h"

void setup() {
  Serial.begin(115200);
  delay(200);

  if (!LittleFS.begin()) {
    Serial.println("LittleFS mount failed; formatting...");
    LittleFS.format();
    LittleFS.begin();
  }
  loadConfig();

  WiFi.mode(WIFI_STA);
  WifiCreds wifiCreds;
  loadWifiCredsFromLittleFS(wifiCreds);
  WiFi.begin(wifiCreds.ssid, wifiCreds.password);

  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());
  initNtpClock();
  if (MDNS.begin("briefing")) {
    Serial.println("mDNS started: http://briefing.local");
  }

  refreshAll();
  registerWebRoutes();
  Serial.println("HTTP server started.");
}

void loop() {
  server.handleClient();
  MDNS.update();

  if (millis() - lastBgRefreshMs >= BG_REFRESH_INTERVAL_MS) {
    Serial.println("\n[BG] 30-min auto-refresh triggered");
    refreshAll();
  }
}
