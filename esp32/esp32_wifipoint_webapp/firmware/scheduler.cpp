
#include "scheduler.h"
#include "storage.h"
#include "light_controller.h"
#include "presence_sensor.h"
#include "config.h"

#include <time.h>

JsonDocument* currentConfig = nullptr;

bool scheduleActive = false;
bool triggered = false;

unsigned long activationMillis = 0;

int currentEventId = -1;

void initScheduler(JsonDocument& config) {
  currentConfig = &config;

  scheduleActive = false;
  triggered = false;

  turnLightOff();
}

void updateSchedulerConfig(JsonDocument& config) {
  currentConfig = &config;
}

bool isScheduleActive() {
  return scheduleActive;
}

bool wasTriggered() {
  return triggered;
}

void activateSchedule(int id) {

  currentEventId = id;
  scheduleActive = true;
  triggered = true;

  activationMillis = millis();

  turnLightOn();
}

void finishSchedule() {

  turnLightOff();

  scheduleActive = false;
  currentEventId = -1;
}

void checkSchedules() {

  if (!currentConfig) return;

  if (!(*currentConfig)["enabled"].as<bool>()) return;

  time_t now;
  time(&now);

  // No ejecutar sin hora sincronizada.
  if (now < 1760000000) return;

  struct tm timeInfo;

  if (!localtime_r(&now, &timeInfo)) return;

  int weekday = timeInfo.tm_wday == 0
                  ? 7
                  : timeInfo.tm_wday;

  int currentMinute =
      timeInfo.tm_hour * 60 + timeInfo.tm_min;

  int date =
      (timeInfo.tm_year + 1900) * 10000 +
      (timeInfo.tm_mon + 1) * 100 +
      timeInfo.tm_mday;

  JsonArray schedules =
      (*currentConfig)["schedules"].as<JsonArray>();

  for (JsonObject item : schedules) {

    if (!item["enabled"].as<bool>()) continue;

    int id = item["id"] | -1;

    const char* scheduledTime = item["time"] | "";

    int hour = 0;
    int minute = 0;

    if (sscanf(scheduledTime, "%d:%d",
               &hour, &minute) != 2) {
      continue;
    }

    if (hour < 0 || hour > 23 ||
        minute < 0 || minute > 59) {
      continue;
    }

    bool validDay = false;

    JsonArray days = item["days"].as<JsonArray>();

    for (int day : days) {
      if (day == weekday) {
        validDay = true;
        break;
      }
    }

    if (!validDay) continue;

    if (currentMinute != hour * 60 + minute) continue;

    if (wasScheduleExecuted(id, date)) continue;

    // Registrar antes de activar para evitar
    // duplicados tras un reinicio.
    markScheduleExecuted(id, date);

    activateSchedule(id);

    break;
  }
}

void updateScheduler() {

  // Si el sistema no tiene hora válida,
  // no ejecutar programaciones.
  time_t now;
  time(&now);

  if (now < 1760000000) {
    if (scheduleActive) finishSchedule();
    return;
  }

  // Si se deshabilita la luminaria,
  // detener el ciclo activo.
  if (!currentConfig ||
      !(*currentConfig)["enabled"].as<bool>()) {

    if (scheduleActive) finishSchedule();

    checkSchedules();
    return;
  }

  // Gestionar un ciclo de iluminación activo.
  if (scheduleActive) {

    // La presencia provoca apagado inmediato.
    if (presenceDetected()) {
      finishSchedule();
      return;
    }

    int timeoutMinutes =
        (*currentConfig)["timeoutMinutes"] |
        DEFAULT_TIMEOUT_MINUTES;

    unsigned long timeoutMillis =
        (unsigned long)timeoutMinutes * 60000UL;

    if (millis() - activationMillis >= timeoutMillis) {
      finishSchedule();
    }

    return;
  }

  // Si no hay ciclo activo, buscar otra programación.
  checkSchedules();
}
