# e46-temp-display

[Polski ↓](#e46-temp-display-pl)


Firmware for an ESP32-based coolant temperature indicator. Part of the engineering thesis:

> **Design and implementation of an embedded coolant temperature indicator with CAN interface and BLE telemetry for Siemens MS42 ECU**
>
> *(PL: Projekt i implementacja wbudowanego wskaźnika temperatury płynu chłodzącego z interfejsem CAN i telemetrią BLE dla sterownika Siemens MS42)*

## Overview

The device listens to the BMW E46 / Siemens MS42 CAN bus (TWAI, listen-only), extracts coolant temperature from DME frame `0x329`, shows it on an I2C RGB LCD, and exposes the same value over BLE GATT for phone telemetry.

| Path | Role |
|------|------|
| `main/` | App loop: read temp → update LCD → update BLE |
| `components/can_reader/` | TWAI init, filter `0x329`, decode °C |
| `components/screen_driver/` | I2C LCD + RGB backlight |
| `components/bluetooth_broadcast/` | NimBLE GATT temp service (`0x181A` / `0x2A6E`) |

## Technologies

- **ESP-IDF** / **ESP32** / **FreeRTOS**
- **TWAI** (CAN 500 kbit/s, listen-only)
- **I2C** LCD with RGB backlight
- **NimBLE** (BLE advertising + GATT notify)
- **C** / **CMake**

## Component diagram

```mermaid
flowchart LR
  MS42["Siemens MS42\nCAN 0x329"] -->|TWAI| CAN["can_reader"]
  CAN --> MAIN["main"]
  MAIN --> LCD["screen_driver\nI2C LCD"]
  MAIN --> BLE["bluetooth_broadcast\nNimBLE GATT"]
  BLE --> PHONE["BLE client"]
```

---

# e46-temp-display (PL)

Firmware wskaźnika temperatury płynu chłodzącego na ESP32. Część pracy inżynierskiej:

> **Projekt i implementacja wbudowanego wskaźnika temperatury płynu chłodzącego z interfejsem CAN i telemetrią BLE dla sterownika Siemens MS42**
>
> *(EN: Design and implementation of an embedded coolant temperature indicator with CAN interface and BLE telemetry for Siemens MS42 ECU)*

## Przegląd

Urządzenie nasłuchuje magistrali CAN BMW E46 / Siemens MS42 (TWAI, tylko odczyt), wyciąga temperaturę chłodziwa z ramki DME `0x329`, wyświetla ją na LCD I2C z podświetleniem RGB i udostępnia tę samą wartość przez BLE GATT.

| Ścieżka | Rola |
|---------|------|
| `main/` | Pętla aplikacji: odczyt → LCD → BLE |
| `components/can_reader/` | Init TWAI, filtr `0x329`, dekodowanie °C |
| `components/screen_driver/` | LCD I2C + podświetlenie RGB |
| `components/bluetooth_broadcast/` | Serwis temperatury NimBLE GATT (`0x181A` / `0x2A6E`) |

## Technologie

- **ESP-IDF** / **ESP32** / **FreeRTOS**
- **TWAI** (CAN 500 kbit/s, tylko odczyt)
- **I2C** LCD z podświetleniem RGB
- **NimBLE** (reklama BLE + powiadomienia GATT)
- **C** / **CMake**

## Diagram komponentów

```mermaid
flowchart LR
  MS42["Siemens MS42\nCAN 0x329"] -->|TWAI| CAN["can_reader"]
  CAN --> MAIN["main"]
  MAIN --> LCD["screen_driver\nI2C LCD"]
  MAIN --> BLE["bluetooth_broadcast\nNimBLE GATT"]
  BLE --> PHONE["Klient BLE"]
```
