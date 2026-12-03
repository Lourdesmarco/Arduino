
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

bool loadConfig(JsonDocument& doc);
bool saveConfig(JsonDocument& doc);

bool wasScheduleExecuted(int id, int date);
void markScheduleExecuted(int id, int date);
