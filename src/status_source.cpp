#include "status_source.h"

#if __has_include("config.local.h")
#include "config.local.h"
#else
#include "config.example.h"
#endif

#ifndef DESK_REMOTE_STATUS_ENABLED
#define DESK_REMOTE_STATUS_ENABLED 0
#endif

#ifndef DESK_ID
#define DESK_ID "desk-1"
#endif

#ifndef DESK_WIFI_SSID
#define DESK_WIFI_SSID ""
#endif

#ifndef DESK_WIFI_PASSWORD
#define DESK_WIFI_PASSWORD ""
#endif

#ifndef DESK_STATUS_URL
#define DESK_STATUS_URL ""
#endif

#ifndef DESK_STATUS_TOKEN
#define DESK_STATUS_TOKEN ""
#endif

#ifndef DESK_WIFI_CONNECT_TIMEOUT_MS
#define DESK_WIFI_CONNECT_TIMEOUT_MS 15000UL
#endif

#ifndef DESK_HTTP_TIMEOUT_MS
#define DESK_HTTP_TIMEOUT_MS 10000
#endif

#if DESK_REMOTE_STATUS_ENABLED
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#endif

namespace {

const DeskStatus kFallbackStatus{Availability::Taken, "Sofia"};

#if DESK_REMOTE_STATUS_ENABLED

// Google Apps Script currently serves HTTPS certificates chained to Google
// Trust Services roots. Keep this root in firmware so TLS is verified instead
// of accepting any certificate.
const char kGoogleTrustServicesRootR1[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
MIIFVzCCAz+gAwIBAgINAgPlk28xsBNJiGuiFzANBgkqhkiG9w0BAQwFADBHMQsw
CQYDVQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZpY2VzIExMQzEU
MBIGA1UEAxMLR1RTIFJvb3QgUjEwHhcNMTYwNjIyMDAwMDAwWhcNMzYwNjIyMDAw
MDAwWjBHMQswCQYDVQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZp
Y2VzIExMQzEUMBIGA1UEAxMLR1RTIFJvb3QgUjEwggIiMA0GCSqGSIb3DQEBAQUA
A4ICDwAwggIKAoICAQC2EQKLHuOhd5s73L+UPreVp0A8of2C+X0yBoJx9vaMf/vo
27xqLpeXo4xL+Sv2sfnOhB2x+cWX3u+58qPpvBKJXqeqUqv4IyfLpLGcY9vXmX7w
Cl7raKb0xlpHDU0QM+NOsROjyBhsS+z8CZDfnWQpJSMHobTSPS5g4M/SCYe7zUjw
TcLCeoiKu7rPWRnWr4+wB7CeMfGCwcDfLqZtbBkOtdh+JhpFAz2weaSUKK0Pfybl
qAj+lug8aJRT7oM6iCsVlgmy4HqMLnXWnOunVmSPlk9orj2XwoSPwLxAwAtcvfaH
szVsrBhQf4TgTM2S0yDpM7xSma8ytSmzJSq0SPly4cpk9+aCEI3oncKKiPo4Zor8
Y/kB+Xj9e1x3+naH+uzfsQ55lVe0vSbv1gHR6xYKu44LtcXFilWr06zqkUspzBmk
MiVOKvFlRNACzqrOSbTqn3yDsEB750Orp2yjj32JgfpMpf/VjsPOS+C12LOORc92
wO1AK/1TD7Cn1TsNsYqiA94xrcx36m97PtbfkSIS5r762DL8EGMUUXLeXdYWk70p
aDPvOmbsB4om3xPXV2V4J95eSRQAogB/mqghtqmxlbCluQ0WEdrHbEg8QOB+DVrN
VjzRlwW5y0vtOUucxD/SVRNuJLDWcfr0wbrM7Rv1/oFB2ACYPTrIrnqYNxgFlQID
AQABo0IwQDAOBgNVHQ8BAf8EBAMCAYYwDwYDVR0TAQH/BAUwAwEB/zAdBgNVHQ4E
FgQU5K8rJnEaK0gnhS9SZizv8IkTcT4wDQYJKoZIhvcNAQEMBQADggIBAJ+qQibb
C5u+/x6Wki4+omVKapi6Ist9wTrYggoGxval3sBOh2Z5ofmmWJyq+bXmYOfg6LEe
QkEzCzc9zolwFcq1JKjPa7XSQCGYzyI0zzvFIoTgxQ6KfF2I5DUkzps+GlQebtuy
h6f88/qBVRRiClmpIgUxPoLW7ttXNLwzldMXG+gnoot7TiYaelpkttGsN/H9oPM4
7HLwEXWdyzRSjeZ2axfG34arJ45JK3VmgRAhpuo+9K4l/3wV3s6MJT/KYnAK9y8J
ZgfIPxz88NtFMN9iiMG1D53Dn0reWVlHxYciNuaCp+0KueIHoI17eko8cdLiA6Ef
MgfdG+RCzgwARWGAtQsgWSl4vflVy2PFPEz0tv/bal8xa5meLMFrUKTX5hgUvYU/
Z6tGn6D/Qqc6f1zLXbBwHSs09dR2CQzreExZBfMzQsNhFRAbd03OIozUhfJFfbdT
6u9AWpQKXCBfTkBdYiJ23//OYb2MI3jSNwLgjt7RETeJ9r/tSQdirpLsQBqvFAnZ
0E6yove+7u7Y/9waLd64NnHi/Hm3lCXRSHNboTXns5lndcEZOitHTtNCjv0xyBZm
2tIMPNuzjsmhDYAPexZ3FL//2wmUspO8IFgV6dtxQ/PeEMMA3KgqlbbC1j+Qa3bb
bP6MvPJwNQzcmRk13NfIRmPVNnGuV/u3gm3c
-----END CERTIFICATE-----
)EOF";

String urlEncode(const String& value) {
  String encoded;
  const char* hex = "0123456789ABCDEF";

  for (size_t index = 0; index < value.length(); index += 1) {
    const unsigned char current = static_cast<unsigned char>(value.charAt(index));
    if (isalnum(current) || current == '-' || current == '_' || current == '.' || current == '~') {
      encoded += static_cast<char>(current);
    } else {
      encoded += '%';
      encoded += hex[(current >> 4) & 0x0F];
      encoded += hex[current & 0x0F];
    }
  }

  return encoded;
}

String buildStatusUrl() {
  String url = DESK_STATUS_URL;
  url += url.indexOf('?') >= 0 ? '&' : '?';
  url += F("desk_id=");
  url += urlEncode(DESK_ID);
  url += F("&token=");
  url += urlEncode(DESK_STATUS_TOKEN);
  return url;
}

bool hasRemoteConfig() {
  return String(DESK_WIFI_SSID).length() > 0 && String(DESK_STATUS_URL).length() > 0 &&
         String(DESK_STATUS_TOKEN).length() > 0;
}

bool ensureWifiConnected() {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  Serial.print(F("Connecting to Wi-Fi"));
  WiFi.mode(WIFI_STA);
  WiFi.begin(DESK_WIFI_SSID, DESK_WIFI_PASSWORD);

  const unsigned long startedAt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startedAt < DESK_WIFI_CONNECT_TIMEOUT_MS) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("Wi-Fi connection failed."));
    return false;
  }

  Serial.print(F("Wi-Fi connected. IP: "));
  Serial.println(WiFi.localIP());
  return true;
}

