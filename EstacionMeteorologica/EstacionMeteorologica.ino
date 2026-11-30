#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#include "thingProperties.h"
#include "DHT.h"
#include "FirebaseService.h"

// =====================================
// CONFIGURACION DEL SENSOR DHT22
// =====================================

#define DHTPIN 21
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

// =====================================
// CONFIGURACION DE ENVIO
// =====================================
unsigned long ultimoAvisoWiFi = 0;
unsigned long ultimoEnvio = 0;
const unsigned long intervalo = 5000;

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("Iniciando estacion meteorologica...");

  // Inicializar sensor
  dht.begin();

  // Configurar propiedades de Arduino Cloud
  initProperties();

  // Iniciar conexion WiFi y Arduino Cloud
  Serial.println("Conectando a Arduino Cloud...");

  setDebugMessageLevel(2);

  ArduinoCloud.begin(ArduinoIoTPreferredConnection);

  ArduinoCloud.printDebugInfo();

  // Inicializar servicio Firebase
  initFirebase();

}

// =====================================
// LOOP
// =====================================

void loop() {

  ArduinoCloud.update();
  // Sincronizar reloj del ESP32
  sincronizarNTP();
  // Validar conexiones seguras con Firebase
  ejecutarPruebaTLS();

  // Gestionar autenticacion Firebase
  gestionarAutenticacionFirebase();

  // Verificar conexion WiFi
  if (WiFi.status() == WL_CONNECTED) {

    if (millis() - ultimoEnvio >= intervalo) {

      ultimoEnvio = millis();

      // Leer sensor DHT22
      float t = dht.readTemperature();
      float h = dht.readHumidity();

      // Validar lecturas
      if (isnan(t) || isnan(h)) {

        Serial.println("Error al leer el sensor DHT22");
        return;
      }

      // Actualizar variables de Arduino Cloud
      temperature = t;
      humidity = h;

      // Mostrar resultados
      Serial.println("----------------------------");

      Serial.print("Temperatura: ");
      Serial.print(temperature);
      Serial.println(" °C");

      Serial.print("Humedad: ");
      Serial.print(humidity);
      Serial.println(" %");

      Serial.println("Variables actualizadas para Arduino Cloud");

      // Construir JSON de medicion para Firebase
      String jsonMedicion;

      if (construirJSONMedicion(temperature,
                                humidity,
                                jsonMedicion)) {

        Serial.println("JSON de medicion Firebase:");
        Serial.println(jsonMedicion);

        // Enviar medicion a Firebase
        if (enviarMedicionFirebase(jsonMedicion)) {

          Serial.println("Actualizacion Firebase exitosa.");

        } else {

          Serial.println("Actualizacion Firebase fallida.");
        }

      } else {

        Serial.println("Error al construir JSON de medicion.");
      }
      
    }

  } else {

    if (millis() - ultimoAvisoWiFi >= 5000) {
      ultimoAvisoWiFi = millis();
      Serial.println("Esperando conexion WiFi...");
  }
  }
}
