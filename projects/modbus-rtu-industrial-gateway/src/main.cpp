#include <Arduino.h>
#include "modbus_rtu.h"

#ifndef MODBUS_UNIT_ID
#define MODBUS_UNIT_ID 1
#endif
#ifndef MODBUS_BAUD_RATE
#define MODBUS_BAUD_RATE 9600
#endif
#ifndef MODBUS_RX_PIN
#define MODBUS_RX_PIN 16
#endif
#ifndef MODBUS_TX_PIN
#define MODBUS_TX_PIN 17
#endif
#ifndef MODBUS_DE_RE_PIN
#define MODBUS_DE_RE_PIN 4
#endif

static const uint32_t kFrameSilenceUs = 4000;  // Conservative gap for 9600 8N1.
static const size_t kBufferSize = 256;

HardwareSerial& modbusSerial = Serial2;
modbus::RegisterBank registerBank;
uint8_t requestBuffer[kBufferSize];
uint8_t responseBuffer[kBufferSize];
size_t requestLength = 0;
uint32_t lastByteUs = 0;
uint32_t lastSensorUpdateMs = 0;

void updateDemoInputs() {
  // Placeholder telemetry makes the register map demonstrable before sensor
  // hardware is integrated. Replace with real, validated sensor measurements.
  const uint32_t seconds = millis() / 1000UL;
  const int16_t temperatureCenti = static_cast<int16_t>(
      2250 + ((seconds % 20) < 10 ? seconds % 10 : 10 - seconds % 10) * 5);
  const uint16_t humidityCenti = static_cast<uint16_t>(5000 + (seconds % 15) * 20);
  registerBank.setInput(0, static_cast<uint16_t>(temperatureCenti));
  registerBank.setInput(1, humidityCenti);
  registerBank.setInput(2, 1200);  // 12.00 V demo value.
  registerBank.setInput(3, 350);   // 350 mA demo value.
}

void sendResponse(const uint8_t* data, size_t length) {
  if (length == 0) return;
  digitalWrite(MODBUS_DE_RE_PIN, HIGH);
  delayMicroseconds(100);
  modbusSerial.write(data, length);
  modbusSerial.flush();
  delayMicroseconds(100);
  digitalWrite(MODBUS_DE_RE_PIN, LOW);
}

void processFrame() {
  if (requestLength == 0) return;
  const size_t responseLength = modbus::processRequest(
      requestBuffer, requestLength, MODBUS_UNIT_ID, registerBank,
      responseBuffer, sizeof(responseBuffer));
  sendResponse(responseBuffer, responseLength);
  requestLength = 0;
}

void setup() {
  Serial.begin(115200);
  pinMode(MODBUS_DE_RE_PIN, OUTPUT);
  digitalWrite(MODBUS_DE_RE_PIN, LOW);
  modbusSerial.begin(MODBUS_BAUD_RATE, SERIAL_8N1,
                     MODBUS_RX_PIN, MODBUS_TX_PIN);
  updateDemoInputs();
  lastSensorUpdateMs = millis();
  Serial.println("Modbus RTU gateway ready (demo register values).");
}

void loop() {
  const uint32_t nowUs = micros();
  while (modbusSerial.available()) {
    const int incoming = modbusSerial.read();
    if (incoming < 0) break;
    if (requestLength < sizeof(requestBuffer)) {
      requestBuffer[requestLength++] = static_cast<uint8_t>(incoming);
    } else {
      requestLength = 0;  // Discard oversized frame.
    }
    lastByteUs = micros();
  }

  if (requestLength > 0 &&
      static_cast<uint32_t>(micros() - lastByteUs) >= kFrameSilenceUs) {
    processFrame();
  }

  if (millis() - lastSensorUpdateMs >= 1000UL) {
    lastSensorUpdateMs = millis();
    updateDemoInputs();
  }
  (void)nowUs;
  delay(1);
}
