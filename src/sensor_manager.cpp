#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SHT31.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#include "pins.h"

#if ENABLE_HX711
#include <HX711.h>
#endif

#include "sensor_manager.h"
#include "control_manager.h"

static Adafruit_SHT31 sht31 = Adafruit_SHT31();
static OneWire oneWire(PIN_ONEWIRE);
static DallasTemperature ds18b20(&oneWire);
static bool sht31Available = false;
#if ENABLE_HX711
static HX711 hx;
#endif

void sensorInit() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  sht31Available = sht31.begin(0x44);
  ds18b20.begin();
#if ENABLE_HX711
  hx.begin(PIN_HX711_DOUT, PIN_HX711_SCK);
  hx.set_scale(420.0f);
  hx.tare();
#endif
}

void sensorRead(SensorData& data) {
  float t = sht31.readTemperature();
  float h = sht31.readHumidity();
  const bool temperatureValid = sht31Available && !isnan(t) && t >= -40.0f && t <= 125.0f;
  const bool humidityValid = sht31Available && !isnan(h) && h >= 0.0f && h <= 100.0f;
  data.climateValid = temperatureValid && humidityValid;
  if (temperatureValid) data.temperature = t;
  if (humidityValid) data.humidity = h;

  ds18b20.requestTemperatures();
  float waterT = ds18b20.getTempCByIndex(0);
  (void)waterT;
  const uint8_t inputs = controlReadInputs();
  const bool waterLow = (inputs & (1U << DC812_WATER_LEVEL_LOW_INPUT_BIT)) != 0;
  data.waterLevel = waterLow ? 20.0f : 100.0f;

#if ENABLE_HX711
  if (hx.is_ready()) {
    data.feedWeight = hx.get_units(5);
    if (data.feedWeight < 0) data.feedWeight = 0;
  }
#endif

  data.nh3 = 5.0f;
  data.co2 = 400.0f;
  data.h2s = 1.0f;
}