bool parseDeskStatus(const String& body, DeskStatus& status) {
  JsonDocument doc;
  const DeserializationError error = deserializeJson(doc, body);
  if (error) {
    Serial.print(F("Status JSON parse failed: "));
    Serial.println(error.c_str());
    return false;
  }

  if (!(doc["ok"] | false)) {
    Serial.print(F("Status endpoint error: "));
    Serial.println(doc["error"] | "unknown_error");
    return false;
  }

  if (!doc["available"].is<bool>()) {
    Serial.println(F("Status JSON missing boolean field: available."));
    return false;
  }

  const bool available = doc["available"];
  status.availability = available ? Availability::Free : Availability::Taken;
  status.bookedBy = available ? "" : String(doc["booked_by"] | "");
  return true;
}

bool fetchRemoteDeskStatus(DeskStatus& status) {
  if (!hasRemoteConfig()) {
    Serial.println(F("Remote status is enabled, but local config is incomplete."));
    return false;
  }

  if (!ensureWifiConnected()) {
    return false;
  }

  WiFiClientSecure client;
  client.setCACert(kGoogleTrustServicesRootR1);

  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(DESK_HTTP_TIMEOUT_MS);

  const String requestUrl = buildStatusUrl();
  if (!http.begin(client, requestUrl)) {
    Serial.println(F("Failed to start HTTPS status request."));
    return false;
  }

  const int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    Serial.print(F("Status request failed: "));
    Serial.println(http.errorToString(httpCode));
    http.end();
    return false;
  }

  const String body = http.getString();
  http.end();
  return parseDeskStatus(body, status);
}

#endif

}  // namespace

DeskStatus fallbackDeskStatus() {
  return kFallbackStatus;
}

bool loadDeskStatus(DeskStatus& status) {
#if DESK_REMOTE_STATUS_ENABLED
  return fetchRemoteDeskStatus(status);
#else
  status = fallbackDeskStatus();
  return true;
#endif
}
