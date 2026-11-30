
#ifndef FIREBASE_SERVICE_H
#define FIREBASE_SERVICE_H

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "arduinoSecrets.h"
#include "FirebaseCertificates.h"

// =====================================
// CONFIGURACION DE FIREBASE
// =====================================

const char FIREBASE_DATABASE_URL[] =
  SECRET_FIREBASE_DATABASE_URL;

const char FIREBASE_AUTH_URL[] =
  "https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword";

const char FIREBASE_REFRESH_URL[] =
  "https://securetoken.googleapis.com/v1/token";

const char FIREBASE_SENSOR_ID[] = "SENSOR_001";

const char FIREBASE_MEDICION_PATH[] =
  "/SENSORES/SENSOR_001/medicion_actual.json";

// =====================================
// CONFIGURACION NTP
// =====================================

const char NTP_SERVER_1[] = "pool.ntp.org";
const char NTP_SERVER_2[] = "time.google.com";

const long GMT_OFFSET_SEC = 0;
const int DAYLIGHT_OFFSET_SEC = 0;

bool ntpConfigurado = false;
bool relojSincronizado = false;

// =====================================
// CONFIGURACION TLS
// =====================================

const char FIREBASE_AUTH_HOST[] =
  "identitytoolkit.googleapis.com";

const char FIREBASE_REFRESH_HOST[] =
  "securetoken.googleapis.com";

const char FIREBASE_DATABASE_HOST[] =
  SECRET_FIREBASE_DATABASE_HOST;

const uint16_t FIREBASE_TLS_PORT = 443;

bool pruebaTLSEjecutada = false;
bool tlsValidado = false;

// =====================================
// VARIABLES DE AUTENTICACION
// =====================================

String firebaseIdToken = "";
String firebaseRefreshToken = "";

unsigned long firebaseTokenInicio = 0;
unsigned long firebaseTokenVigencia = 0;

bool firebaseAutenticado = false;

unsigned long ultimoIntentoAuth = 0;
const unsigned long INTERVALO_AUTH = 30000;

bool intentoAuthRealizado = false;

// Contador consecutivo de mediciones
unsigned long contadorMediciones = 0;


// =====================================
// INICIALIZACION DEL SERVICIO
// =====================================

void initFirebase() {

  Serial.println("Configurando servicio Firebase...");

  Serial.print("Sensor ID: ");
  Serial.println(FIREBASE_SENSOR_ID);

  Serial.print("Firebase Database: ");
  Serial.println(FIREBASE_DATABASE_URL);

  Serial.println("Configuracion inicial Firebase completada.");
}


// =====================================
// SINCRONIZACION NTP
// =====================================

void sincronizarNTP() {

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (!ntpConfigurado) {

    Serial.println("Configurando sincronizacion NTP...");

    configTime(
      GMT_OFFSET_SEC,
      DAYLIGHT_OFFSET_SEC,
      NTP_SERVER_1,
      NTP_SERVER_2
    );

    ntpConfigurado = true;
  }

  if (!relojSincronizado) {

    time_t ahora = time(nullptr);

    // Verificar que el reloj tenga una fecha plausible
    if (ahora >= 1767225600) {

      relojSincronizado = true;

      struct tm fechaUTC;
      gmtime_r(&ahora, &fechaUTC);

      char fechaHora[25];

      strftime(
        fechaHora,
        sizeof(fechaHora),
        "%Y-%m-%dT%H:%M:%SZ",
        &fechaUTC
      );

      Serial.println("Reloj con fecha valida.");
      Serial.print("Fecha y hora UTC: ");
      Serial.println(fechaHora);
    }
  }
}


// =====================================
// VALIDACION DE CONEXIONES TLS
// =====================================

bool validarConexionTLS(const char* host) {

  WiFiClientSecure client;

  // Configurar certificados de confianza
  client.setCACert(FIREBASE_ROOT_CA);

  // Limitar tiempo de negociacion TLS
  client.setHandshakeTimeout(10);

  Serial.println("----------------------------");
  Serial.print("Validando conexion TLS con: ");
  Serial.println(host);

  Serial.print("Memoria Heap disponible: ");
  Serial.print(ESP.getFreeHeap());
  Serial.println(" bytes");

  bool conexionExitosa = client.connect(
    host,
    FIREBASE_TLS_PORT
  );

  if (conexionExitosa) {

    Serial.println("Conexion TLS exitosa.");

  } else {

    Serial.println("Error al establecer conexion TLS.");

    char errorTLS[256];

    client.lastError(errorTLS, sizeof(errorTLS));

    Serial.print("Detalle del error: ");
    Serial.println(errorTLS);
  }

  client.stop();

  return conexionExitosa;
}

