#include <OneWire.h>                
#include <DallasTemperature.h>
#include <SD.h>
#include <Wire.h>
#include <RTClib.h>
#include <avr/wdt.h>
#include <SoftwareSerial.h>
#include <EEPROM.h>


SoftwareSerial CEVE_BT(0,1);

//PINES DIGITALES
//*********MEDICION****************
// Define to which pin of the Arduino the 1-Wire bus is connected:
/////*******NOTA*******/////
/////*******NO se puede usar el pin digital 10 para el sensor DS18B20 con protocolo onw_wire, si es que se utiliza el bus SPI*******/////
/////*******En este caso el bus SPI es utilizado por la targeta de memoria*******/////
#define ONE_WIRE_BUS 8 

// Create a new instance of the oneWire class to communicate with any OneWire device:
OneWire oneWire(ONE_WIRE_BUS);

// Pass the oneWire reference to DallasTemperature library:
DallasTemperature sensors(&oneWire);

#define NUM_SENSORS 21              // the number of DS18B20 sensors on the 1-Wire bus.

//*********COMUNICACIONES****************
File logFile; //archivo donde grabar el log

int ledpin = 6;       //Pin digital de comunicaciones Verde
int ledblue = 7;       //Pin digital de comunicaciones Azul
int tecla = 9;       //Pin digital de comunicaciones tecla-switch


//*********CONTROL****************
RTC_DS3231 rtc; //control del tiempo 

//*********PIN DEL PUERTO SPI TARJETA de memoria SD****************
const int chipSelect = 10;

//*********COMUNICACIONES****************
//PINES ANALOGICOS


//VARIABLES
float temp2[NUM_SENSORS]; //Declaramos la variable Temperatura, de los sensores DS18B20
float tmedia2; //Variable para calcular media

// Escritura periódica para cambiar el tiempo de escritura
unsigned long ultimoRegistro = 0;
unsigned long intervaloMinutos = 1;

int val = 0;      // variable to store the digital read value tecla

//Direcciones de los sensores DS18B20
//DeviceAddress 
const DeviceAddress sensor_address[NUM_SENSORS] = {
{0x28, 0xA0, 0xDE, 0x46, 0xD4, 0xB8, 0x69, 0x5D}, // sensor2 (Bolson EMA)
{0x28, 0xDE, 0xA6, 0x46, 0xD4, 0x95, 0x71, 0x92},
{0x28, 0xD6, 0xD0, 0x46, 0xD4, 0x4F, 0x6A, 0xC0},
{0x28, 0x2E, 0x74, 0x46, 0xD4, 0xBC, 0x03, 0x0A},
{0x28, 0x89, 0x56, 0x46, 0xD4, 0xBE, 0x48, 0x5F},
{0x28, 0xEF, 0x15, 0x46, 0xD4, 0xA9, 0x0A, 0xF1},
{0x28, 0x80, 0x56, 0x46, 0xD4, 0x00, 0x2F, 0xF1},
{0x28, 0xCF, 0x3E, 0x46, 0xD4, 0x72, 0x2C, 0x4A},
{0x28, 0xFF, 0x8E, 0x46, 0xD4, 0xE2, 0x43, 0x0F},
{0x28, 0x3F, 0xD5, 0x46, 0xD4, 0x27, 0x6D, 0x02},
{0x28, 0x31, 0xCA, 0x46, 0xD4, 0x60, 0x37, 0x52},
{0x28, 0x53, 0x41, 0x46, 0xD4, 0x0A, 0x48, 0x40},
{0x28, 0x54, 0xFA, 0x46, 0xD4, 0x1D, 0x27, 0x5C},
{0x28, 0x26, 0xA8, 0x46, 0xD4, 0x2F, 0x3F, 0x5F},
{0x28, 0x4F, 0x08, 0x46, 0xD4, 0x07, 0x6E, 0x0B},
{0x28, 0x40, 0xDB, 0x46, 0xD4, 0xA9, 0x15, 0xD5},
{0x28, 0x72, 0xD6, 0x46, 0xD4, 0x15, 0x06, 0x8A},
{0x28, 0xA4, 0x22, 0x46, 0xD4, 0xEF, 0x60, 0x83},
{0x28, 0xAE, 0xAF, 0x46, 0xD4, 0x32, 0x6F, 0xFB},
{0x28, 0xBC, 0xCD, 0x46, 0xD4, 0xEC, 0x5E, 0x38},
{0x28, 0x69, 0x14, 0x46, 0xD4, 0x64, 0x60, 0x42}, //sensor22 (Bolson EMA)
};

//DeviceAddress 
int offset[NUM_SENSORS] = {
360, 305, 451, 292, 174, 612, 422, 247, 488, 243, 447, 413, 147, 251, 183, 667, 423, 289, 458, 073, 399};

