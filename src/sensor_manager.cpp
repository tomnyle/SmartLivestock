#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SHT31.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <HX711.h>
#include <math.h>

#include "pins.h"
#include "sensor_manager.h"
#include "app_config.h"
#include "sensor_protocols.h"

static Adafruit_SHT31 sht31 = Adafruit_SHT31();
static OneWire oneWire(PIN_ONEWIRE);
static DallasTemperature ds18b20(&oneWire);
static HardwareSerial co2Serial(2);
static bool sht31Available = false;
static bool waterTemperatureAvailable = false;
#if HX711_ENABLED
static HX711 hx;
#endif

static bool readMhZ19b(uint16_t& ppm) {
  static const uint8_t command[9] = {0xff, 0x01, 0x86, 0, 0, 0, 0, 0, 0x79};
  while (co2Serial.available() > 0) co2Serial.read();
  co2Serial.write(command, sizeof(command));

  uint8_t response[9] = {};
  size_t received = 0;
  const unsigned long startedAt = millis();
  while (millis() - startedAt < MHZ19B_READ_TIMEOUT_MS) {
    while (co2Serial.available() > 0 && received < sizeof(response)) {
      response[received++] = static_cast<uint8_t>(co2Serial.read());
    }
    if (received == sizeof(response)) {
      return parseMhZ19bResponse(response, sizeof(response), ppm) &&
             ppm <= MHZ19B_MAX_PPM;
    }
    delay(1);
  }
  return false;
}

static bool readGasModuleVoltage(uint8_t pin,
                                 float dividerTopOhms,
                                 float dividerBottomOhms,
                                 float& moduleVoltage) {
  const float adcVoltage = analogReadMilliVolts(pin) / 1000.0f;
  const float measured = moduleVoltageFromDivider(
      adcVoltage, dividerTopOhms, dividerBottomOhms);
  if (!isfinite(measured) || measured < 0.0f ||
      measured > MQ_MODULE_MAX_VOLTAGE + 0.1f) {
    return false;
  }
  moduleVoltage = measured;
  return true;
}

void sensorInit() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  sht31Available = sht31.begin(0x44);
  ds18b20.begin();
  waterTemperatureAvailable = ds18b20.getDeviceCount() > 0;
  pinMode(PIN_WATER_LEVEL_LOW, INPUT);
  pinMode(PIN_MQ137_AO, INPUT);
  pinMode(PIN_MQ136_AO, INPUT);
  co2Serial.begin(9600, SERIAL_8N1, PIN_MHZ19B_RX, PIN_MHZ19B_TX);
  Serial.printf("[Sensor] SHT31 %s; DS18B20 %s; MH-Z19B UART2 GPIO%d/GPIO%d\n",
                sht31Available ? "ready" : "not found",
                waterTemperatureAvailable ? "ready" : "not found",
                PIN_MHZ19B_RX, PIN_MHZ19B_TX);
  Serial.println("[Sensor] MQ-137/MQ-136 need 5V supply, ADC dividers and at least 48h burn-in");
#if HX711_ENABLED
  hx.begin(PIN_HX711_DOUT, PIN_HX711_SCK);
  if (HX711_CALIBRATION_FACTOR != 0.0f && hx.wait_ready_timeout(1000)) {
    hx.set_scale(HX711_CALIBRATION_FACTOR);
    hx.tare();
  } else {
    Serial.println("[WARN] HX711 weight unavailable: set a calibrated factor and verify the load cell");
  }
#else
  Serial.println("[WARN] HX711 disabled: provide verified spare DC812 pins and a calibrated load cell");
#endif
}

void sensorRead(SensorData& data) {
  float t = sht31.readTemperature();
  float h = sht31.readHumidity();
  data.airValid = sht31Available && isfinite(t) && isfinite(h) &&
                  t >= -40.0f && t <= 125.0f && h >= 0.0f && h <= 100.0f;
  if (data.airValid) {
    data.temperature = t;
    data.humidity = h;
  }

  ds18b20.requestTemperatures();
  float waterT = ds18b20.getTempCByIndex(0);
  data.waterTemperatureValid = waterTemperatureAvailable &&
                               waterT != DEVICE_DISCONNECTED_C &&
                               isfinite(waterT) && waterT >= -55.0f && waterT <= 125.0f;
  if (data.waterTemperatureValid) data.waterTemperature = waterT;

  const bool waterLow = digitalRead(PIN_WATER_LEVEL_LOW) == WATER_LEVEL_LOW_ACTIVE_LEVEL;
  data.waterLevelValid = true;
  data.waterLevel = waterLow ? 0.0f : 100.0f;

  data.nh3VoltageValid = readGasModuleVoltage(
      PIN_MQ137_AO, MQ137_DIVIDER_TOP_OHMS, MQ137_DIVIDER_BOTTOM_OHMS,
      data.nh3Voltage);
  data.h2sVoltageValid = readGasModuleVoltage(
      PIN_MQ136_AO, MQ136_DIVIDER_TOP_OHMS, MQ136_DIVIDER_BOTTOM_OHMS,
      data.h2sVoltage);

  uint16_t co2Ppm = 0;
  data.co2Valid = readMhZ19b(co2Ppm);
  if (data.co2Valid) data.co2 = static_cast<float>(co2Ppm);

#if HX711_ENABLED
  data.feedWeightValid = HX711_CALIBRATION_FACTOR != 0.0f &&
                         hx.is_ready();
  if (data.feedWeightValid) {
    data.feedWeight = hx.get_units(5);
    data.feedWeightValid = isfinite(data.feedWeight);
  }
#endif
}
