/*
  CAN-bus sensor monitor (receiver)
  Arduino UNO R4 WiFi + MCP2515 CAN module

  Listens for frame ID 0x120 from the STM32 node, decodes temperature and
  humidity, detects lost frames (rolling counter) and a silent bus (timeout),
  and raises a simple alert above a temperature threshold.

  Libraries: "mcp_can" (coryjfowler)
*/

#include <SPI.h>
#include <mcp_can.h>

const uint8_t  PIN_CAN_CS   = 10;
const uint8_t  PIN_CAN_INT  = 2;
const uint32_t CAN_ID_ENV   = 0x120;
const uint32_t TIMEOUT_MS   = 3000;   // no frame for 3 s -> node offline
const float    TEMP_ALERT_C = 30.0;   // simple over-temperature alert

MCP_CAN can(PIN_CAN_CS);

uint32_t lastRx = 0;
int16_t lastCounter = -1;
uint32_t lostFrames = 0;
bool offlineReported = false;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_CAN_INT, INPUT);
  pinMode(LED_BUILTIN, OUTPUT);

  while (can.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) != CAN_OK) {
    Serial.println("MCP2515 init failed, retrying...");
    delay(500);
  }
  can.setMode(MCP_NORMAL);
  Serial.println("CAN monitor ready, waiting for ID 0x120...");
}

void loop() {
  if (!digitalRead(PIN_CAN_INT)) {          // MCP2515 pulls INT low when a frame is waiting
    unsigned long id;
    byte len;
    byte buf[8];
    can.readMsgBuf(&id, &len, buf);

    if ((id & 0x1FFFFFFF) == CAN_ID_ENV && len >= 6) {
      int16_t  t10 = (int16_t)((buf[0] << 8) | buf[1]);
      uint16_t h10 = (uint16_t)((buf[2] << 8) | buf[3]);
      uint8_t  cnt = buf[4];
      uint8_t  status = buf[5];

      if (lastCounter >= 0) {
        uint8_t expected = (uint8_t)(lastCounter + 1);
        if (cnt != expected) lostFrames += (uint8_t)(cnt - expected);
      }
      lastCounter = cnt;
      lastRx = millis();
      offlineReported = false;

      if (status != 0) {
        Serial.println("RX  node reports DHT11 read error");
      } else {
        float t = t10 / 10.0f;
        float h = h10 / 10.0f;
        Serial.print("RX  T=");
        Serial.print(t, 1);
        Serial.print(" C  H=");
        Serial.print(h, 1);
        Serial.print(" %  frame#");
        Serial.print(cnt);
        Serial.print("  lost=");
        Serial.println(lostFrames);

        digitalWrite(LED_BUILTIN, t > TEMP_ALERT_C ? HIGH : LOW);
        if (t > TEMP_ALERT_C) Serial.println("ALERT: temperature above threshold");
      }
    }
  }

  if (lastRx > 0 && millis() - lastRx > TIMEOUT_MS && !offlineReported) {
    Serial.println("WARNING: no frame from sensor node for 3 s (node offline?)");
    offlineReported = true;
  }
}
