
#include "light_controller.h"
#include "config.h"

bool lightState = false;

void initLight() {
  pinMode(LIGHT_PIN, OUTPUT);
  turnLightOff();
}

void turnLightOn() {
  lightState = true;
  digitalWrite(LIGHT_PIN, LIGHT_ON);
}

void turnLightOff() {
  lightState = false;
  digitalWrite(LIGHT_PIN, LIGHT_OFF);
}

bool isLightOn() {
  return lightState;
}
