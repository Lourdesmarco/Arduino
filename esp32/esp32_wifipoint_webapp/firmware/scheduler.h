
#pragma once

#include <ArduinoJson.h>

void initScheduler(JsonDocument& config);
void updateScheduler();
void updateSchedulerConfig(JsonDocument& config);

bool isScheduleActive();
bool wasTriggered();