// =====================================
// PRUEBA DE SERVICIOS FIREBASE
// =====================================

void ejecutarPruebaTLS() {

  if (pruebaTLSEjecutada) {
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (!relojSincronizado) {
    return;
  }

  pruebaTLSEjecutada = true;

  Serial.println();
  Serial.println("Iniciando validacion TLS de Firebase...");

  bool authOK =
    validarConexionTLS(FIREBASE_AUTH_HOST);

  bool refreshOK =
    validarConexionTLS(FIREBASE_REFRESH_HOST);

  bool databaseOK =
    validarConexionTLS(FIREBASE_DATABASE_HOST);

  tlsValidado = authOK && refreshOK && databaseOK;

  Serial.println("============================");
  Serial.println("RESULTADO VALIDACION TLS");

  Serial.print("Firebase Authentication: ");
  Serial.println(authOK ? "OK" : "ERROR");

  Serial.print("Secure Token Service: ");
  Serial.println(refreshOK ? "OK" : "ERROR");

  Serial.print("Realtime Database: ");
  Serial.println(databaseOK ? "OK" : "ERROR");

  if (tlsValidado) {

    Serial.println("Validacion TLS completada correctamente.");

  } else {

    Serial.println("Validacion TLS incompleta.");
  }

  Serial.println("============================");
}


// =====================================
// AUTENTICACION REST FIREBASE
// =====================================

bool autenticarFirebase() {

  if (WiFi.status() != WL_CONNECTED ||
      !relojSincronizado) return false;

  WiFiClientSecure client;
  client.setCACert(FIREBASE_ROOT_CA);
  client.setHandshakeTimeout(10);

  HTTPClient http;

  String url = String(FIREBASE_AUTH_URL) +
               "?key=" + SECRET_FIREBASE_API_KEY;

  Serial.println("----------------------------");
  Serial.println("Iniciando autenticacion Firebase...");

  http.setConnectTimeout(5000);
  http.setTimeout(5000);

  if (!http.begin(client, url)) {

    Serial.println("Error al inicializar cliente HTTPS.");
    return false;
  }

  http.addHeader(
    "Content-Type",
    "application/json"
  );

  // Construir JSON de autenticacion
  JsonDocument solicitud;

  solicitud["email"] = SECRET_FIREBASE_EMAIL;
  solicitud["password"] = SECRET_FIREBASE_PASSWORD;
  solicitud["returnSecureToken"] = true;

  String cuerpoSolicitud;

  serializeJson(solicitud, cuerpoSolicitud);

  // Ejecutar peticion POST
  int codigoHTTP = http.POST(cuerpoSolicitud);

  Serial.print("Codigo HTTP: ");
  Serial.println(codigoHTTP);

  if (codigoHTTP != 200) {

    Serial.println("Error de autenticacion Firebase.");

    http.end();
    return false;
  }

  // Procesar respuesta JSON
  JsonDocument respuesta;

  DeserializationError error =
    deserializeJson(respuesta, http.getString());

  http.end();

  if (error) {

    Serial.println("Error al interpretar respuesta JSON.");
    return false;
  }

  // Extraer datos de autenticacion
  const char* idToken =
    respuesta["idToken"] | "";

  const char* refreshToken =
    respuesta["refreshToken"] | "";

  const char* localId =
    respuesta["localId"] | "";

  const char* expiresIn =
    respuesta["expiresIn"] | "0";

  unsigned long vigencia =
    strtoul(expiresIn, nullptr, 10);

  // Validar respuesta
  if (strlen(idToken) == 0 ||
      strlen(refreshToken) == 0 ||
      vigencia == 0 ||
      vigencia > 86400) {

    Serial.println("Respuesta de autenticacion incompleta.");
    return false;
  }

  // Validar identidad del usuario autorizado
  if (strcmp(localId,
      SECRET_FIREBASE_USER_UID) != 0) {

    Serial.println("UID de Firebase no autorizado.");
    return false;
  }

  // Almacenar tokens en memoria
  firebaseIdToken = idToken;
  firebaseRefreshToken = refreshToken;

  firebaseTokenInicio = millis();
  firebaseTokenVigencia = vigencia * 1000UL;

  firebaseAutenticado = true;

  Serial.println("Autenticacion Firebase exitosa.");

  Serial.print("Usuario UID: ");
  Serial.println(localId);

  Serial.print("Vigencia del token: ");
  Serial.print(vigencia);
  Serial.println(" segundos");

  Serial.println("ID Token recibido correctamente.");
  Serial.println("Refresh Token recibido correctamente.");

  return true;
}


// =====================================
// CONTROL DE AUTENTICACION FIREBASE
// =====================================

void gestionarAutenticacionFirebase() {

  if (firebaseAutenticado) return;

  // Validar conectividad y sincronizacion del reloj
  if (WiFi.status() != WL_CONNECTED ||
      !relojSincronizado) return;

  // Controlar intervalo entre intentos
  if (intentoAuthRealizado &&
      millis() - ultimoIntentoAuth < INTERVALO_AUTH) return;

  intentoAuthRealizado = true;

  // Ejecutar autenticacion
  autenticarFirebase();

  ultimoIntentoAuth = millis();
}

// Construccion del JSON de medicion
bool construirJSONMedicion(float temperatura,
                           float humedad,
                           String &jsonMedicion) {

  // Validar sincronizacion del reloj
  if (!relojSincronizado) {
    Serial.println("Reloj no sincronizado.");
    return false;
  }

  // Validar mediciones del sensor DHT22
  if (!isfinite(temperatura) || !isfinite(humedad) ||
      temperatura < -40.0 || temperatura > 80.0 ||
      humedad < 0.0 || humedad > 100.0) {

    Serial.println("Mediciones fuera del rango permitido.");
    return false;
  }

  // Obtener fecha y hora UTC
  time_t ahora = time(nullptr);
  struct tm fechaUTC;

  if (gmtime_r(&ahora, &fechaUTC) == nullptr) {
    Serial.println("Error al obtener fecha y hora.");
    return false;
  }

  char fechaHora[25];

  strftime(fechaHora, sizeof(fechaHora),
           "%Y-%m-%dT%H:%M:%SZ", &fechaUTC);

  // Generar identificador consecutivo
  contadorMediciones++;

  char medicionId[32];

  snprintf(medicionId, sizeof(medicionId),
           "medicion_%03lu", contadorMediciones);

  // Construir documento JSON
  JsonDocument documento;

  documento["medicion_id"] = medicionId;
  documento["temperatura"] = temperatura;
  documento["humedad"] = humedad;
  documento["fecha_hora"] = fechaHora;

  // Serializar documento JSON
  jsonMedicion = "";
  serializeJson(documento, jsonMedicion);

  return true;
}

// Enviar medicion a Firebase Realtime Database
bool enviarMedicionFirebase(const String &jsonMedicion) {

  // Validar condiciones de conexion
  if (WiFi.status() != WL_CONNECTED ||
      !relojSincronizado ||
      !firebaseAutenticado ||
      firebaseIdToken.isEmpty()) {

    Serial.println("Firebase no disponible.");
    return false;
  }

  // Validar vigencia del ID Token
  if (millis() - firebaseTokenInicio >=
      firebaseTokenVigencia) {

    Serial.println("ID Token expirado.");
    return false;
  }

  // Configurar conexion segura TLS
  WiFiClientSecure client;

  client.setCACert(FIREBASE_ROOT_CA);
  client.setHandshakeTimeout(10);

  HTTPClient http;

  // Construir URL de Firebase
  String url = String(FIREBASE_DATABASE_URL) +
               FIREBASE_MEDICION_PATH +
               "?auth=" + firebaseIdToken;

  http.setConnectTimeout(5000);
  http.setTimeout(5000);

  Serial.println("Enviando medicion a Firebase...");

  // Inicializar cliente HTTPS
  if (!http.begin(client, url)) {

    Serial.println("Error al inicializar cliente HTTPS.");
    return false;
  }

  // Configurar encabezado HTTP
  http.addHeader("Content-Type", "application/json");

  // Ejecutar solicitud PUT
  int codigoHTTP = http.PUT(jsonMedicion);

  Serial.print("Codigo HTTP PUT: ");
  Serial.println(codigoHTTP);

  // Validar respuesta
  if (codigoHTTP == 200) {

    Serial.println("Medicion almacenada en Firebase.");

    http.end();
    return true;
  }

  Serial.println("Error al almacenar medicion en Firebase.");

  http.end();

  return false;
}


#endif