void setup(){
  wdt_disable();
   
   pinMode(ledpin, OUTPUT);    // sets the digital pin 6 as output
   pinMode(ledblue, OUTPUT);    // sets the digital pin 7 as output
   pinMode(tecla, INPUT);    // sets the digital pin 7 as output
   pinMode(10, OUTPUT); digitalWrite(10, HIGH);

//1er destello
  for (int i = 0; i <= 10; i++) {
  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(100);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  delay(100);                       // wait for a second
  }


//inicializacion del modulo RTC de control del tiempo
  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  rtc.begin();
  delay(2000);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  delay(2000);                       // wait for a second
  
//inicializacion de los sensores de temperatur DS18B20
  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  sensors.begin();
  delay(2000);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  delay(2000);                       // wait for a second

// Serial.begin(9600);
 CEVE_BT.begin(38400);
//inicializacion de la tarjeta de memoria

  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(2000);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  delay(2000);                       // wait for a second

  if (!SD.begin(chipSelect))
  {
  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(60000);                       // wait for one minute
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  return;
  }
  
  //2do destello
  //parpadeo del led
  for (int i = 0; i <= 10; i++) {
  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(100);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  delay(100);                       // wait for a second
  }
    
 //   Serial.println("#inicio OK");

///************ESCRITURA EN LA TARJETA DE MEMORIA************///           
logFile = SD.open("datalog.csv", FILE_WRITE);
   if (logFile) {
    logFile.println("#reiniciando");
    logFile.print("date");
   // Serial.println("#reiniciando");
   // Serial.print("date");

  for (int k = 2; k < NUM_SENSORS+2; k++) {
    delay(100);

   logFile.print(",");
   logFile.print("T");
   logFile.print(k);
   //Serial.print(",");
   //Serial.print("T");
   //Serial.print(k);

 }
  logFile.println();
  //Serial.println();

  logFile.close();
  
  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(1000);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW

  }
  else {
    digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(100);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  }

// Leer intervalo desde EEPROM
 
// EEPROM.update(0, intervaloMinutos); // guarda el intervalo en un solo byte

 intervaloMinutos = EEPROM.read(0);
 if (intervaloMinutos == 0) intervaloMinutos = 1; // valor por defecto
 
  delay(4000);                       // wait for 4 second
    wdt_enable(WDTO_8S);
}
//FIN DEL SETUP

void logValue(DateTime date)
{
   logFile.print(date.year(), DEC);
   logFile.print('-');
   logFile.print(date.month(), DEC);
   logFile.print('-');
   logFile.print(date.day(), DEC);
   logFile.print(' ');
   logFile.print(date.hour(), DEC);
   logFile.print(':');
   logFile.print(date.minute(), DEC);
   logFile.print(':');
   logFile.print(date.second(), DEC);

   //Serial.print(date.year(), DEC);
   //Serial.print('-');
   //Serial.print(date.month(), DEC);
   //Serial.print('-');
   //Serial.print(date.day(), DEC);
   //Serial.print(' ');
   //Serial.print(date.hour(), DEC);
   //Serial.print(':');
   //Serial.print(date.minute(), DEC);
   //Serial.print(':');
   //Serial.print(date.second(), DEC);
   
}

