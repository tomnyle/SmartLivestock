#include <Arduino.h>
#include "pins.h"
#include "control_manager.h"

static constexpr uint8_t outputBitForShiftPosition[] = {7, 6, 5, 4, 3, 2, 1, 0};
static constexpr uint8_t inputBitForShiftPosition[] = {6, 4, 2, 0, 1, 3, 5, 7};
static uint8_t relayMask = 0;

static uint8_t shiftRegisters(uint8_t outputs) {
  uint8_t inputs = 0;

  for (uint8_t position = 0; position < 8; ++position) {
    if (digitalRead(PIN_DC812_INPUT_DATA) == LOW) {
      inputs |= static_cast<uint8_t>(1U << inputBitForShiftPosition[position]);
    }

    const uint8_t bit = outputBitForShiftPosition[position];
    digitalWrite(PIN_DC812_SHIFT_DATA, (outputs & (1U << bit)) ? LOW : HIGH);
    digitalWrite(PIN_DC812_SHIFT_CLOCK, HIGH);
    digitalWrite(PIN_DC812_SHIFT_CLOCK, LOW);
  }

  digitalWrite(PIN_DC812_SHIFT_LATCH, LOW);
  digitalWrite(PIN_DC812_SHIFT_LATCH, HIGH);
  return inputs;
}

void controlInit() {
  pinMode(PIN_DC812_OUTPUT_ENABLE, OUTPUT);
  digitalWrite(PIN_DC812_OUTPUT_ENABLE, HIGH);
  pinMode(PIN_DC812_SHIFT_CLOCK, OUTPUT);
  pinMode(PIN_DC812_SHIFT_LATCH, OUTPUT);
  pinMode(PIN_DC812_SHIFT_DATA, OUTPUT);
  pinMode(PIN_DC812_INPUT_DATA, INPUT);
  pinMode(PIN_DC812_RS485_ENABLE, OUTPUT);
  digitalWrite(PIN_DC812_RS485_ENABLE, LOW);

  digitalWrite(PIN_DC812_SHIFT_CLOCK, LOW);
  digitalWrite(PIN_DC812_SHIFT_LATCH, HIGH);
  relayMask = 0;
  shiftRegisters(relayMask);
  digitalWrite(PIN_DC812_OUTPUT_ENABLE, LOW);
}

void applyOutputs(const OutputState& out) {
  relayMask = 0;
  if (out.fan) relayMask |= 1U << 7;       // OUT1
  if (out.exhaust) relayMask |= 1U << 6;   // OUT2
  if (out.heater) relayMask |= 1U << 5;    // OUT3
  if (out.pump) relayMask |= 1U << 4;      // OUT4
  if (out.feeder) relayMask |= 1U << 3;    // OUT5
  if (out.light) relayMask |= 1U << 2;     // OUT6
  if (out.mist) relayMask |= 1U << 1;      // OUT7
  shiftRegisters(relayMask);
}

uint8_t controlReadInputs() {
  return shiftRegisters(relayMask);
}
