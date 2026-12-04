#pragma once

#define LIGHT_PIN 2

// Ajustar según el hardware definitivo.
#define LIGHT_ON HIGH
#define LIGHT_OFF LOW

#define PRESENCE_TRIG_PIN 5
#define PRESENCE_ECHO_PIN 18
#define PRESENCE_DISTANCE_CM 100
#define PRESENCE_ECHO_TIMEOUT_US 30000
#define PRESENCE_MEASURE_INTERVAL_MS 200

#define MAX_SCHEDULES 10

#define DEFAULT_TIMEOUT_MINUTES 10

// Zona horaria peninsular española.
#define DEFAULT_TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
