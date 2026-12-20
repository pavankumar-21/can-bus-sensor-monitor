/*
  CAN-bus sensor node (transmitter)
  STM32 (STM32duino core) + MCP2515 CAN module + DHT11

  Reads room temperature and humidity once per second and sends them
  as one CAN frame (ID 0x120, 500 kbit/s).

  Frame layout (DLC = 6, big-endian):
    byte 0-1  temperature x10 (int16, °C)   e.g. 235 = 23.5 °C
    byte 2-3  humidity    x10 (uint16, %RH) e.g. 456 = 45.6 %
    byte 4    rolling counter (0-255), lets the receiver spot lost frames
    byte 5    status: 0 = OK, 1 = DHT11 read error

  Libraries: "mcp_can" (coryjfowler), "DHT sensor library" (Adafruit)
*/

#include <SPI.h>
#include <mcp_can.h>
#include <DHT.h>

// ---- Pin configuration (STM32F103 "Blue Pill" defaults, change for your board)
const uint8_t PIN_CAN_CS  = PA4;   // MCP2515 CS  (SPI1: SCK PA5, MISO PA6, MOSI PA7)
const uint8_t PIN_DHT     = PB0;   // DHT11 data pin
const uint8_t PIN_LED     = PC13;  // on-board LED (active low)

// ---- CAN settings
const uint32_t CAN_ID_ENV    = 0x120;      // environment data frame
const uint8_t  MCP_CLOCK     = MCP_8MHZ;   // crystal on most MCP2515 modules
const uint8_t  CAN_SPEED     = CAN_500KBPS;
const uint32_t SEND_PERIOD_MS = 1000;

MCP_CAN can(PIN_CAN_CS);
DHT dht(PIN_DHT, DHT11);

uint8_t counter = 0;
uint32_t lastSend = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);
  dht.begin();

  while (can.begin(MCP_ANY, CAN_SPEED, MCP_CLOCK) != CAN_OK) {
    Serial.println("MCP2515 init failed, retrying...");
    delay(500);
  }
  can.setMode(MCP_NORMAL);
  Serial.println("CAN node ready (500 kbit/s, ID 0x120)");
}

void loop() {
  if (millis() - lastSend < SEND_PERIOD_MS) return;
  lastSend = millis();

  float t = dht.readTemperature();
  float h = dht.readHumidity();
  uint8_t status = (isnan(t) || isnan(h)) ? 1 : 0;

  int16_t  t10 = status ? 0 : (int16_t)lround(t * 10.0f);
  uint16_t h10 = status ? 0 : (uint16_t)lround(h * 10.0f);

  uint8_t data[6] = {
    (uint8_t)(t10 >> 8), (uint8_t)(t10 & 0xFF),
    (uint8_t)(h10 >> 8), (uint8_t)(h10 & 0xFF),
    counter++,
    status
  };

  byte res = can.sendMsgBuf(CAN_ID_ENV, 0, sizeof(data), data);  // 0 = standard 11-bit ID

  digitalWrite(PIN_LED, LOW);   // blink on every send attempt
  delay(20);
  digitalWrite(PIN_LED, HIGH);

  if (res == CAN_OK) {
    Serial.print("TX  T=");
    Serial.print(t10 / 10.0f, 1);
    Serial.print(" C  H=");
    Serial.print(h10 / 10.0f, 1);
    Serial.print(" %  status=");
    Serial.println(status);
  } else {
    Serial.println("TX failed (check wiring, termination and bit rate)");
  }
}
