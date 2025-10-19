/*
  Caliper_TX_24b_ATtiny85_V01
  Carte :  ATtiny25/45/85 (No Bootloader)
  
  Pram IDE : BOD disable, clock 8mphz, Sav EEPROM, LTO enable, Millis/Micros enable, Clock 1 CPU.
  Deux transistors sont montés pour adapter les niveaux. ( BC817-40 )
  47k sur la base, emeteur à gnd.
  Le collecteur  sur  l'entrée du microcontroller.
  
  Les broches PB4(data)  pin3 (vert)  relié au fil vert
  et          PB3(clk)   pin2 (jaune) relié au fil jaune.

  Le fil jaune  (clk) est coté du rouge et le fil vert (data) est coté du noir (gnd).


  l'horloge est active sur la transistion vers le niveau bas(FALLING) et le data est valide(1) au niveau bas.


   Brochage NRF24l   TINY85
   GND        1     =   GND      =  4  = MARRON
   VCC        2     =   +3.3V    = 8   = ROUGE
   CE         3     =   +3.3V    = ORANGE  pourrait^etre mis au +3.3v
   CSN        4     =   D (A (R 10k,c 10nF),C (SCK) ), R 10k (+3.3v, C 10nF), c 10nF(R 10k, GND),
   SCK(CLK)   5     =   PB2      =  7  = VERT
   MOSI       6     =   PB1      =  6  = BLEU
   MISO       7     =   PB0      =  5  = VIOLET
   IRQ        8     =   NC      = GRIS  non connecté

  Pour générer l'impulsion pour CSN, on connecte la Broche CSN(4 NRF), avec un diode au point de raccord de R 10k et C 10 nf.
  La r 10k est connectée à +3.3v et c 10nF est connecté à GND)

 


*/

//#include <SPI.h>
#include <RF24.h>             // téléchargé avec installateur Arduino version 1.1.10 par TMRh20
#include <EnableInterrupt.h>  // EnableInterrupt@1.1.0 Mike "GreyGnome"

volatile int bit_array[50];  // Pour stocker les bits de données. bit_array[0] = data bit 1 (LSB), bit_array[23] = data bit 24 (MSB).

volatile unsigned long time_isr_in = 0;
volatile unsigned long time_isr = 500;  // Largeur en us de la largeur de la fenetre de reception des datas

volatile unsigned long time_envoi = 4000;
volatile unsigned long time_now = 0;

byte nbEnvoieMesure;          // mémorise le nombe de lecture identique
volatile byte nbEnvoiePause;  // mémorise le nombe de pause identique

float payload = 000.000;
float payloadMemo = 000.000;
bool inch = false;
bool sign = false;

const int CLOCK_PIN = 3;  //      jaune      // Connection provenant de la sortie Clock du Caliper
const int DATA_PIN = 4;   //       vert     // Connection provenant de la sortie Data du Caliper

byte nombreClk = 0;   // Comptage du nombre d'impultion Clock recu
bool report = false;  // flag packet recu

RF24 radio(9, 9);  // using pin 17 for the CE pin, and pin 5 for the CSN pin

// Let these addresses be used for the pair
//uint8_t address[][6] = { "1", "2" };
const byte address[6] = "00001";  // Set the pipe address
//bool radioNumber = 1;  // 0 uses address[0] to transmit, 1 uses address[1] to transmit


// const String SigneMoins = "MOINS ";
// const String UniteMesureInch = "Pouce ";
// const String UniteMesureMm = "Milimètre ";


// String texteDebut;
// String texteFin;


struct MessageStruct {
  float valeurCaliper;
  bool u;
  bool s;
};

MessageStruct TexteaEnvoyer;


void NbClk() {  // gestion de l'interruption sur la broche Clock
  time_isr_in = micros();
  bit_array[nombreClk] = PINB & 0x10; // pb4 = PINB & 0x10   // pb3 = PINB & 0x08
  // bit 0 = LSB ;  bit 24 = MSB ;  bit 20 = -/+ ; bit 23 = mm/inch ;
  nombreClk++;
}


