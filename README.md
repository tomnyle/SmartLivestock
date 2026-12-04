# SmartLivestock

Smart livestock controller for the ESP32 Relay X8 Modbus board (303e32dc812),
using Wi-Fi, MQTT, and Home Assistant.

## Features (MVP)
- WiFi + MQTT connection and reconnect
- Sensor manager scaffold (SHT31, DS18B20, HX711, water level)
- Auto rule engine by livestock profile
- Relay output control
- MQTT telemetry and command topics

## Build
- Connect the board over USB and select the serial port in PlatformIO.
- Build and upload the default `dc812` environment:
  - `pio run -e dc812`
  - `pio run -e dc812 -t upload`
- The environment uses the ESP32 Dev Module target and 500000 baud upload speed.

## DC812 I/O mapping
- Fan, exhaust, heater, pump, feeder, light, and mist use OUT1 through OUT7.
- OUT8 is left off.
- Water-level-low is read from the board's opto-isolated input shift register;
  the default input bit follows the DC812 sample mapping.
- SHT31 uses I2C GPIO 21/22 and DS18B20 uses GPIO 4 when those pins are wired.
- Automatic outputs stay off until the SHT31 returns valid readings.
- HX711 is disabled by default because its previous GPIO assignments conflict
  with the DC812 shift-register/RS-485 pins.
- The DC812's Modbus RS-485 interface is not used; the firmware communicates
  over Wi-Fi/MQTT.

## MQTT Namespace
- Base: `smartfarm/livestock`
