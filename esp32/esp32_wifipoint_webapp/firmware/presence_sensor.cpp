
#include "presence_sensor.h"
#include "config.h"

#include <Arduino.h>

static bool presence = false;
static unsigned long lastMeasurement = 0;

static float measureDistanceCm() {
  digitalWrite(PRESENCE_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(PRESENCE_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(PRESENCE_TRIG_PIN, LOW);

  unsigned long duration =
      pulseIn(PRESENCE_ECHO_PIN, HIGH, PRESENCE_ECHO_TIMEOUT_US);

  if (duration == 0) {
    return -1.0f;
  }

  return (duration * 0.0343f) / 2.0f;
}

void initPresenceSensor() {
  pinMode(PRESENCE_TRIG_PIN, OUTPUT);
  pinMode(PRESENCE_ECHO_PIN, INPUT);
  digitalWrite(PRESENCE_TRIG_PIN, LOW);

  presence = false;
  lastMeasurement = 0;
}

bool presenceDetected() {
  unsigned long now = millis();

  if (now - lastMeasurement < PRESENCE_MEASURE_INTERVAL_MS) {
    return presence;
  }

  lastMeasurement = now;

  float distance = measureDistanceCm();

  if (distance < 0.0f) {
    return presence;
  }

  presence = distance <= PRESENCE_DISTANCE_CM;

  return presence;
}
