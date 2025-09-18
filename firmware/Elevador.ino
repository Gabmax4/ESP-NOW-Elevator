// Elevador Ave 

#include <ESP8266WiFi.h>
extern "C" {
#include <espnow.h>
}
//***ESTRUCTURA DE LOS DATOS TRANSMITIDOS MAESTRO/ESCLAVO***//
//Se de establecer IGUAL en el par maestro
struct ESTRUCTURA_DATOS {
uint16_t variable = 0;
uint32_t tiempo = 0;
};


unsigned long previousMillis = 0;
const long interval = 3000;
unsigned long currentMillis = millis();// tiempo

void setup() {

//***INICIALIZACIÓN DEL PUERTO SERIE***//
Serial.begin(115200); Serial.println();
//***INICIALIZACIÓN DEL PROTOCOLO ESP-NOW***//
if (esp_now_init()!=0) {
Serial.println("Protocolo ESP-NOW no inicializado...");
ESP.restart();
delay(1);
}
//***DATOS DE LAS MAC (Access Point y Station) del ESP***//
Serial.print("AP MAC: "); Serial.println(WiFi.softAPmacAddress());
Serial.print("STA MAC: "); Serial.println(WiFi.macAddress());
//***DECLARACIÓN DEL PAPEL DEL DISPOSITIVO ESP EN LA COMUNICACIÓN***//
//0=OCIOSO, 1=MAESTRO, 2=ESCLAVO y 3=MAESTRO+ESCLAVO
esp_now_set_self_role(2);
//***DECLARACIÓN del PinLED como SALIDA***//

pinMode(D2, OUTPUT); //LED VERDE INDICATIVO ENCENDIDO
pinMode(D3, OUTPUT); //LED ROJO BAJADA
pinMode(D4, OUTPUT); //LED VERDE SUBIDA
pinMode(D6, OUTPUT); //SUBIDA
pinMode(D7, OUTPUT); //BAJADA

digitalWrite(D2, HIGH);

}
void loop() {
currentMillis = millis();// tiempo
Serial.println(currentMillis);
//Metodo de seguridad
if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
      digitalWrite(D6, LOW);
      digitalWrite(D7, LOW);
      digitalWrite(D3, LOW);
      digitalWrite(D4, LOW);
   Serial.println("EL ROJO ES PUTO");
    
}

//***RECEPCIÓN DE LA COMUNICACIÓN ESP-NOW***//
esp_now_register_recv_cb([](uint8_t *mac, uint8_t *data, uint8_t len) {
char MACmaestro[6];
sprintf(MACmaestro, "%02X:%02X:%02X:%02X:%02X:%02X",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
Serial.print("Recepcion desde ESP MAC: "); Serial.print(MACmaestro);
ESTRUCTURA_DATOS ED;
memcpy(&ED, data, sizeof(ED));
Serial.print(". Dato potenciometro: "); Serial.print(ED.variable);
Serial.print(". Dato tiempo: "); Serial.println(ED.tiempo);

if (ED.variable == 1){
    digitalWrite(D6, HIGH);
    digitalWrite(D3, HIGH);
    previousMillis = currentMillis;
  }
  else if(ED.variable == 2){
      digitalWrite(D6, HIGH);
      delay(250);
      digitalWrite(D7, HIGH);
      digitalWrite(D3, LOW);
      digitalWrite(D4, HIGH);
      previousMillis = currentMillis;
    }
    else {
      digitalWrite(D6, LOW);
      digitalWrite(D7, LOW);
      digitalWrite(D3, LOW);
      digitalWrite(D4, LOW);
      }



});
}
