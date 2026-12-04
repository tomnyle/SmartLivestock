#include <Arduino.h>
#include "pins.h"
#include "control_manager.h"

static void writeRelayMask(uint8_t activeMask) {
  digitalWrite(PIN_SHIFT_LATCH, LOW);
  shiftOut(PIN_RELAY_DATA, PIN_SHIFT_CLOCK, MSBFIRST, static_cast<uint8_t>(~activeMask));
  digitalWrite(PIN_SHIFT_LATCH, HIGH);
}

void controlInit() {
  digitalWrite(PIN_SHIFT_OE, HIGH);
  pinMode(PIN_SHIFT_OE, OUTPUT);
  pinMode(PIN_SHIFT_LATCH, OUTPUT);
  pinMode(PIN_SHIFT_CLOCK, OUTPUT);
  pinMode(PIN_RELAY_DATA, OUTPUT);
  pinMode(PIN_INPUT_DATA, INPUT);
  digitalWrite(PIN_SHIFT_LATCH, HIGH);
  digitalWrite(PIN_SHIFT_CLOCK, LOW);
  writeRelayMask(0);
  digitalWrite(PIN_SHIFT_OE, LOW);
}

void applyOutputs(const OutputState& out) {
  uint8_t mask = 0;
  if (out.fan) mask |= 1U << RELAY_FAN;
  if (out.exhaust) mask |= 1U << RELAY_EXHAUST;
  if (out.heater) mask |= 1U << RELAY_HEATER;
  if (out.pump) mask |= 1U << RELAY_PUMP;
  if (out.feeder) mask |= 1U << RELAY_FEEDER;
  if (out.light) mask |= 1U << RELAY_LIGHT;
  if (out.mist) mask |= 1U << RELAY_MIST;
  writeRelayMask(mask);
}
