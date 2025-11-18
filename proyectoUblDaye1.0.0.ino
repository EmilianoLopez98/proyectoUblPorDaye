//Bibliotecas
#include <ezTime.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <SD.h>
#include <LiquidCrystal_I2C.h>
#include <PubSubClient.h>


//Sensores, leds, buzzer
#define MQ2 35
#define MICROFONO 34
#define DHTPIN 2
#define DHTTYPE DHT11
#define CS_PIN 5
#define buzzer 14
#define ledVerde 27
#define ledAmarillo 26
#define ledRojo 25


//Wifi y servidor
const char* ssid = "DarkPc";
const char* password = "co9ntra6";
WebServer server(80);


//MQTT
const char *mqtt_broker = "broker.emqx.io";
const char *topic = "aula/sensores";
const char *mqtt_username = "emqx";
const char *mqtt_password = "public";
const int mqtt_port = 1883;


//Clases
Timezone zH;
WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);
File archivo;
LiquidCrystal_I2C lcd(0x27,16,2);


//Variables
String nombreArchivo = "/log_default.json";
float g = analogRead(MQ2);
float m = analogRead(MICROFONO);
float h = dht.readHumidity();
float t = dht.readTemperature();
String datosEndPoint;
unsigned long tiempoActual;
unsigned long tiempoM = 0; //Tiempo para obtener datos de microfono
unsigned long tiempoRD = 0; //Tiempo para repartir datos

//Página HTML
void handleRoot() {
  String html = R"=====(
  <!DOCTYPE html>
  <html>
  <head>
      <meta charset="UTF-8">
      <meta name="viewport" content="width=device-width, initial-scale=1.0">
      <title>Datos de Sensores ESP32</title>
      <style>
          * {
            margin: 0;
            padding: 0;
          }
          body {
            font-family: Arial;
            background-color: #000;
          }
          #mainContainer {
            display: flex;
            flex-direction: column;
            justify-content: center;
            align-items: center;
            box-sizing: border-box;
            padding: 10px;
            border-radius: 10px;
            margin: auto;
            background-color: #222;
            color: #DDD;
            width: 80%;
          }
          h5 {
            margin: 10px 0 10px 0;
          }
          #card {
            width: 100%;
            display: flex;
            flex-direction: column;
            background-color: #444;
            color: #DDD;
            box-sizing: border-box;
            padding: 10px;
            border-radius: 5px;
            text-align: center;
          }
          .titulo {
            font-style: italic;
            font-weight: bold;
            margin: 0 0 5px 0;
          }
          .datosS {
            margin-bottom: 5px;
          }
          #descargarBtn {
            background-color: blue;
            color: #DDD;
            border: none;
            border-radius: 5px;
            width: 100%;
            min-height: 30px;
            margin-bottom: 5px;
          }
          #borrarBtn {
            background-color: red;
            color: #DDD;
            border: none;
            border-radius: 5px;
            width: 100%;
            min-height: 30px;
          }
      </style>
  </head>
  <body>
      <div id="mainContainer">
        <h3>UBL PROJECT BY DAYE</h3>
        <h5>Sensores</h5>
        <div id="card">
          <p class="titulo">MQ2:</p>
          <p id="mq2" class="datosS">---</p>
          <p class="titulo">Microfono:</p>
          <p id="microfono" class="datosS">---</p>
          <p class="titulo">Humedad:</p>
          <p id="humedad" class="datosS">---</p>
          <p class="titulo">Temperatura:</p>
          <p id="temperatura" class="datosS">---</p>
          <button id="descargarBtn" onclick="descargarArchivo()">
            Consultar archivo JSON
          </button>
          <button id="borrarBtn" onclick="borrarSD()">
            Borrar memoria SD
          </button>
        </div>
      </div>

      <script>
          async function cargarDatos(){
              try {
                  let r = await fetch("/datos");
                  let d = await r.json();

                  document.getElementById("mq2").textContent = d.MQ2;
                  document.getElementById("microfono").textContent = d.Microfono;
                  document.getElementById("humedad").textContent = d.humedad;
                  document.getElementById("temperatura").textContent = d.temperatura;
              }
              catch(e){
                  console.log("Error obteniendo datos:", e);
              }
          }

          async function borrarSD(){
              if (!confirm("¿Seguro que quieres borrar TODA la memoria SD?")) return;
              let r = await fetch("/clear");
              let t = await r.text();
              alert(t);
          }

          function descargarArchivo() {
              window.location.href = "/download";
          }

          setInterval(cargarDatos, 2000);
          cargarDatos(); // Obtener datos al inicio
      </script>
  </body>
  </html>
  )=====";

  server.send(200, "text/html", html);
}


