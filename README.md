# Docs

# Tehc-Deck

## Stack:

- ESP32-S3 N16R8 dev-kit C board <-
- 1.8 inch TFT SPI displa <-
- SD Card Adapter <-
- UDA1334A I2S DAC Stereo Decoder Module <-
- Li-ion battery charger and boost converter <-
- A keyboard matrix --> BLE Keyboard
- NPN Transistor for checking Battery Voltage <-
- TTP223 Capacitive Action Button -> ???

## Features:

### Bluetooth and Wi-Fi connectivity.

#### BLE Keyboard (with I2C physical connector)

#### Wi-Fi for Internet Radio

### Sound Output

#### Hi-Fi Stereo 3.5mm Jack Audio Output

#### Internet Radio

#### MP3, WAV, FLAC player

### Tools and Productivity:

#### Reprogrammable Pin Breakout [planned]

#### Calendar [planned]

#### Journal App [planned]

# Tehc-Keyb

## A BLE Keyboard

v0.2 -> Updated version with BLE Connectivity
(v0.1 had a I2C 4 pin connector (2 for power), PCF8575 I/O expander board was used)

## Stack:

- ESP32-C3 Supermini <-
- PCF8575 I/O expander board <-
- TP4056 Charging Module (USB C) <-
- Lots and Lots of switches... 36 to be specific <-
- 1N4148 Diodes <-
- A rotary encoder (salvaged from a computer mouse) <-
- 2 * 8cm x 5cm Perf Boards <-
- Some screws. <-

## Features:

### Good connectivity

### Customisable Button mapping

### Low Latency over BLE (and ofc over I2C)

### 600 mAh battery -> around 10-14 hours of usage, 2 week idle.
