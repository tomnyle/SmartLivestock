#include "rule_engine.h"
#include "livestock_profile.h"

void applyAutoRules(SystemState& state) {
  if (state.mode != SystemMode::AUTO) return;
  if (!state.sensors.airValid || !state.sensors.waterLevelValid ||
      !state.sensors.co2Valid || !state.sensors.nh3VoltageValid ||
      !state.sensors.h2sVoltageValid) {
    state.outputs = OutputState{};
    return;
  }
  LivestockProfile p = getProfile(state.profile);

  state.outputs.fan = (state.sensors.temperature > p.maxTemp);
  state.outputs.exhaust = state.sensors.humidity > p.maxHumidity;
  state.outputs.heater = (state.sensors.temperature < p.minTemp);
  state.outputs.pump = (state.sensors.waterLevel < 30.0f);
  state.outputs.light = true;
  state.outputs.mist = false;
  state.outputs.feeder = false;
}
