# Estación Meteorológica IoT - BIU

## Descripción del proyecto

El proyecto consiste en la implementación de una estación meteorológica basada en Internet de las Cosas (IoT), utilizando un microcontrolador ESP32 y un sensor DHT22 para la medición de temperatura y humedad relativa.

La información obtenida es transmitida hacia Arduino IoT Cloud y Firebase Realtime Database, permitiendo la visualización, almacenamiento y consulta remota de las mediciones.

## Objetivo

Implementar una solución IoT que permita adquirir, procesar y transmitir información ambiental hacia plataformas en la nube, utilizando protocolos de comunicación segura y mecanismos de autenticación.

## Arquitectura de la solución

La solución está conformada por los siguientes componentes:

- **DHT22:** adquisición de temperatura y humedad.
- **ESP32:** procesamiento y transmisión de las mediciones.
- **Arduino IoT Cloud:** visualización de las variables mediante un Dashboard.
- **Firebase Authentication:** autenticación del dispositivo.
- **Firebase Realtime Database:** almacenamiento de la medición actual.
- **NTP:** sincronización de fecha y hora.
- **API REST:** comunicación entre el ESP32 y Firebase mediante HTTPS.
- **Postman:** validación de las operaciones y reglas de seguridad de Firebase.

## Componentes de hardware

| Componente | Cantidad |
|---|---:|
| ESP32 | 1 |
| Sensor DHT22 | 1 |
| Protoboard | 1 |
| Cable USB | 1 |
| Cables de conexión | Según montaje |

### Conexión del sensor

| DHT22 | ESP32 |
|---|---|
| VCC | 3.3 V |
| DATA | GPIO 21 |
| GND | GND |

Si se utiliza un sensor DHT22 sin módulo integrado, se debe incorporar una resistencia pull-up adecuada entre VCC y DATA.

## Requisitos de software

- Arduino IDE 2.x.
- Paquete de tarjetas ESP32.
- ArduinoIoTCloud.
- Arduino_ConnectionHandler.
- DHT Sensor Library.
- Adafruit Unified Sensor 1.1.15.
- ArduinoJson 7.4.3.
- WiFi, WiFiClientSecure y HTTPClient, incluidas en el paquete ESP32.
- Cuenta en Arduino Cloud.
- Proyecto en Firebase.
- Postman (opcional).

## Estructura del proyecto

| Archivo | Descripción |
|---|---|
| EstacionMeteorologica.ino | Código principal del ESP32. |
| thingProperties.h | Configuración de Arduino IoT Cloud. |
| FirebaseService.h | Autenticación, sincronización NTP y comunicación REST con Firebase. |
| FirebaseCertificates.h | Certificados raíz públicos para conexiones TLS. |
| arduinoSecrets.example.h | Plantilla de configuración de credenciales. |
| .gitignore | Exclusión de archivos sensibles y temporales. |
| docs/ | Archivos de ejemplo para la configuración de Firebase. |
| README.md | Documentación del proyecto. |

## Instalación y configuración

### 1. Obtener el código fuente

Descargar o clonar este repositorio desde GitHub e ingresar a la carpeta EstacionMeteorologica.

### 2. Configurar las credenciales

Crear una copia del archivo arduinoSecrets.example.h con el nombre arduinoSecrets.h.

Configurar las siguientes variables con los valores correspondientes a la infraestructura del usuario:

| Variable | Descripción |
|---|---|
| SECRET_WIFI_SSID | Nombre de la red Wi-Fi. |
| SECRET_WIFI_PASS | Contraseña de la red Wi-Fi. |
| SECRET_DEVICE_ID | Identificador del dispositivo Arduino Cloud. |
| SECRET_DEVICE_KEY | Clave del dispositivo Arduino Cloud. |
| SECRET_FIREBASE_API_KEY | API Key del proyecto Firebase. |
| SECRET_FIREBASE_EMAIL | Correo del usuario de Firebase Authentication. |
| SECRET_FIREBASE_PASSWORD | Contraseña del usuario de Firebase. |
| SECRET_FIREBASE_USER_UID | UID del usuario autorizado. |
| SECRET_FIREBASE_DATABASE_URL | URL de Realtime Database, sin barra final. |
| SECRET_FIREBASE_DATABASE_HOST | Dominio de Realtime Database, sin protocolo HTTPS. |

