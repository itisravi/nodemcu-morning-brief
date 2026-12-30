#pragma once

#include <Arduino.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

constexpr uint32_t MIN_HEAP_BLOCK_FOR_TLS = 14000;

inline String escapeHtml(const String& in) {
  String out = in;
  out.replace("&", "&amp;");
  out.replace("<", "&lt;");
  out.replace(">", "&gt;");
  out.replace("\"", "&quot;");
  return out;
}

inline String urlEncode(const String& s) {
  String out;
  char buf[4];
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '~') {
      out += c;
    } else if (c == ' ') {
      out += "%20";
    } else {
      snprintf(buf, sizeof(buf), "%%%02X", (unsigned char)c);
      out += buf;
    }
  }
  return out;
}

inline String formatAge(unsigned long updatedMs) {
  if (updatedMs == 0) return "never";
  unsigned long secs = (millis() - updatedMs) / 1000UL;
  if (secs < 60) return String(secs) + "s ago";
  if (secs < 3600) return String(secs / 60) + "m ago";
  return String(secs / 3600) + "h ago";
}

inline void configureTlsClient(WiFiClientSecure& client) {
  client.setInsecure();
  client.setBufferSizes(2048, 512);
  client.setTimeout(15000);
}

inline bool httpsGetString(const String& url, String& payload, String* outErr = nullptr, int* outCode = nullptr) {
  uint32_t maxBlock = ESP.getMaxFreeBlockSize();
  if (maxBlock < MIN_HEAP_BLOCK_FOR_TLS) {
    Serial.printf("TLS skipped: fragmented heap (max block=%u)\n", maxBlock);
    if (outErr) *outErr = "Low heap block";
    return false;
  }

  WiFiClientSecure client;
  configureTlsClient(client);

  HTTPClient http;
  http.setReuse(false);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("Mozilla/5.0");
  http.setTimeout(15000);

  Serial.printf("Heap=%u (maxBlock=%u) GET %s\n", ESP.getFreeHeap(), maxBlock, url.c_str());
  if (!http.begin(client, url)) {
    if (outErr) *outErr = "HTTP begin failed";
    client.stop();
    return false;
  }

  int code = http.GET();
  if (outCode) *outCode = code;
  if (code > 0) {
    payload = http.getString();
  }
  http.end();
  client.stop();

  Serial.printf("  -> HTTP %d, bytes=%u, heap=%u\n", code, payload.length(), ESP.getFreeHeap());

  if (code == -5) {
    if (outErr) *outErr = "Read timeout (-5)";
    return false;
  }
  if (code == 429) {
    if (outErr) *outErr = "Rate limited (429)";
    return false;
  }
  if (code != HTTP_CODE_OK) {
    if (outErr) *outErr = "HTTP " + String(code);
    return false;
  }
  if (payload.length() == 0) {
    if (outErr) *outErr = "Empty body";
    return false;
  }
  return true;
}

inline bool httpsGetJson(const String& url, JsonDocument& doc, String* outErr = nullptr, int* outCode = nullptr) {
  String payload;
  if (!httpsGetString(url, payload, outErr, outCode)) return false;

  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    if (outErr) *outErr = String("JSON: ") + err.c_str();
    Serial.println(payload.substring(0, 140));
    return false;
  }
  return true;
}
