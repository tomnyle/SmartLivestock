#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "app_config.h"
#include "mqtt_service.h"
#include "livestock_profile.h"
#include "control_manager.h"
#include "pins.h"

static WiFiClient espClient;
static PubSubClient client(espClient);
static SystemState* gState = nullptr;
static unsigned long lastReconnect = 0;

static void publishAvailability(const char* topic, bool available) {
  if (!client.publish(topic, available ? "online" : "offline", true)) {
    Serial.printf("[MQTT] Failed to publish sensor availability: %s\n", topic);
  }
}

static void publishSensorSummary(const SensorData& sensors) {
  const uint8_t availableCount =
      static_cast<uint8_t>(sensors.airValid) +
      static_cast<uint8_t>(sensors.waterTemperatureValid) +
      static_cast<uint8_t>(sensors.waterLevelValid) +
      static_cast<uint8_t>(sensors.nh3VoltageValid) +
      static_cast<uint8_t>(sensors.co2Valid) +
      static_cast<uint8_t>(sensors.h2sVoltageValid);
  const char* status = availableCount == 6 ? "online" :
                       availableCount == 0 ? "offline" : "degraded";
  if (!client.publish(MQTT_TOPIC_SENSOR_STATUS, status, true)) {
    Serial.println("[MQTT] Failed to publish overall sensor status");
  }
}

static void publishReading(const char* topic, bool valid, float value, uint8_t decimals) {
  const String payload = valid ? String(value, decimals) : String("");
  if (!client.publish(topic, payload.c_str(), true)) {
    Serial.printf("[MQTT] Failed to publish sensor reading: %s\n", topic);
  }
}

static bool handleSetBool(bool& target, String payload) {
  payload.trim();
  payload.toUpperCase();
  if (payload == "ON" || payload == "1" || payload == "TRUE") {
    target = true;
    return true;
  }
  if (payload == "OFF" || payload == "0" || payload == "FALSE") {
    target = false;
    return true;
  }
  Serial.println("[WARN] Invalid relay command; expected ON/OFF or 1/0");
  return false;
}

static void callback(char* topic, byte* payload, unsigned int length) {
  String t(topic), p;
  for (unsigned int i = 0; i < length; i++) p += (char)payload[i];

  if (!gState) return;

  if (t == MQTT_TOPIC_CMD_MODE) {
    p.toUpperCase();
    if (p == "AUTO") {
#if DC812_AUTO_ENABLED
      gState->mode = SystemMode::AUTO;
#else
      Serial.println("[WARN] AUTO disabled until DC812 sensors and safety are commissioned");
#endif
    }
    else if (p == "MANUAL") gState->mode = SystemMode::MANUAL;
    else if (p == "SAFE") {
      gState->mode = SystemMode::SAFE;
      gState->outputs = OutputState{};
      applyOutputs(gState->outputs);
    } else {
      Serial.println("[WARN] Invalid mode command");
    }
  } else if (t == MQTT_TOPIC_CMD_PROFILE) {
    gState->profile = profileFromString(p);
  } else if (gState->mode != SystemMode::MANUAL) {
    Serial.println("[WARN] Relay commands require MANUAL mode");
  } else if (t == MQTT_TOPIC_CMD_FAN) handleSetBool(gState->outputs.fan, p);
  else if (t == MQTT_TOPIC_CMD_EXHAUST) handleSetBool(gState->outputs.exhaust, p);
  else if (t == MQTT_TOPIC_CMD_HEATER) handleSetBool(gState->outputs.heater, p);
  else if (t == MQTT_TOPIC_CMD_PUMP) handleSetBool(gState->outputs.pump, p);
  else if (t == MQTT_TOPIC_CMD_FEEDER) handleSetBool(gState->outputs.feeder, p);
  else if (t == MQTT_TOPIC_CMD_LIGHT) handleSetBool(gState->outputs.light, p);
  else if (t == MQTT_TOPIC_CMD_MIST) handleSetBool(gState->outputs.mist, p);
}

void mqttInit() {
  client.setServer(MQTT_BROKER, MQTT_PORT);
  client.setCallback(callback);
}

static void subscribeTopics() {
  client.subscribe(MQTT_TOPIC_CMD_MODE);
  client.subscribe(MQTT_TOPIC_CMD_PROFILE);
  client.subscribe(MQTT_TOPIC_CMD_FAN);
  client.subscribe(MQTT_TOPIC_CMD_EXHAUST);
  client.subscribe(MQTT_TOPIC_CMD_HEATER);
  client.subscribe(MQTT_TOPIC_CMD_PUMP);
  client.subscribe(MQTT_TOPIC_CMD_FEEDER);
  client.subscribe(MQTT_TOPIC_CMD_LIGHT);
  client.subscribe(MQTT_TOPIC_CMD_MIST);
}