El archivo arduinoSecrets.h debe permanecer únicamente en el entorno local y no debe publicarse en GitHub.

### 3. Configurar Arduino Cloud

1. Crear y configurar un dispositivo ESP32.
2. Crear un Thing y asociarlo al dispositivo.
3. Crear las variables temperature y humidity de tipo float, con permisos de solo lectura y actualización On Change.
4. Crear un Dashboard para visualizar las mediciones.
5. Incorporar las credenciales del dispositivo en el archivo arduinoSecrets.h.

### 4. Configurar Firebase

1. Crear un proyecto en Firebase.
2. Habilitar Firebase Authentication.
3. Activar el proveedor de autenticación Email/Password.
4. Crear un usuario dedicado para la estación meteorológica.
5. Obtener el UID del usuario y la API Key del proyecto.
6. Crear una instancia de Firebase Realtime Database.
7. Configurar las reglas de seguridad utilizando el archivo de ejemplo ubicado en el directorio docs.
8. Reemplazar el UID de ejemplo por el UID del usuario autorizado antes de publicar las reglas.
9. Importar la estructura JSON de ejemplo.
10. Configurar las credenciales correspondientes en arduinoSecrets.h.

Las mediciones se almacenan en la siguiente ruta:

`/SENSORES/SENSOR_001/medicion_actual`

Cada nueva medición reemplaza la anterior mediante una solicitud HTTP PUT.

### 5. Configurar Arduino IDE

1. Abrir el archivo EstacionMeteorologica.ino.
2. Instalar las bibliotecas requeridas.
3. Seleccionar la placa ESP32 Dev Module.
4. Seleccionar el puerto serial correspondiente.
5. Compilar el código fuente.
6. Cargar el programa al ESP32.
7. Abrir el Monitor Serie a 115200 baudios.

## Funcionamiento

El ESP32 establece una conexión Wi-Fi, sincroniza su reloj y valida las conexiones TLS hacia los servicios de Firebase.

Posteriormente, realiza la autenticación mediante la API REST de Firebase Authentication y obtiene un ID Token que permite ejecutar las operaciones autorizadas en Realtime Database.

Las mediciones de temperatura y humedad se realizan con un intervalo programado de cinco segundos. Los datos son enviados hacia Arduino IoT Cloud y Firebase Realtime Database.

Cada medición contiene los siguientes atributos:

| Atributo | Descripción |
|---|---|
| medicion_id | Identificador consecutivo de la medición. |
| temperatura | Temperatura en grados Celsius. |
| humedad | Humedad relativa en porcentaje. |
| fecha_hora | Fecha y hora en formato ISO 8601 UTC. |

## Validación de funcionamiento

Para verificar la correcta ejecución del proyecto, se deben identificar los siguientes resultados:

- Conexión exitosa a la red Wi-Fi.
- Sincronización de fecha y hora.
- Validación exitosa de las conexiones TLS.
- Autenticación en Firebase mediante respuesta HTTP 200.
- Lectura de temperatura y humedad desde el DHT22.
- Actualización de datos en Firebase mediante respuesta HTTP PUT 200.
- Visualización de las mediciones en Arduino IoT Cloud.

## Seguridad

La solución incorpora mecanismos de seguridad para proteger la comunicación y el acceso a los servicios en la nube:

- Comunicación mediante HTTPS y TLS.
- Validación de certificados raíz.
- Autenticación mediante Firebase Authentication.
- Autorización basada en el UID del usuario.
- Reglas de seguridad en Firebase Realtime Database.
- Validación de los rangos de temperatura y humedad.
- Exclusión de contraseñas, claves y credenciales del repositorio.

Las credenciales se gestionan mediante un archivo de configuración local, excluido del control de versiones mediante .gitignore.

## Limitaciones de la implementación

- Se almacena únicamente la medición actual, sin generar un historial.
- El identificador consecutivo se reinicia cuando se reinicia el ESP32.
- La versión actual no incorpora la renovación automática del ID Token de Firebase, por lo que las escrituras se suspenden cuando expira el token.
- La frecuencia efectiva de transmisión depende de la disponibilidad de la red y de los tiempos de respuesta de los servicios en la nube.
- Los certificados raíz deben revisarse y actualizarse periódicamente.

## Contexto académico

Proyecto desarrollado en el marco del programa Master of Science in Computer Software Engineering.

**Proyecto:** Estación Meteorológica IoT.

**Año:** 2026.
