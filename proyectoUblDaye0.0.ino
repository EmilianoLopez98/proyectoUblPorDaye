#include <DHT.h>
#include <SD.h>
#include <LiquidCrystal_I2C.h>
//---------------------------------------------------------------------
#define MQ2 35
#define MICROFONO 34
#define DHTPIN 2
#define DHTTYPE DHT11
#define CS_PIN 5
#define buzzer 14
#define ledVerde 27
#define ledAmarillo 26
#define ledRojo 25
//---------------------------------------------------------------------
DHT dht(DHTPIN, DHTTYPE);
File archivo;
LiquidCrystal_I2C lcd(0x27,16,2);
//---------------------------------------------------------------------
//setup
void setup() {
  Serial.begin(115200);
  comprobarSd();
  oDDSD();
  dht.begin();
  modoPinSemaforo();
  comprobarLcd();
  escribirLcd();
}
//---------------------------------------------------------------------
//Los nombres de estas variables estan pensadas como "control De Tiempo De xy"
//donde xy son las primeras dos letras del sensor, por ejemplo
//"control De Tiempo De MQ2"
//cDTDMQ
//NOTA: POR EL MOMENTO NO SE UTILIZARAN, HARAN FUNCIÓN CLAVE UNA VES ESTANDO CON
//FUNCIONALIDADES DE IOT
unsigned long cDTDMQ = 0;
unsigned long cDTDMI = 0;
unsigned long cDTDDH = 0;
//---------------------------------------------------------------------
//loop
void loop() {
  limpiarConsola();
  oDDMQ();
  oDDMI();
  oDDDH();
  listarArchivos();
  delay(2000);
}
//---------------------------------------------------------------------
//La manera de llamar las funciones es o = obtener, datos = D, de = D,
//xy = primeras dos letras del nombre del sensor (en mayúsculas),
//ejemplo "obtener datos de dht11":
//oDDDH