void loop(){
   wdt_reset();
val = digitalRead(tecla);   // read the input pin
//INGRESO A MODO PROGRAMACION
if (val == HIGH){
  digitalWrite(ledblue, HIGH);   // turn the LED on (HIGH is the voltage level)
  wdt_disable();
  CEVE_BT.println(F("Listo para trasnferir. Enviar GET."));
  CEVE_BT.println(F("Para borrar el registro. Enviar DEL."));
  CEVE_BT.println(F("Para fijar el tiempo de muestreo. Enviar SET."));

// Leer datos desde el telefono
    while (true) {
  if (CEVE_BT.available()) {
    String comando = CEVE_BT.readStringUntil('\n');
    comando.trim();
    
    //envio de comando para descargar el archivo GET 
    if (comando.equalsIgnoreCase("GET")) {
      enviarArchivo();
          CEVE_BT.println("Archivo eviado correctamente");
          CEVE_BT.println("Reiniciando");
          wdt_enable(WDTO_15MS);
          while (true) { }       // se reinicia
    } 
    
    //envio de comando para borrar DELETE 
    if (comando.equalsIgnoreCase("DEL")) {
      borrarArchivo();
          CEVE_BT.println("Reiniciando");
          wdt_enable(WDTO_15MS);
          while (true) { }       // se reinicia  
    } 
      
      //envio de comando para cambiar el tiempo de medicion
    if (comando.equalsIgnoreCase("SET")) {
      cambiarIntervalo();
          CEVE_BT.println("Reiniciando");
          wdt_enable(WDTO_15MS);
          while (true) { }       // se reinicia  
    } 
  }
 }
}
 digitalWrite(ledblue, LOW);   // turn the LED on (LOW is the voltage level)
  
  unsigned long ahora = millis();  
  unsigned long tiempo_pasado = ahora - ultimoRegistro;  

  
  if (tiempo_pasado >= intervaloMinutos * 60000UL) {
     wdt_reset();
///************ESCRITURA EN LA TARJETA DE MEMORIA************///           
  delay(1000);
 // Abrir archivo y escribir valor
logFile = SD.open("datalog.csv", FILE_WRITE);
   if (logFile) {
      DateTime now = rtc.now();
      logValue(now);
      logFile.close();

  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(1000);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
}
  else {
    digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
    digitalWrite(ledblue, HIGH);   // turn the LED on (LOW is the voltage level)
delay(60000);                       // wait for one minute
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  }

      //3er destello
     //parpadeo del led
  for (int i = 0; i <= 10; i++) {
  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(100);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  delay(100);                       // wait for a second
  }

//**if (c > 10){                

  delay(2000);
  wdt_reset();
  
// Send the command for all devices on the bus to perform a temperature conversion:
  sensors.requestTemperatures();

  for (int k = 0; k < NUM_SENSORS; k++) {
    delay(500);
   temp2[k] = sensors.getTempC(sensor_address[k]);
   temp2[k] = temp2[k] + (0.001* offset[k]);
 
///************ESCRITURA EN LA TARJETA DE MEMORIA************///           
//*  delay(1000);
 // Abrir archivo y escribir valor
logFile = SD.open("datalog.csv", FILE_WRITE);
   if (logFile) {
 //     DateTime now = rtc.now();
   logFile.print(",");
   logFile.print(temp2[k]);
   
   //Serial.print(",");
   //Serial.print(temp2[k]);
   logFile.close();

  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(1000);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
 wdt_reset();
  }
  else {
    digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(60000);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
 }
}
//**}
      
///************ESCRITURA EN LA TARJETA DE MEMORIA************///           
  delay(1000);
 // Abrir archivo y escribir valor
logFile = SD.open("datalog.csv", FILE_WRITE);
   if (logFile) {
   logFile.println();
   //Serial.println();
   logFile.close();

  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(1000);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW

  }
  else {
    digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(60000);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  }

 //  Serial.println();

      //4to destello
     //parpadeo del led
  for (int i = 0; i <= 10; i++) {
  digitalWrite(ledpin, HIGH);   // turn the LED on (HIGH is the voltage level)
  delay(100);                       // wait for a second
  digitalWrite(ledpin, LOW);    // turn the LED off by making the voltage LOW
  delay(100);                       // wait for a second
  }
      
      ultimoRegistro = ahora;
  }
}

void enviarArchivo() {
  File archivo = SD.open("datalog.csv");
  if (!archivo) {
    CEVE_BT.println(F("ERROR: No se pudo abrir archivo"));
    return;
  }
  
  char buffer[64];
  CEVE_BT.println(F("=== INICIO ARCHIVO ==="));
  while (archivo.available()) {
    int n = archivo.readBytes(buffer, sizeof(buffer));
    CEVE_BT.write((uint8_t*)buffer, n);
    delay(10); // pequeño respiro para el HC-05
    //CEVE_BT.write(archivo.read()); // envía byte a byte para ahorrar RAM
  }
  archivo.close();
  CEVE_BT.println(F("=== FIN ARCHIVO ==="));
}

void borrarArchivo(){
    if (SD.exists("datalog.csv")) {
      SD.remove("datalog.csv");
      CEVE_BT.print("Archivo borrado");
    } else {
    CEVE_BT.print("No existe el archivo");
  }
}


void cambiarIntervalo() {
    CEVE_BT.print("Intervalo actual ");
    CEVE_BT.print(intervaloMinutos);
    CEVE_BT.println(" minutos");
   
    CEVE_BT.println("Ingrese el intervalo (minutos): 1, 5, 10, 15, 30, 60");

  char buffer[4]; // suficiente para 2 dígitos + terminador
  byte idx = 0;

  // Espera a que el usuario ingrese el valor
  while (true) {
 
    if (CEVE_BT.available()) {
      char c = CEVE_BT.read();

      if (c == '\n' || c == '\r') { // fin de entrada
        buffer[idx] = 0;
        break;
      } else if (idx < sizeof(buffer) - 1) {
        buffer[idx++] = c;
      }
    }
  }

  // Convertir a número
  int minutos = atoi(buffer);

  // Validar solo valores permitidos
  if (minutos == 1 || minutos == 5 || minutos == 10 || minutos == 15 || minutos == 30 || minutos == 60) {
    intervaloMinutos = minutos;
    
    EEPROM.update(0, intervaloMinutos); // guarda el intervalo en un solo byte
  
    CEVE_BT.print("Intervalo cambiado a ");
    CEVE_BT.print(intervaloMinutos);
    CEVE_BT.println(" minutos");
  } else {
    CEVE_BT.println("Valor invalido. Solo 1,5,10,15,30,60 permitidos");
  }
}