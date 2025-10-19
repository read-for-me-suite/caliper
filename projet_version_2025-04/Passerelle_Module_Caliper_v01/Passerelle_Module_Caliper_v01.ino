/*
  Caliper_RX_24b_ESP32_Dev_Module_v04
  reception des mesures 
  Carte :  ESP32 Dev Module 

*************************************************************
  Brochage    NRF24L01       ESP32 DevKitC V4
  GND           1     =     GND   MARRON
  VCC           2     =     3V3   ROUGE
  CE            3     =     22    ORANGE
  CSN           4     =     5     JAUNE
  SCK           5     =     18    VERT
  MOSI          6     =     23    BLEU
  MISO          7     =     19    VIOLET
  IRQ           8     =     Pas branché  GRIS

  sur la carte ESP32 DevKitC V4 avec le connecteur 11 points
  1 rouge     = +3.3v
  2 marron    = gnd
  3 bleu      = 23  MOSI
  4 orange    = 22 CE
  5 nc  
  6 nc 
  7 nc 
  8 nc 
  9 violet    = 19 MISO
  10 vert     = 18 SCK
  11 jaune    = 5 CSN (SS)
*****************************************************
  Voyant bleu connecté SUR LA SORTIE 2
****************************************************
  Vers la carte ESPEAK
  ESP32 DevKitC V4              ESPEAK

  1 jaune   = 17 TX             2 jaune  = 20 RX
  2 orange  = 16 RX             1 orange = 21 TX
****************************************************

*/


#include <SPI.h>
#include <RF24.h>      // téléchargé avec installateur Arduino version 1.1.10 par TMRh20
#include <nRF24L01.h>  // https://nrf24.github.io/RF24/
#include <printf.h>    // contenue dans le package Rf24


RF24 radio(22, 5);  //CE CSN

const int receptionLed = 2;

//const uint8_t address[][6] = { "1", "2" };
byte address[6] = "00001";  // Set the pipe address

bool modeRX = true;

float payload = 0.0;

unsigned long start_timer;
unsigned long end_timer;
bool radioNumber = 0;

struct MessageStruct {
  float valeurCaliper = 145.999;
  bool u;
  bool s;
};

MessageStruct TexteRecu;

char numlettres[10];

void setup() {
  pinMode(receptionLed, OUTPUT);
  digitalWrite(receptionLed, HIGH);
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  delay(2000);
  // initialize the transceiver on the SPI bus
  if (!radio.begin()) {
    Serial.println(F("Le module NRF24L+ ne répond pas!!"));
    while (1) {}  // hold in infinite loop
  }

  Serial.println(F("*** Recepteur ***"));

  Serial.print(F("radioNumber = "));
  Serial.println((int)radioNumber);


  radio.setPALevel(RF24_PA_LOW);  // RF24_PA_MAX is default.
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(120);
  radio.enableDynamicPayloads();  // ACK payloads are dynamically sized
  radio.enableAckPayload();
  // save on transmission time by setting the radio to only transmit the
  // number of bytes we need to transmit a float
  //radio.setPayloadSize(sizeof(payload));  // float datatype occupies 4 bytes
  //radio.setAutoAck(false);

  // set the TX address of the RX node into the TX pipe
  //radio.openWritingPipe(address[radioNumber]);  // always uses pipe 0

  // set the RX address of the TX node into a RX pipe
  //radio.openReadingPipe(1, address[!radioNumber]);  // using pipe 1
  radio.openReadingPipe(1, address);
  radio.startListening();  // put radio in RX mode

  // For debugging info
  printf_begin();              // needed only once for printing details
  radio.printDetails();        // (smaller) function that prints raw register values
  radio.printPrettyDetails();  // (larger) function that prints human readable data
  Serial2.println("bonjour");
  digitalWrite(receptionLed, LOW);

}  // setup


int recvData() {
  if (radio.available()) {
    return 1;
  }
  return 0;
}


void loop() {
  uint8_t pipe;
  if (recvData()) {  // is there a payload? get the pipe number that recieved it
    digitalWrite(receptionLed, HIGH);
    delay(200);
    MessageStruct TexteRecu;
    radio.read(&TexteRecu, sizeof(TexteRecu));

    Serial.print(F(" Received "));
    Serial.print(radio.getDynamicPayloadSize());  // print incoming payload size
    Serial.print(F(" bytes on pipe "));
    Serial.print(pipe);  // print pipe number that received the ACK


    if (TexteRecu.u) {
      if (TexteRecu.s) {
        Serial.print(" ; Moins ");                  // print incoming message
        Serial.print(TexteRecu.valeurCaliper, 4);   // print incomin
        Serial.println(" Pouce");                   // print incoming message

        Serial2.print("Moins ");                    // envoie vers synthèse
        Serial2.print(TexteRecu.valeurCaliper, 4);  // envoie vers en pouce
        Serial2.print("Pouce");                     // envoie vers synthèse
      } else {
        Serial.print(" ; Plus ");                     // print incoming message
        Serial.print(TexteRecu.valeurCaliper, 4);  // print incomin
        Serial.println(" Pouce");  // print incoming message

        //Serial2.print("Plus ");             // envoie vers synthèse
        Serial2.print(TexteRecu.valeurCaliper, 4);  // envoie vers en pouce
        Serial2.print("Pouce");                     // envoie vers synthèse
      }

    } else {
      if (TexteRecu.s) {
        Serial.print(" ; Moins ");                     // print incoming message
        Serial.print(TexteRecu.valeurCaliper, 2);  // print incomin
        Serial.println(" Milimètre");  // print incoming message

        Serial2.print("Moins ");                    // envoie vers synthèse
        Serial2.print(TexteRecu.valeurCaliper, 2);  // envoie vers synthèse
        Serial2.print("Milimètre");                 // envoie vers synthèse
      } else {

        Serial.print(" ; Plus ");                     // print incoming message
        Serial.print(TexteRecu.valeurCaliper, 2);  // print incomin
        Serial.println(" Milimètre");  // print incoming message

        //Serial2.print("Plus ");             // envoie vers synthèse
        Serial2.print(TexteRecu.valeurCaliper, 2);  // envoie vers synthèse
        Serial2.print("Milimètre");                 // envoie vers synthèse
      }
    }

    Serial.println();
    delay(100);
  }

  digitalWrite(receptionLed, LOW);
}  // loop
