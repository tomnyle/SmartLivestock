#include <cassert>
#include "Arduino.h"
#include "pins.h"
#include "control_manager.h"

static uint8_t shiftedBits;
static uint8_t latchedBits;
static uint8_t latchLevel = HIGH;
static bool outputsEnabled = false;
static bool enabledWithAllRelaysOff = false;

void pinMode(uint8_t, uint8_t) {}

void digitalWrite(uint8_t pin, uint8_t value) {
  if (pin == PIN_SHIFT_LATCH) {
    if (latchLevel == LOW && value == HIGH) latchedBits = shiftedBits;
    latchLevel = value;
  }
  if (pin == PIN_SHIFT_OE && value == LOW) {
    outputsEnabled = true;
    enabledWithAllRelaysOff = latchedBits == 0xff;
  }
}

void shiftOut(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder, uint8_t value) {
  assert(dataPin == PIN_RELAY_DATA && clockPin == PIN_SHIFT_CLOCK && bitOrder == MSBFIRST);
  shiftedBits = value;
}

int main() {
  controlInit();
  assert(outputsEnabled && enabledWithAllRelaysOff);

  OutputState out;
  bool OutputState::* const relays[] = {
      &OutputState::fan, &OutputState::exhaust, &OutputState::heater,
      &OutputState::pump, &OutputState::feeder, &OutputState::light,
      &OutputState::mist};
  for (unsigned i = 0; i < 7; ++i) {
    out = OutputState{};
    out.*relays[i] = true;
    applyOutputs(out);
    assert(latchedBits == static_cast<uint8_t>(~(1U << i)));
  }

  out.fan = true;
  out.pump = true;
  applyOutputs(out);
  assert(latchedBits == static_cast<uint8_t>(~((1U << 0) | (1U << 3) | (1U << 6))));
  applyOutputs(OutputState{});
  assert(latchedBits == 0xff);
}