//Funcion para conectar wifi
void conectarWifi(){
  Serial.print("Conectando a... ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi conectado.");
  Serial.println("Dirección IP: ");
  Serial.println(WiFi.localIP());
  waitForSync();
}


//Funcion para conectar MQTT
void conectarMQTT(){
  client.setServer(mqtt_broker, mqtt_port);
  client.setCallback(callback);
  while (!client.connected()) {
      String client_id = "esp32-client-";
      client_id += String(WiFi.macAddress());
      Serial.printf("The client %s connects to the public MQTT broker\n", client_id.c_str());
      if (client.connect(client_id.c_str(), mqtt_username, mqtt_password)) {
          Serial.println("Public EMQX MQTT broker connected");
      } else {
          Serial.print("failed with state ");
          Serial.print(client.state());
          delay(2000);
      }
  }
}


//Funcion para publicar en los topics
void publiSubsMQTT(String contenido){
  //Para poder publicar en MQTT es importante el ".c_str()" en la variable
  client.publish(topic, contenido.c_str());
  client.subscribe(topic);
}


//Funcion callback para mensajes recibidos
void callback(char *topic, byte *payload, unsigned int length) {
    Serial.print("Message arrived in topic: ");
    Serial.println(topic);
    Serial.print("Message:");
    for (int i = 0; i < length; i++) {
        Serial.print((char) payload[i]);
    }
    Serial.println();
    Serial.println("-----------------------");
}


//Funcion para configurar servidor
void configurarServidor(){
  //HTML
  server.on("/", handleRoot);

  //Crear archivo JSON
  server.on("/datos", []() {
    String jsonEP = datosEndPoint;
    server.send(200, "application/json", jsonEP);
  });

  //Borrar toda la SD
  server.on("/clear", []() {
    if (borrarTodoSD()) {
      server.send(200, "text/plain", "Memoria SD borrada correctamente.");
      crearNombreArchivo(); // nuevo archivo limpio
    } else {
      server.send(500, "text/plain", "Error al borrar la SD.");
    }
  });

  //Descargar JSON
  server.on("/download", []() {
    if (!SD.exists(nombreArchivo)) {
      server.send(404, "text/plain", "Archivo no encontrado");
      return;
    }

    File f = SD.open(nombreArchivo, FILE_READ);
    if (!f) {
      server.send(500, "text/plain", "No se pudo abrir el archivo");
      return;
    }

    server.streamFile(f, "application/json");
    f.close();
  });

  //Iniciar servidor
  server.begin();
  Serial.println("Servidor HTTP iniciado");
}


//Funcion para comprobar que la SD funciona
void comprobarSd(){
  if (!SD.begin(CS_PIN)) {
    Serial.println("Inicialización de tarjeta fallida");
  };
}


void crearNombreArchivo() {
  nombreArchivo = "/log_" + String(zH.day()) + String(zH.month()) + String(zH.year()) + ".json";
  Serial.println("Nombre de archivo JSON: " + nombreArchivo);

  if (!SD.exists(nombreArchivo)) {
    File f = SD.open(nombreArchivo, FILE_WRITE);
    if (f) {
      f.println("[");// iniciamos JSON array
      f.close();
    }
  }
}


void guardarDatosJSON(String json) {
  File f = SD.open(nombreArchivo, FILE_APPEND);
  if (!f) {
    Serial.println("No se pudo abrir archivo JSON para guardar datos");
    return;
  }

  json += ", ";

  f.println(json);
  f.close();

  Serial.println("Dato guardado en JSON.");
}


bool borrarTodoSD() {
  Serial.println("Borrando TODO el contenido de la SD...");
  File root = SD.open("/");

  File archivo;
  while ((archivo = root.openNextFile())) {
    String nombre = archivo.name();
    archivo.close();
    SD.remove(("/" + nombre).c_str());
  }

  Serial.println("Memoria SD borrada completamente.");
  return true;
}


