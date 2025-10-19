/*
 Christian le 04/11/2024 selon Yves
 Lecture de texte qui arrive sur l'uart 1
 ESPEAK_ESP32C3_v04

 Compilé avec IDE Arduino 2.3.0 pour "ESP32C3 Dev Module" Mettre Outils/Partition scheme:Huge APP

 ESP32C3 Dev Module
    - On peut faire varier le volume à l'aide d'un potentiomètre
    - On peut faire varier la vitesse d'élocution à l'aide d'un potentiomètre
    - On peut faire varier la tonalité de la voix à l'aide d'un second potentiomètre

*************************************************************************************
 NB Les assignations des broches audio se trouvent dans la lib : audio-tools/src/AudioConfig.h
 BROCHAGES :
 pin 7  <==>  LRC MAX98357A (I2S)
 pin 6  <==>  BCLK MAX98357A (I2S)
 pin 8   ==>  DIN MAX98357A (I2S)   (lib modifiée : 22 en 23 pour permettre I2C     YLC le 02/04/2024)
 pin A0   ==>  Pot. volume (analog input)
 pin A1   ==>  Pot. tonalité parole  (analog input)
 pin A3   ==>  Pot. vitesse parole  (analog input) // l'ntrée A2 ne foct pas, comme si elle était déjà affectée

**************************************************************
connexion arrivée de la carte ESP32
 pin 20 jaune RX
 pin 21 orange TX
 **************************************************************
 pour empecher les log de type "audio_object::write(22052)"
 libraries\espeak-ng\arduino\config-espk.h
 a la ligne 249 mettre define ESPEAK_LOGGING 0 // 1
*/


#include "FileSystems.h"  // https://github.com/pschatzmann/arduino-posix-fs
#include "espeak.h"       // https://github.com/pschatzmann/arduino-espeak-ng
#include "AudioTools.h"   // https://github.com/pschatzmann/arduino-audio-tools

// a utiliser si connexion du module max différente
//#define PIN_GAIN 9
//#define PIN_LCBRK 7
//#define PIN_BCLK 6
//#define PIN_DOUT 8

//#define ESPEAK_LOGGING 0

I2SStream i2s;
ESpeak espeak(i2s);

#if ARDUINO_USB_CDC_ON_BOOT
#define UART0 Serial0
#else
#define UART0 Serial
#endif

#define VOLPAR A0  // Pot. volume parole
#define TONPAR A1  // Pot. tonalité parole
#define VITPAR A3  // Pot. vitesse parole // A2 ne fonctionne pas

int volum;  // volume de la voix
int vites;  // vitesse d'élocution
int tonal;  // tonalité de la voix

int oldvolum;  // mémorisation volume de la voix
int oldvites;  // mémorisation vitesse d'élocution
int oldtonal;  // mémorisation tonalité de la voix

char numlettres[10];  // chaine à énoncer

// global variable to keep the results from onReceive()
String uart_buffer = "";
// a pause of a half second in the UART transmission is considered the end of transmission.
const uint32_t communicationTimeout_ms = 500;

// Create a mutex for the access to uart_buffer
// only one task can read/write it at a certain time
SemaphoreHandle_t uart_buffer_Mutex = NULL;

//--------------------------------------------------------------
file_systems::FileSystemMemory fsm("/mem");  // File system data in PROGMEM
const char *path = "/mem/data";
void *user_data = nullptr;
unsigned int *identifier = nullptr;
int buflength = 2500, options = 0;
unsigned int position = 0, end_position = 0, flags = espeakCHARS_AUTO;
espeak_POSITION_TYPE position_type = POS_CHARACTER;
//--------------------------------------------------------------

// UART_RX_IRQ will be executed as soon as data is received by the UART
// This is a callback function executed from a high priority
// task created when onReceive() is used
void UART0_RX_CB() {
  // take the mutex, waits forever until loop() finishes its processing
  if (xSemaphoreTake(uart_buffer_Mutex, portMAX_DELAY)) {
    uint32_t now = millis();  // tracks timeout
    while ((millis() - now) < communicationTimeout_ms) {
      if (UART0.available()) {
        uart_buffer += (char)UART0.read();
        now = millis();  // reset the timer
      }
    }
    // releases the mutex for data processing
    xSemaphoreGive(uart_buffer_Mutex);
  }
}



