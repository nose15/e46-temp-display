# e46-temp-display

[Polski ↓](#e46-temp-display-pl)


Firmware for an ESP32-based coolant temperature indicator. Part of the engineering thesis:

> **Design and implementation of an embedded coolant temperature indicator with CAN interface and BLE telemetry for Siemens MS42 ECU**
>
> *(PL: Projekt i implementacja wbudowanego wskaźnika temperatury płynu chłodzącego z interfejsem CAN i telemetrią BLE dla sterownika Siemens MS42)*

## Overview

The device listens to the BMW E46 / Siemens MS42 CAN bus (TWAI, listen-only), extracts coolant temperature from DME frame `0x329`, shows it on an I2C RGB LCD, and exposes the same value over BLE GATT for phone telemetry.

## Mobile app

A companion Android/iOS app acting as a BLE GATT Client is available at [github.com/nose15/e46-telemetry-app](https://github.com/nose15/e46-telemetry-app). It connects to this firmware’s temperature service and shows live coolant telemetry.

## Technologies

- **ESP-IDF** / **ESP32-S3** / **FreeRTOS**
- **TWAI** (CAN 500 kbit/s, listen-only)
- **I2C** LCD with RGB backlight
- **NimBLE** (BLE advertising + GATT notify)
- **C** / **CMake**

## Running on ESP32-S3

Requires [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/) (v5.x recommended) with the environment activated (`get_idf` / `. ./export.sh`).

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

Replace `/dev/ttyUSB0` with your serial port (e.g. `/dev/ttyACM0` on Linux, `COMx` on Windows). Quit the monitor with `Ctrl+]`.

Default GPIO used by the firmware:

| Signal | GPIO |
|--------|------|
| CAN RX | 4 |
| CAN TX | 5 |
| I2C SDA | 2 |
| I2C SCL | 1 |

CAN runs at 500 kbit/s in listen-only mode. Wire the transceiver to the vehicle’s CAN bus (MS42 / E46) accordingly.

## Components

| Path | Role |
|------|------|
| `main/` | App loop: read temp → update LCD → update BLE |
| `components/can_reader/` | TWAI init, filter `0x329`, decode °C |
| `components/screen_driver/` | I2C LCD + RGB backlight |
| `components/bluetooth_broadcast/` | NimBLE GATT temp service (`0x181A` / `0x2A6E`) |

```mermaid
flowchart LR
  MS42["Siemens MS42\nCAN 0x329"] -->|TWAI| CAN["can_reader"]
  CAN --> MAIN["main"]
  MAIN --> LCD["screen_driver\nI2C LCD"]
  MAIN --> BLE["bluetooth_broadcast\nNimBLE GATT"]
  BLE --> PHONE["BLE client\ne46-telemetry-app"]
```

---

# e46-temp-display (PL)

Firmware wskaźnika temperatury płynu chłodzącego na ESP32. Część pracy inżynierskiej:

> **Projekt i implementacja wbudowanego wskaźnika temperatury płynu chłodzącego z interfejsem CAN i telemetrią BLE dla sterownika Siemens MS42**
>
> *(EN: Design and implementation of an embedded coolant temperature indicator with CAN interface and BLE telemetry for Siemens MS42 ECU)*

## Przegląd

Urządzenie nasłuchuje magistrali CAN BMW E46 / Siemens MS42 (TWAI, tylko odczyt), wyciąga temperaturę chłodziwa z ramki DME `0x329`, wyświetla ją na LCD I2C z podświetleniem RGB i udostępnia tę samą wartość przez BLE GATT.

## Aplikacja mobilna

Aplikacja towarzysząca (klient BLE GATT) jest dostępna pod adresem [github.com/nose15/e46-telemetry-app](https://github.com/nose15/e46-telemetry-app). Łączy się z serwisem temperatury tego firmware’u i pokazuje telemetrię chłodziwa na żywo.

## Technologie

- **ESP-IDF** / **ESP32-S3** / **FreeRTOS**
- **TWAI** (CAN 500 kbit/s, tylko odczyt)
- **I2C** LCD z podświetleniem RGB
- **NimBLE** (reklama BLE + powiadomienia GATT)
- **C** / **CMake**

## Uruchomienie na ESP32-S3

Wymagane jest [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/) (zalecane v5.x) z aktywowanym środowiskiem (`get_idf` / `. ./export.sh`).

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

Zastąp `/dev/ttyUSB0` swoim portem szeregowym (np. `/dev/ttyACM0` na Linuxie, `COMx` na Windows). Monitor zamykasz przez `Ctrl+]`.

Domyślne GPIO używane przez firmware:

| Sygnał | GPIO |
|--------|------|
| CAN RX | 4 |
| CAN TX | 5 |
| I2C SDA | 2 |
| I2C SCL | 1 |

CAN działa z prędkością 500 kbit/s w trybie tylko odczyt. Podłącz transceiver do magistrali CAN pojazdu (MS42 / E46) odpowiednio.

## Komponenty

| Ścieżka | Rola |
|---------|------|
| `main/` | Pętla aplikacji: odczyt → LCD → BLE |
| `components/can_reader/` | Init TWAI, filtr `0x329`, dekodowanie °C |
| `components/screen_driver/` | LCD I2C + podświetlenie RGB |
| `components/bluetooth_broadcast/` | Serwis temperatury NimBLE GATT (`0x181A` / `0x2A6E`) |

```mermaid
flowchart LR
  MS42["Siemens MS42\nCAN 0x329"] -->|TWAI| CAN["can_reader"]
  CAN --> MAIN["main"]
  MAIN --> LCD["screen_driver\nI2C LCD"]
  MAIN --> BLE["bluetooth_broadcast\nNimBLE GATT"]
  BLE --> PHONE["Klient BLE\ne46-telemetry-app"]
```
