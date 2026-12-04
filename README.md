# SmartLivestock — DC812 X8

Experimental ESP32 livestock controller for the DC812 / ESP32 Relay X8
shift-register board. **Not production-ready.** Verify the exact board and all
sensor wiring before use; test relay switching with low-voltage loads only.

## Board pins and relays

The X8 board uses shared shift registers, not direct relay GPIOs:

| GPIO | Board function |
| --- | --- |
| 13 | Output enable, active low |
| 25 | Shared latch |
| 26 | Shared clock |
| 33 | Relay data |
| 27 | Input data |

| Relay | Output |
| --- | --- |
| 1 | Fan |
| 2 | Exhaust |
| 3 | Heater |
| 4 | Pump |
| 5 | Feeder |
| 6 | Light |
| 7 | Mist |
| 8 | Spare, always commanded OFF |

All relays are commanded OFF at startup before network setup; the mode starts
in `SAFE`. Relay state is commanded state, not verified contact feedback. The
board's opto-isolated inputs are not used in this firmware.

## Sensors and commissioning

Sensor connections in this firmware:

| Sensor | Interface / GPIO | State and limitations |
| --- | --- | --- |
| SHT31 | I2C SDA/SCL GPIO21/22, address 0x44 | Temperature and humidity |
| DS18B20 | 1-Wire GPIO4 | Water temperature |
| Water level module | Digital output GPIO34 | Binary low/ok indication, not a continuous level |
| MQ-137 ammonia module | AO → GPIO35 via divider | Publish module voltage only; no calibrated ppm |
| MQ-136 H2S module | AO → GPIO39 via divider | Publish module voltage only; no calibrated ppm |
| MH-Z19B CO2 | UART2 RX GPIO16, TX GPIO17 | UART 9600, checked frame checksum, ppm |
| HX711 + load cell | Configurable, disabled by default | Needs verified spare GPIOs, load-cell wiring and calibration |

These are firmware assignments, not confirmation that each pin/header is
available on your particular DC812 revision. Confirm the board's exposed pads
before wiring. GPIO34 has no internal pull-up; use external signal conditioning
and keep all ESP32 inputs within 3.3 V. The water sensor output level/polarity
must be checked and `WATER_LEVEL_LOW_ACTIVE_LEVEL` configured accordingly.

MQ analog outputs may reach 5 V. Use a divider with a 15 kOhm upper resistor
(module AO to ADC) and a 20 kOhm lower resistor (ADC to GND), with common
ground; the firmware converts the divided voltage back to module voltage. Power
the MQ heater/module from a suitable 5 V supply, not an ESP32 GPIO. MQ sensors
need at least 48 hours initial burn-in. Voltage is not a gas concentration:
ppm needs the specific sensor/module load resistance and calibration against
known gas, so the firmware deliberately clears/does not publish NH3 or H2S ppm.

Power MH-Z19B from its specified 5 V supply and connect sensor TX to ESP RX and
sensor RX to ESP TX. Confirm the UART logic levels for the exact module; use
level shifting if its TX can exceed 3.3 V. GPIO16/17 are solder-pad UART pins
reported on a related X4 board, not confirmed for this DC812 X8 revision.

HX711 is disabled by default: its former SCK GPIO33 conflicts with relay data.
The supplied image identifies the HX711 board but not the load-cell capacity,
wire arrangement, or available DC812 pins. After confirming those details,
define `PIN_HX711_DOUT` and `PIN_HX711_SCK`, set `HX711_ENABLED` to `1`, and set
`HX711_CALIBRATION_FACTOR` in `include/app_config.h`. Calibrate with known
weights and verify tare before relying on feed-weight readings.

NH3 and H2S are reported only as raw module voltage until calibrated. The MH-Z19B
is read using UART and CO2 values are reported in ppm. Sensor disconnect/fault
detection is limited; MQ voltage alone does not establish a valid gas reading.
Automatic livestock control is not commissioned. Therefore
`DC812_AUTO_ENABLED` defaults to `0`: `AUTO` commands are rejected. Do not
enable it or connect real livestock equipment until sensor failure handling,
gas sensors, interlocks and independent safeguards have been implemented and
verified on hardware.

`SAFE` commands clear all relay outputs. To test individual relays, select
`MANUAL` and use the existing MQTT commands under
`smartfarm/livestock/control/<output>/set` with `ON`/`OFF`. Do not retain
commands on the broker: retained commands may be replayed after reconnect.
MQTT is unauthenticated unless a broker account is configured; restrict network
access. Firmware and physical relay operation have not been verified on this
particular board.

## Build

Copy `include/secrets.example.h` to `include/secrets.h` and enter Wi-Fi/MQTT
settings there. Do not commit credentials. Rotate credentials previously
stored in the repository.

```sh
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor -b 115200
```

Host relay mapping test:

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Itest/host -Iinclude \
  test/host/control_test.cpp src/control_manager.cpp -o /tmp/livestock-control-test
/tmp/livestock-control-test
```

MH-Z19B protocol and MQ divider calculation test:

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude \
  test/host/sensor_protocol_test.cpp -o /tmp/livestock-sensor-test
/tmp/livestock-sensor-test
```

Automatic-rule sensor interlock test:

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Itest/host -Iinclude \
  test/host/rule_engine_test.cpp src/rule_engine.cpp -o /tmp/livestock-rule-test
/tmp/livestock-rule-test
```
