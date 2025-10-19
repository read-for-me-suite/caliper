Voici la version **complète précédente** du tutoriel, basée uniquement sur le module PyPI [`nrf24`](https://pypi.org/project/nrf24/), sans `gpiozero`, pour deux Raspberry Pi avec des modules NRF24L01+.

---

## 🔌 Connexions matérielles (SPI)

| NRF24L01+ | Raspberry Pi GPIO |
|-----------|-------------------|
| VCC       | 3.3V (⚠️ pas 5V !) |
| GND       | GND               |
| CE        | GPIO25            |
| CSN       | GPIO8 (SPI CE0)   |
| SCK       | GPIO11 (SPI SCLK) |
| MOSI      | GPIO10 (SPI MOSI) |
| MISO      | GPIO9  (SPI MISO) |

Active le SPI :

```bash
sudo raspi-config  # Interface Options > SPI
```

---

## 📦 Installation

```bash
sudo apt update
sudo apt install python3-pip python3-pigpio
pip3 install nrf24
```

Démarre le démon pigpiod :

```bash
sudo pigpiod
```

---

## 📤 Code de l'émetteur (Pi 4)

```python
__version__ = "1.0"

import time
import pigpio
from nrf24 import NRF24

# Initialisation de pigpio
pi = pigpio.pi()
if not pi.connected:
    exit()

# Configuration du module NRF24L01+
nrf = NRF24(pi, ce=25, csn=8)
nrf.set_channel(100)
nrf.set_payload_size(32)
nrf.set_address_width(5)
nrf.set_data_rate(NRF24.BR_1MBPS)
nrf.set_crc_length(NRF24.CRC_16)
nrf.set_pa_level(NRF24.PA_MIN)

# Adresses
tx_address = b"1Node"
rx_address = b"2Node"
nrf.open_writing_pipe(tx_address)
nrf.open_reading_pipe(1, rx_address)

# Envoi du message
message = "23.4|+|°C"
nrf.stop_listening()
nrf.write(message.encode('utf-8'))
print("Message envoyé :", message)

# Nettoyage
nrf.power_down()
pi.stop()
```

---

## 📥 Code du récepteur (Pi 5)

```python
__version__ = "1.0"

import time
import pigpio
from nrf24 import NRF24

# Initialisation de pigpio
pi = pigpio.pi()
if not pi.connected:
    exit()

# Configuration du module NRF24L01+
nrf = NRF24(pi, ce=25, csn=8)
nrf.set_channel(100)
nrf.set_payload_size(32)
nrf.set_address_width(5)
nrf.set_data_rate(NRF24.BR_1MBPS)
nrf.set_crc_length(NRF24.CRC_16)
nrf.set_pa_level(NRF24.PA_MIN)

# Adresses
tx_address = b"2Node"
rx_address = b"1Node"
nrf.open_writing_pipe(tx_address)
nrf.open_reading_pipe(1, rx_address)

# Réception
nrf.start_listening()
print("En attente de données...")

try:
    while True:
        if nrf.any():
            received_message = nrf.read()
            print("Message reçu :", received_message.decode('utf-8'))
        time.sleep(1)
except KeyboardInterrupt:
    pass

# Nettoyage
nrf.power_down()
pi.stop()
```

---

## ✅ Résumé

- Utilisation d’une structure ASCII `data|signe|unité`, ex. `"23.4|+|°C"`
- Compatible jusqu’à 32 octets par message
- Code simple, fonctionnel en console
- Peut être enrichi avec des formats binaires via `struct`

