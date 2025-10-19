# Caliper

## Introduction

Sur le pied à coulisse : Le projet que l’on a développé avec Christian un autre membre de MHK. Il correspond à la configuration disponible actuellement dans le pied à coulisse que je vous ai laissé. Il a été modifié avec une carte ATTINY sur laquelle tourne le code qui émet les données. On a ajouté une carte radio « NRF24 ». cette carte permet d’émettre des données sur une liaison sans fil de façon très simple sans avoir à apparier l’émetteur etl e recepteur d’où ce choix.

## Docs sur le module radio NRF24

Doc. utile pour le développement en Python du module reception NRF 24 sur le PI 5.

* Des notes rapides sous la forme d'un [tutorial](docs\notes_tuto_NRF_24_en_python.md)
* [datasheet du module](docs/nRF24L01_datasheet_v2.pdf)
* [doc gotronic](docs/doc_gotronic_vma322_a4v02.pdf) avec des exemples de code
* https://pypi.org/project/nrf24/
* https://github.com/bjarne-hansen/py-nrf24

## Code Arduino sur le projet ATTINY

 Structure des messages envoyés par le pied à coulisse : Le code du projet qui tourne sur l’ATTINY sur le pied à coulisse vous permettra de voir la structure des messages de mesures envoyés sur la liaison NRF24 pour vous aider à les réceptionner sur le PI 5. Le code du projet sur la partie émission de données est bien commenté.

* `projet_version_2025-04`
  * `Caliper_TX_24b_ATtiny85_V01.ino`
  * `ESPEAK_ESP32C3_v04.ino`  
  * `Passerelle_Module_Caliper_v01.ino`
