
#include <WiFi.h>
#include <WiFiUdp.h>

// Configuracion WiFi
const char* ssid = "RED_WIFI";
const char* password = "PASSWORD_WIFI";

// Conexion UDP
WiFiUDP udp;
const char* ipPC = "192.168.0.0"; // IP de tu ordenador
const int puerto = 4210;

//const char* deviceID = "ESP32_01";
String deviceID;

// Sensor
const int sensorPin = 34;
const int muestras = 5;

void setup() {
  Serial.begin(115200);

  

  // Conexion WiFi
  WiFi.begin(ssid, password);
  Serial.print("Conectando");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

// Obtener identificador unico
  deviceID = WiFi.macAddress();
  
  Serial.println("\nWiFi conectado");
  Serial.println(deviceID);
  Serial.println(WiFi.localIP());

  udp.begin(4211);
  analogReadResolution(12);
}

void loop() {
  //int valor = analogRead(sensorPin);
  long suma = 0;

  for (int i = 0; i < muestras; i++) {
    suma += analogRead(sensorPin);
    delayMicroseconds(500);
  }

  int valor = suma / muestras;
  String mensaje = deviceID + "," + String(valor);

  // Enviar lectura por UDP
  udp.beginPacket(ipPC, puerto);
  udp.print(mensaje);
  udp.endPacket();

  delay(5);
}