void oDDMQ(){
  float g = analogRead(MQ2);
  Serial.print("Gas: ");
  Serial.println(g);
}
//---------------------------------------------------------------------
void oDDMI(){
  float m = analogRead(MICROFONO);
  reiniciarSemaforo();
  activarSemaforo(m);
  Serial.print("Ruido: ");
  Serial.println(m);
}
//---------------------------------------------------------------------
void oDDDH(){
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  Serial.print("Humedad: ");
  Serial.println(h);
  Serial.print("Temperatura: ");
  Serial.println(t);
}
//---------------------------------------------------------------------
void comprobarSd(){
  if (!SD.begin(CS_PIN)) {
    Serial.println("Card initialization failed!");
    //while (true);
  };
}
//---------------------------------------------------------------------
void oDDSD(){
  Serial.println("Tarjeta SD lista.");

  // 1. Listar archivos
  listarArchivos();

  // 2. Crear o sobrescribir un archivo
  escribirArchivo("/datos.txt", "Hola, este es un mensaje nuevo.\n");

  // 3. Agregar texto a un archivo existente
  agregarArchivo("/datos.txt", "Linea agregada con append.\n");

  // 4. Leer archivo
  leerArchivo("/datos.txt");

  // 5. Borrar archivo
  borrarArchivo("/datos.txt");
}
//---------------------------------------------------------------------
// Listar archivos de la raíz
void listarArchivos() {
  File raiz = SD.open("/");
  Serial.println("Archivos en la SD:");
  
  while (true) {
    File archivo = raiz.openNextFile();
    if (!archivo) break;
    Serial.print("  ");
    Serial.print(archivo.name());
    Serial.print("\t");
    Serial.println(archivo.size());
  }
}
//---------------------------------------------------------------------
// Crear o sobrescribir archivo
void escribirArchivo(const char* ruta, const char* mensaje) {
  Serial.print("Escribiendo en "); Serial.println(ruta);

  archivo = SD.open(ruta, FILE_WRITE); // FILE_WRITE = sobrescribe

  if (!archivo) {
    Serial.println("No se pudo abrir el archivo para escritura.");
    return;
  }

  archivo.print(mensaje);
  archivo.close();
  Serial.println("Escritura completada.");
}
//---------------------------------------------------------------------
// Agregar a un archivo existente (append)
void agregarArchivo(const char* ruta, const char* mensaje) {
  Serial.print("Agregando en "); Serial.println(ruta);

  archivo = SD.open(ruta, FILE_APPEND);

  if (!archivo) {
    Serial.println("No se pudo abrir el archivo para agregar texto.");
    return;
  }

  archivo.print(mensaje);
  archivo.close();
  Serial.println("Texto agregado.");
}
//---------------------------------------------------------------------
// Leer archivo
void leerArchivo(const char* ruta) {
  Serial.print("Leyendo "); Serial.println(ruta);

  archivo = SD.open(ruta);

  if (!archivo) {
    Serial.println("No se pudo abrir el archivo para lectura.");
    return;
  }

  while (archivo.available()) {
    Serial.write(archivo.read());
  }

  archivo.close();
  Serial.println();
}
//---------------------------------------------------------------------
// Borrar archivo
void borrarArchivo(const char* ruta) {
  Serial.print("Intentando borrar "); Serial.println(ruta);

  if (SD.exists(ruta)) {
    SD.remove(ruta);
    Serial.println("Archivo borrado.");
  } else {
    Serial.println("El archivo no existe.");
  }
}
//---------------------------------------------------------------------
bool borrarCarpeta(const char* ruta) {
  File dir = SD.open(ruta);
  if (!dir) {
    Serial.println("No se pudo abrir la carpeta.");
    return false;
  }

  if (!dir.isDirectory()) {
    Serial.println("La ruta no es una carpeta.");
    return false;
  }

  File archivo;

  // Borrar contenido de la carpeta
  while ( (archivo = dir.openNextFile()) ) {
    String nombre = archivo.name();

    if (archivo.isDirectory()) {
      archivo.close();
      // Borrar subcarpeta recursivamente
      borrarCarpeta( (String(ruta) + "/" + nombre).c_str() );
    } 
    else {
      archivo.close();
      SD.remove( (String(ruta) + "/" + nombre).c_str() );
    }
  }

  dir.close();

  // Finalmente, borrar la carpeta vacía
  return SD.rmdir(ruta);
}
//---------------------------------------------------------------------
void limpiarConsola(){
  for(int i=1; i<=10; i++) {
    Serial.println("");
  };
}
//---------------------------------------------------------------------
void modoPinSemaforo(){
  pinMode(ledVerde, OUTPUT);
  pinMode(ledAmarillo, OUTPUT);
  pinMode(ledRojo, OUTPUT);
  pinMode(buzzer, OUTPUT);
}
//---------------------------------------------------------------------
void reiniciarSemaforo(){
  digitalWrite(ledVerde, LOW);
  digitalWrite(ledAmarillo, LOW);
  digitalWrite(ledRojo, LOW);
  digitalWrite(buzzer, LOW);
}
//---------------------------------------------------------------------
void activarSemaforo(float ruido){
  float rB = 500.0; //Rango bajo de ruido
  float rIM = 2000.0; //Rango intermedio de ruido
  if(ruido <= rB) {
    digitalWrite(ledVerde, HIGH);
  }
  else if(ruido > rB && ruido <= rIM) {
    digitalWrite(ledAmarillo, HIGH);
  }
  else if(ruido > rIM) {
    digitalWrite(ledRojo, HIGH);
    digitalWrite(buzzer, HIGH);
  };
}
//---------------------------------------------------------------------
void comprobarLcd(){
  lcd.init(); // Inicializamos el LCD
  lcd.backlight(); // Para poder imprimir mensajes en el LCD
}
//---------------------------------------------------------------------
void escribirLcd(){
  lcd.setCursor(0, 0);
  lcd.print("--PROYECTO UBL--");
  lcd.setCursor(0, 1);
  lcd.print("----------------");
}