void setup() {

  pinMode(CLOCK_PIN, INPUT_PULLUP);  // configuration de la broche entrée Clock
  pinMode(DATA_PIN, INPUT_PULLUP);   // configuration de la broche entrée Data

  if (!radio.begin()) {
    while (1) {}  // hold in infinite loop
  }


  radio.setPALevel(RF24_PA_LOW);  // RF24_PA_MAX is default.
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(120);
  radio.enableDynamicPayloads();
  radio.enableAckPayload();

  //radio.setPayloadSize(sizeof(payload));  // float datatype occupies 4 bytes
  //radio.setPayloadSize(32);  // float datatype occupies 4 bytes

  // set the TX address of the RX node into the TX pipe
  //radio.openWritingPipe(address[radioNumber]);  // always uses pipe 0
  radio.openWritingPipe(address);
  //radio.openWritingPipe('2');  // always uses pipe 2 fonctioonne aussi

  // set the RX address of the TX node into a RX pipe
  //radio.openReadingPipe(1, address[!radioNumber]);  // using pipe 1

  radio.stopListening();  // put radio in TX mode

  // reduction de la consommation
  ADCSRA &= ~_BV(ADEN);  // ADC OFF
  ACSR |= _BV(ACD);      //switch Analog Comparator OFF

  //************POUR TESTER LA TRANSMISSION**************************

  //delay(1000);
  //radio.write(&payload, sizeof(payload));  // transmit & save the report
  // delay(1000);
  // payload += 0.1;
  // radio.write(&payload, sizeof(payload));  // transmit & save the report
  // delay(1000);
  // memcpy(TexteaEnvoyer.debut, "Moins", 5);  // set the payload message
  //TexteaEnvoyer.valeurCaliper = millis();
  // memcpy(TexteaEnvoyer.fin, "Millimètre", 10);  // set the payload message
  // radio.writeAckPayload(1, &TexteaEnvoyer, sizeof(TexteaEnvoyer));
  //delay(1000);
  // payload += 0.1;
  // radio.write(&payload, sizeof(payload));  // transmit & save the report
  // payload = 0.00;
  //****************A RETIRER************************

  enableInterrupt(CLOCK_PIN, NbClk, FALLING);

  delay(100);

  nbEnvoieMesure = 0;

}  // setup()


void loop() {
  if ((micros() - time_isr_in) > time_isr) {  // la largeur de la fenetre data est ateinte
    if (nombreClk == 24) {                    // le nombre de clock est atteint, on considère avoir assez de données
      decode_trame();                         // fonction de décodage des données recues
      if (payload != payloadMemo) {           //|| nbEnvoie < 2) {
        nbEnvoieMesure = 0;
        envoie_valeurs();
        payloadMemo = payload;
      } else {
        if (nbEnvoieMesure < 1) {
          envoie_valeurs();
        }  // loop
      }
    }
  }
  nombreClk = 0;
  delay(100);
}



void decode_trame() {

  float value = 000.00;
  sign = false;
  inch = false;

  for (byte i = 0; i < 20; i++) {                       // Turning the value in the bit array from binary to decimal.
    value = value + (pow(2, i - 0) * !(bit_array[i]));  // Convertion des valeurs binaire en float
  }
  if (bit_array[20] == 0) sign = true;  // Bit 21 (20 dans le tableau) est le sign bit. 0 -> +, 1 => -
  if (bit_array[23] == 0) inch = true;  // Bit 24 (21 dans le tableau) est le unit bit. 0 -> mm, 1 => inch

  if (!inch) {                          // on est en milimètres

    if (!sign) {  // valeur positive
      TexteaEnvoyer.valeurCaliper = (value) / 100;
      TexteaEnvoyer.u = false;
      TexteaEnvoyer.s = false;
    } else { // valeur négative
      TexteaEnvoyer.valeurCaliper = (value) / 100;
      TexteaEnvoyer.u = false;
      TexteaEnvoyer.s = true;
    }

    payload = (value) / 100;  // L'envoie de la valeur est possible

  } else {        // on est en pouce
                  // payload = (value * sign) * 0.0127;                  // ? L'envoie de la valeur est en pause
    if (!sign) {  // valeur positive
      TexteaEnvoyer.valeurCaliper = (value) / 2000.000;
      TexteaEnvoyer.u = true;
      TexteaEnvoyer.s = false;
    } else { // valeur négative
      TexteaEnvoyer.valeurCaliper = (value) / 2000.000;
      TexteaEnvoyer.u = true;
      TexteaEnvoyer.s = true;
    }

    payload = (value) / 2000.000;
  }
}


void envoie_valeurs() {
  report = false;
  if ((millis() - time_now) > time_envoi) {
    time_now = millis();
    report = radio.write(&TexteaEnvoyer, sizeof(TexteaEnvoyer));
    if (report) {
      nbEnvoieMesure++;
    } else {
      nbEnvoieMesure--;
    }
  }
}
