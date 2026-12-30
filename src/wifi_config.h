#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <ArduinoJson.h>

struct WifiCreds {
  char ssid[64];
  char password[64];
  bool loadedFromFile;
};

inline bool loadWifiCredsFromLittleFS(WifiCreds& out, const char* path = "/wifi.json") {
  out.ssid[0] = '\0';
  out.password[0] = '\0';
  out.loadedFromFile = false;

  if (!LittleFS.begin()) {
    return false;
  }

  File f = LittleFS.open(path, "r");
  if (!f) {
    return false;
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    return false;
  }

  const char* ssid = doc["ssid"] | "";
  const char* pass = doc["password"] | "";
  if (ssid[0] == '\0') {
    return false;
  }

  strlcpy(out.ssid, ssid, sizeof(out.ssid));
  strlcpy(out.password, pass, sizeof(out.password));
  out.loadedFromFile = true;
  return true;
}