//Obtener datos de todos los sensores
String repartirDatos(float a, float b, float c, float d){
  //Orden de los sensores(datos): Gas, Microfono, DHT11: humedad-temperatura
  float datos[4] = {a, b, c, d};

  String json = "{";

  json += R"raw("Hora": ")raw";
  json += String(zH.dateTime());
  json += R"raw(",)raw";

  json += R"raw("MQ2": ")raw";
  json += String(datos[0]);
  json += R"raw(",)raw";

  json += R"raw("Microfono": ")raw";
  json += String(datos[1]);
  json += R"raw(",)raw";

  json += R"raw("humedad": ")raw";
  json += String(datos[2]);
  json += R"raw(",)raw";

  json += R"raw("temperatura": ")raw";
  json += String(datos[3]);
  json += R"raw(")raw";

  json += "}";
  //Publicamos en MQTT el json
  publiSubsMQTT(json);
  //Guardamos el json en la SD
  guardarDatosJSON(json);
  return json;
}


//Configuracion de los pines de led y buzzer
void modoPinSemaforo(){
  pinMode(ledVerde, OUTPUT);
  pinMode(ledAmarillo, OUTPUT);
  pinMode(ledRojo, OUTPUT);
  pinMode(buzzer, OUTPUT);
}


//Apagar leds y buzzer
void reiniciarSemaforo(){
  digitalWrite(ledVerde, LOW);
  digitalWrite(ledAmarillo, LOW);
  digitalWrite(ledRojo, LOW);
  digitalWrite(buzzer, LOW);
}


//Encender leds y buzzer 
void activarSemaforo(float microfono){
  reiniciarSemaforo();
  float rB = 500.0; //Rango bajo de ruido
  float rIM = 2000.0; //Rango intermedio de ruido
  if(microfono <= rB) {
    digitalWrite(ledVerde, HIGH);
  }
  else if(microfono > rB && microfono <= rIM) {
    digitalWrite(ledAmarillo, HIGH);
  }
  else if(microfono > rIM) {
    digitalWrite(ledRojo, HIGH);
    digitalWrite(buzzer, HIGH);
  };
}


//Función para comprobar que la LCD funciona
void comprobarLcd(){
  lcd.init(); // Inicializamos el LCD
  lcd.backlight(); // Para poder imprimir mensajes en el LCD
}


//Función para mostrar mensajes en la LCD
void escribirLcd(float a, float b, float c, float d){
  //Orden de los sensores: Gas(a), Microfono(b), DHT11: humedad(c)-temperatura(d)
  lcd.clear();
  //------------x--y
  //Posicion de gas
  lcd.setCursor(0, 0);
  lcd.print("G");

  //Valor de gas
  lcd.setCursor(1, 0);
  lcd.print(String(a));

  //Posicion de microfono
  lcd.setCursor(8, 0);
  lcd.print("M");

  //Valor de microfono
  lcd.setCursor(9, 0);
  lcd.print(String(b));

  //Posicion de humedad
  lcd.setCursor(0, 1);
  lcd.print("H");

  //Valor de humedad
  lcd.setCursor(1, 1);
  lcd.print(String(c));

  //Posicion de temperatura
  lcd.setCursor(8, 1);
  lcd.print("T");

  //Valor de temperatura
  lcd.setCursor(9, 1);
  lcd.print(String(d));
}


//Configuracion inicial
void setup() {
  Serial.begin(115200);
  conectarWifi();
  zH.setLocation(F("America/Mexico_City"));
  conectarMQTT();
  publiSubsMQTT("ESP32 encendido");
  configurarServidor();
  comprobarSd();
  crearNombreArchivo();
  dht.begin();
  modoPinSemaforo();
  comprobarLcd();
}


//Bucle
void loop() {
  tiempoActual = millis();

  if(tiempoActual - tiempoM >= 500){
    m = analogRead(MICROFONO);

    //Encendemos el semaforo dependiendo el valor del microfono
    activarSemaforo(m);

    escribirLcd(g, m, h, t);

    tiempoM = tiempoActual;
  };

  if(tiempoActual - tiempoRD >= 2000){
    g = analogRead(MQ2);

    h = dht.readHumidity();

    t = dht.readTemperature();

    repartirDatos(g, m, h, t);

    datosEndPoint = repartirDatos(g, m, h, t);

    events();

    client.loop();

    server.handleClient();

    tiempoRD = tiempoActual;
  };
}