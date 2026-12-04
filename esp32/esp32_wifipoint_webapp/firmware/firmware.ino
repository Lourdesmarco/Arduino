
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <time.h>
#include <sys/time.h>

#include "config.h"
#include "storage.h"
#include "scheduler.h"
#include "light_controller.h"
#include "presence_sensor.h"

const char* AP_SSID = "LUMINARIA-001";
const char* AP_PASSWORD = "luzdemo123";

WebServer server(80);

JsonDocument config;

void sendJson(int status, JsonDocument& doc) {
  String response;
  serializeJson(doc, response);

  server.send(status, "application/json", response);
}

String contentTypeFor(const String& path) {
  if (path.endsWith(".html")) return "text/html";
  if (path.endsWith(".css")) return "text/css";
  if (path.endsWith(".js")) return "application/javascript";
  if (path.endsWith(".json")) return "application/json";
  if (path.endsWith(".svg")) return "image/svg+xml";
  if (path.endsWith(".png")) return "image/png";
  if (path.endsWith(".jpg") || path.endsWith(".jpeg")) return "image/jpeg";
  if (path.endsWith(".ico")) return "image/x-icon";
  if (path.endsWith(".woff2")) return "font/woff2";
  return "text/plain";
}

bool serveFile(const String& uri) {
  String path = uri;

  if (path.endsWith("/")) {
    path += "index.html";
  }

  if (!LittleFS.exists(path)) {
    return false;
  }

  File file = LittleFS.open(path, "r");

  if (!file) {
    return false;
  }

  server.streamFile(file, contentTypeFor(path));
  file.close();

  return true;
}

void handleNotFound() {
  if (server.uri().startsWith("/api/")) {
    server.send(404, "application/json",
                "{\"error\":\"No encontrado\"}");
    return;
  }

  if (serveFile(server.uri())) return;
  if (serveFile("/index.html")) return;

  server.send(404, "text/plain", "No encontrado");
}

void handleStatus() {

  JsonDocument doc;

  time_t now;
  time(&now);

  doc["light"] = isLightOn();
  doc["scheduleActive"] = isScheduleActive();
  doc["clockConfigured"] = now >= 1760000000;
  doc["timestamp"] = (long long)now;
  doc["presence"] = presenceDetected();

  sendJson(200, doc);
}

void handleGetConfig() {
  JsonDocument doc;
  doc.set(config);

  sendJson(200, doc);
}

void handleSaveConfig() {

  JsonDocument newConfig;

  DeserializationError error =
      deserializeJson(newConfig, server.arg("plain"));

  if (error) {
    server.send(400, "application/json",
                "{\"error\":\"JSON invalido\"}");
    return;
  }

  if (!newConfig["enabled"].is<bool>() ||
      !newConfig["timeoutMinutes"].is<int>() ||
      !newConfig["schedules"].is<JsonArray>()) {

    server.send(400, "application/json",
                "{\"error\":\"Configuracion incompleta\"}");
    return;
  }

  int timeout = newConfig["timeoutMinutes"];

  if (timeout < 1 || timeout > 1440 ||
      newConfig["schedules"].size() > MAX_SCHEDULES) {

    server.send(400, "application/json",
                "{\"error\":\"Valores fuera de rango\"}");
    return;
  }

  // Guardar primero la configuración.
  if (!saveConfig(newConfig)) {
    server.send(500, "application/json",
                "{\"error\":\"Error guardando configuracion\"}");
    return;
  }

  config.set(newConfig);

  // Una configuración nueva cancela el ciclo actual.
  turnLightOff();

  updateSchedulerConfig(config);

  server.send(200, "application/json",
              "{\"success\":true}");
}

void handleSetTime() {

  JsonDocument doc;

  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json",
                "{\"error\":\"JSON invalido\"}");
    return;
  }

  if (!doc["timestamp"].is<long long>()) {
    server.send(400, "application/json",
                "{\"error\":\"Timestamp invalido\"}");
    return;
  }

  long long timestamp = doc["timestamp"].as<long long>();

  if (timestamp < 1760000000LL ||
      timestamp > 2000000000LL) {

    server.send(400, "application/json",
                "{\"error\":\"Timestamp fuera de rango\"}");
    return;
  }

  struct timeval tv;
  tv.tv_sec = timestamp;
  tv.tv_usec = 0;

  settimeofday(&tv, nullptr);

  server.send(200, "application/json",
              "{\"success\":true}");
}

void handleManualLight() {

  JsonDocument doc;

  if (deserializeJson(doc, server.arg("plain")) ||
      !doc["state"].is<bool>()) {

    server.send(400, "application/json",
                "{\"error\":\"Estado invalido\"}");
    return;
  }

  bool state = doc["state"];

  if (state) {
    turnLightOn();
  } else {
    turnLightOff();
  }

  server.send(200, "application/json",
              "{\"success\":true}");
}

void setup() {

  Serial.begin(115200);

  if (!LittleFS.begin(true)) {
    Serial.println("Error montando LittleFS");
  }

  initLight();
  initPresenceSensor();

  // Cargar configuración guardada.
  if (!loadConfig(config)) {

    config["enabled"] = true;
    config["timeoutMinutes"] = DEFAULT_TIMEOUT_MINUTES;
    config["timezone"] = DEFAULT_TIMEZONE;
    config["schedules"] = JsonArray();

    saveConfig(config);
  }

  const char* timezone =
      config["timezone"] | DEFAULT_TIMEZONE;

  setenv("TZ", timezone, 1);
  tzset();

  initScheduler(config);

  // Crear Access Point.
  WiFi.mode(WIFI_AP);
  WiFi.softAP(
    AP_SSID,
    AP_PASSWORD,
    1,
    false,
    4
  );

  Serial.print("IP luminaria: ");
  Serial.println(WiFi.softAPIP());

  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handleSaveConfig);
  server.on("/api/time", HTTP_POST, handleSetTime);
  server.on("/api/light", HTTP_POST, handleManualLight);

  server.onNotFound(handleNotFound);

  server.begin();

  Serial.println("Luminaria preparada");
}

void loop() {

  server.handleClient();

  updateScheduler();

  delay(10);
}
