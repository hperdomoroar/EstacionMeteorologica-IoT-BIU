#ifndef THING_PROPERTIES_H
#define THING_PROPERTIES_H

#include <ArduinoIoTCloud.h>
#include <Arduino_ConnectionHandler.h>
#include "arduinoSecrets.h"

// Configuración de la red Wi-Fi
const char SSID[] = SECRET_WIFI_SSID;
const char PASS[] = SECRET_WIFI_PASS;

// Variables de Arduino Cloud
float temperature;
float humidity;

// Configuracion de conexion Arduino Cloud
WiFiConnectionHandler ArduinoIoTPreferredConnection(SSID, PASS);


void initProperties() {


  // 2. CONFIGURAR ARDUINO CLOUD
  Serial.println("Configuring Arduino Cloud...");

  ArduinoCloud.setBoardId(SECRET_DEVICE_ID);
  ArduinoCloud.setSecretDeviceKey(SECRET_DEVICE_KEY);

  ArduinoCloud.addProperty(
    temperature, READ, ON_CHANGE, NULL
  );

  ArduinoCloud.addProperty(
    humidity, READ, ON_CHANGE, NULL
  );

  Serial.println("Arduino Cloud configured!");
}

#endif