//--------------------------------------------------------------
void setup() {

  UART0.begin(9600);
  Serial.begin(115200);

  AudioToolsLogger.begin(Serial, AudioToolsLogLevel::Error);
  //#define ESPEAK_LOGGING 0 // cela ne sert à rien, je ne sais pas comment faire
  espeak.add("/mem/data/fr_dict", espeak_ng_data_fr_dict, espeak_ng_data_fr_dict_len);
  espeak.add("/mem/data/lang/roa/fr", espeak_ng_data_lang_roa_fr, espeak_ng_data_lang_roa_fr_len);
  espeak.add("/mem/data/voices/!v/Annie", espeak_ng_data_voices__v_Annie, espeak_ng_data_voices__v_Annie_len);
  espeak.begin();
  espeak.setVoice("fr+Annie");

  audio_info espeak_info = espeak.audioInfo();

  auto cfg = i2s.defaultConfig();                     //  CF lib : audio-tools/src/AudioConfig.h
  cfg.channels = espeak_info.channels;                // 1
  cfg.sample_rate = espeak_info.sample_rate;          // 44100
  cfg.bits_per_sample = espeak_info.bits_per_sample;  // 16

// a utiliser si connexion du module max différente
  //cfg.pin_ws    = PIN_LCBRK;                             //7; // lrck
  //cfg.pin_bck   = PIN_BCLK;                             //6; // bclk
  //cfg.pin_data  = PIN_DOUT;                            //8; // dout cote esp
  cfg.pin_data_rx = -1;  // din cote esp

  i2s.begin(cfg);


  espeak.setVolume(100);  // valeurs entre 0 et 200

  char text1[] = "En attente de lecture sur le port série.... ";
  espeak_Synth(text1, buflength, position, position_type, end_position, flags, identifier, user_data);

  // creates a mutex object to control access to uart_buffer
  uart_buffer_Mutex = xSemaphoreCreateMutex();
  if (uart_buffer_Mutex == NULL) {
    log_e("Erreur à la création du Mutex. Sketch will fail.");
    char text2[] = "Erreur à la création du Mutex. Sketch will fail.";
    espeak_Synth(text2, buflength, position, position_type, end_position, flags, identifier, user_data);
    while (true) {
      //UART0.println("Mutex error (NULL). Program halted.");
      Serial.println("Erreur Mutex, valeur NUll. Programme arrêté.");
      char text3[] = "Erreur Mutex, valeur NUll. Programme arrêté";
      espeak_Synth(text3, buflength, position, position_type, end_position, flags, identifier, user_data);
      delay(2000);
    }
  }

  UART0.onReceive(UART0_RX_CB);  // sets the callback function

  Serial.println("Envoyez les données dans l'UART0 pour activer le callback RX.");
  char text4[] = "Envoyez les données dans l'UART0 pour activer le callback RX";
  espeak_Synth(text4, buflength, position, position_type, end_position, flags, identifier, user_data);

  delay(1000);
}

uint32_t counter = 0;

//--------------------------------------------------------------
void loop() {
  volum = map(analogRead(VOLPAR), 0, 4095, 0, 200);  // lecture pot. 0
                                                     //if (volum != oldvolum) {                           // si variation pot.volume...
  espeak.setVolume(volum);                           //... changer le volume
  //  oldvolum = volum;                                // mémo de la nouvelle valeur

  tonal = map(analogRead(TONPAR), 0, 4095, 0, 100);  // lecture pot. 1
  if (tonal != oldtonal) {                           // si variation pot.tonalité...
    espeak.setPitch(tonal);                          //... changer la tonalité
    oldtonal = tonal;                                // mémo de la nouvelle valeur
  }

  vites = map(analogRead(VITPAR), 0, 4095, 80, 450);  // lecture pot. 2
  if (vites != oldvites) {                            // si variation pot.vitesse d'élocution...
    espeak.setRate(vites);                            //... changer vitese d'élocution
    oldvites = vites;                                 // mémo de la nouvelle valeur
  }



  if (uart_buffer.length() > 0) {
    // signals that the onReceive function shall not change uart_buffer while processing
    if (xSemaphoreTake(uart_buffer_Mutex, portMAX_DELAY)) {
      // process the received data from UART0 - example, just print it beside a counter

      int longueurtexte;
      longueurtexte = uart_buffer.length();

      Serial.println(uart_buffer);
      String str1 = uart_buffer;   // variable texte pour les données
      char text6[longueurtexte + 1]; // tableau de chaine

      str1.toCharArray(text6, longueurtexte + 1); //remplir le tableau

      espeak_Synth(text6, buflength, position, position_type, end_position, flags, identifier, user_data);
      uart_buffer = "";                   // reset uart_buffer for the next UART reading
      xSemaphoreGive(uart_buffer_Mutex);  // releases the mutex for more data to be received
    }
  }


  delay(1000);  // tempo pour ne pas se faire couper par énoncé du courant
}

//--------------------------------------------------------------
