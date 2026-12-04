#include <cassert>
#include "rule_engine.h"
#include "livestock_profile.h"

LivestockProfile getProfile(LivestockType) {
  return {20.0f, 30.0f, 70.0f, 10.0f, 1.0f};
}

int main() {
  SystemState state;
  state.mode = SystemMode::AUTO;
  state.outputs.fan = true;
  state.outputs.exhaust = true;
  state.outputs.heater = true;
  state.outputs.pump = true;
  state.outputs.feeder = true;
  state.outputs.light = true;
  state.outputs.mist = true;
  applyAutoRules(state);
  assert(!state.outputs.fan && !state.outputs.exhaust && !state.outputs.heater);
  assert(!state.outputs.pump && !state.outputs.feeder && !state.outputs.light &&
         !state.outputs.mist);

  state.sensors.airValid = true;
  state.sensors.waterLevelValid = true;
  state.sensors.co2Valid = true;
  state.sensors.nh3VoltageValid = true;
  state.sensors.h2sVoltageValid = true;
  state.sensors.temperature = 35.0f;
  state.sensors.humidity = 80.0f;
  state.sensors.waterLevel = 0.0f;
  applyAutoRules(state);
  assert(state.outputs.fan && state.outputs.exhaust && state.outputs.pump);
  assert(!state.outputs.heater && !state.outputs.feeder && state.outputs.light &&
         !state.outputs.mist);

  state.mode = SystemMode::MANUAL;
  state.outputs = OutputState{};
  state.outputs.fan = true;
  applyAutoRules(state);
  assert(state.outputs.fan);
}
