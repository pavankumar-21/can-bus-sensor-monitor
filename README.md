# CAN-Bus Sensor Monitor (STM32 + MCP2515 + Arduino UNO R4)

A two-node CAN network that measures room temperature and humidity on one node and monitors them on another – the same pattern a vehicle ECU uses to share sensor data over CAN.

```mermaid
flowchart LR
  DHT[DHT11<br/>temp + humidity] --> STM[STM32<br/>sensor node]
  STM -- SPI --> M1[MCP2515<br/>CAN module]
  M1 <== "CAN bus 500 kbit/s<br/>120 Ω at each end" ==> M2[MCP2515<br/>CAN module]
  M2 -- SPI --> UNO[Arduino UNO R4 WiFi<br/>monitor node]
  UNO --> SER[Serial monitor<br/>+ alert LED]
```

## What it does

- **Sensor node (STM32):** reads the DHT11 once per second and sends one CAN frame.
- **Monitor node (UNO R4 WiFi):** decodes the frame, prints temperature and humidity, counts lost frames, warns if the sensor node goes silent for 3 s, and lights the LED above 30 °C.

## CAN frame

| Field | Bytes | Type | Scaling |
|---|---|---|---|
| ID | – | 0x120, standard 11-bit | – |
| Temperature | 0–1 | int16, big-endian | value / 10 = °C |
| Humidity | 2–3 | uint16, big-endian | value / 10 = %RH |
| Rolling counter | 4 | uint8 | 0–255, wraps |
| Status | 5 | uint8 | 0 = OK, 1 = sensor read error |

The rolling counter and status byte follow the same idea as alive counters and signal qualifiers in automotive CAN messages.

## Hardware

| Part | Sensor node | Monitor node |
|---|---|---|
| MCU | STM32 (e.g. STM32F103 "Blue Pill") | Arduino UNO R4 WiFi |
| CAN controller | MCP2515 module (8 MHz crystal) | MCP2515 module (8 MHz crystal) |
| Sensor | DHT11 | – |

**Wiring (defaults in the code):**

| Signal | STM32 | UNO R4 |
|---|---|---|
| MCP2515 CS | PA4 | D10 |
| SCK / MISO / MOSI | PA5 / PA6 / PA7 | D13 / D12 / D11 |
| MCP2515 INT | – | D2 |
| DHT11 data | PB0 | – |

Connect CAN_H to CAN_H and CAN_L to CAN_L between the two modules, and enable the 120 Ω termination jumper on both.

## Build & flash

1. Install the libraries: **mcp_can** (coryjfowler) and **DHT sensor library** (Adafruit).
2. Sensor node: install the STM32duino core, open `stm32_dht11_can_tx/`, select your board and upload.
3. Monitor node: open `uno_r4_can_rx/`, select *Arduino UNO R4 WiFi* and upload.
4. Open the UNO's Serial Monitor at 115200 baud.

Expected output:

```
RX  T=23.5 C  H=45.6 %  frame#17  lost=0
```

## Troubleshooting

- `MCP2515 init failed`: check SPI wiring and CS pin, and that the module's crystal matches `MCP_8MHZ`.
- `TX failed` on the sensor node: the bus needs at least one other node to acknowledge frames; check CAN_H/CAN_L and both termination jumpers.

## Next steps

- Add a second sensor frame and a DBC file describing the signals.
- Log frames with a USB-CAN adapter and decode them in Python (`python-can`, `cantools`).

## License

MIT
