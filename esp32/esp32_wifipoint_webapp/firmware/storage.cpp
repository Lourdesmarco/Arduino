
#include "storage.h"

#include <Preferences.h>

Preferences prefs;

bool loadConfig(JsonDocument& doc) {

  prefs.begin("luminaria", true);

  String json = prefs.getString("config", "");

  prefs.end();

  if (json.isEmpty()) {
    return false;
  }

  return deserializeJson(doc, json) == DeserializationError::Ok;
}

bool saveConfig(JsonDocument& doc) {

  String json;

  serializeJson(doc, json);

  prefs.begin("luminaria", false);

  size_t written = prefs.putString("config", json);

  prefs.end();

  return written > 0;
}

bool wasScheduleExecuted(int id, int date) {

  char key[12];
  snprintf(key, sizeof(key), "f%d", id);

  prefs.begin("luminaria", true);

  int lastDate = prefs.getInt(key, 0);

  prefs.end();

  return lastDate == date;
}

void markScheduleExecuted(int id, int date) {

  char key[12];
  snprintf(key, sizeof(key), "f%d", id);

  prefs.begin("luminaria", false);

  prefs.putInt(key, date);

  prefs.end();
}