static void reconnectIfNeeded(SystemState& state) {
  if (client.connected()) return;
  if (millis() - lastReconnect < MQTT_RECONNECT_INTERVAL) return;
  lastReconnect = millis();

  if (client.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD, MQTT_TOPIC_STATUS, 1, true, "offline")) {
    gState = &state;
    client.publish(MQTT_TOPIC_STATUS, "online", true);
    publishReading(MQTT_TOPIC_TELEMETRY_NH3, false, 0.0f, 1);
    publishReading(MQTT_TOPIC_TELEMETRY_H2S, false, 0.0f, 1);
#if !HX711_ENABLED
    publishReading(MQTT_TOPIC_TELEMETRY_FEED_WEIGHT, false, 0.0f, 2);
#endif
    subscribeTopics();
  }
}

void mqttLoop(SystemState& state) {
  reconnectIfNeeded(state);
  if (client.connected()) client.loop();
}

bool mqttConnected() { return client.connected(); }

void mqttPublishState(const SystemState& s) {
  if (!client.connected()) return;

  publishReading(MQTT_TOPIC_TELEMETRY_TEMP, s.sensors.airValid, s.sensors.temperature, 2);
  publishReading(MQTT_TOPIC_TELEMETRY_HUMIDITY, s.sensors.airValid, s.sensors.humidity, 2);
  publishReading(MQTT_TOPIC_TELEMETRY_WATER_TEMP, s.sensors.waterTemperatureValid,
                 s.sensors.waterTemperature, 2);
  publishReading(MQTT_TOPIC_TELEMETRY_WATER_LEVEL, s.sensors.waterLevelValid,
                 s.sensors.waterLevel, 0);
  publishReading(MQTT_TOPIC_TELEMETRY_NH3_VOLTAGE, s.sensors.nh3VoltageValid,
                 s.sensors.nh3Voltage, 3);
  publishReading(MQTT_TOPIC_TELEMETRY_H2S_VOLTAGE, s.sensors.h2sVoltageValid,
                 s.sensors.h2sVoltage, 3);
  publishReading(MQTT_TOPIC_TELEMETRY_CO2, s.sensors.co2Valid, s.sensors.co2, 0);
#if HX711_ENABLED
  publishReading(MQTT_TOPIC_TELEMETRY_FEED_WEIGHT, s.sensors.feedWeightValid,
                 s.sensors.feedWeight, 2);
#endif
  publishAvailability(MQTT_TOPIC_SENSOR_AIR_STATUS, s.sensors.airValid);
  publishAvailability(MQTT_TOPIC_SENSOR_WATER_TEMP_STATUS, s.sensors.waterTemperatureValid);
  publishAvailability(MQTT_TOPIC_SENSOR_WATER_LEVEL_STATUS, s.sensors.waterLevelValid);
  publishAvailability(MQTT_TOPIC_SENSOR_NH3_STATUS,
                      s.sensors.nh3VoltageValid);
  publishAvailability(MQTT_TOPIC_SENSOR_CO2_STATUS, s.sensors.co2Valid);
  publishAvailability(MQTT_TOPIC_SENSOR_H2S_STATUS,
                      s.sensors.h2sVoltageValid);
#if HX711_ENABLED
  publishAvailability(MQTT_TOPIC_SENSOR_FEED_WEIGHT_STATUS, s.sensors.feedWeightValid);
#else
  publishAvailability(MQTT_TOPIC_SENSOR_FEED_WEIGHT_STATUS, false);
#endif
  publishSensorSummary(s.sensors);

  client.publish(MQTT_TOPIC_STATE_FAN, s.outputs.fan ? "ON":"OFF", true);
  client.publish(MQTT_TOPIC_STATE_EXHAUST, s.outputs.exhaust ? "ON":"OFF", true);
  client.publish(MQTT_TOPIC_STATE_HEATER, s.outputs.heater ? "ON":"OFF", true);
  client.publish(MQTT_TOPIC_STATE_PUMP, s.outputs.pump ? "ON":"OFF", true);
  client.publish(MQTT_TOPIC_STATE_FEEDER, s.outputs.feeder ? "ON":"OFF", true);
  client.publish(MQTT_TOPIC_STATE_LIGHT, s.outputs.light ? "ON":"OFF", true);
  client.publish(MQTT_TOPIC_STATE_MIST, s.outputs.mist ? "ON":"OFF", true);

  const char* mode = (s.mode == SystemMode::AUTO) ? "AUTO" : (s.mode == SystemMode::MANUAL ? "MANUAL" : "SAFE");
  client.publish(MQTT_TOPIC_MODE_STATE, mode, true);
  client.publish(MQTT_TOPIC_PROFILE_STATE, profileToString(s.profile), true);
}
