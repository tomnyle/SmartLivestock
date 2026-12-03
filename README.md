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

The original sensor GPIO assignments are retained but are **not verified on
the DC812**: SHT31 I2C SDA/SCL GPIO21/22, DS18B20 GPIO4, water-level GPIO34.
Confirm availability, sensor voltage and wiring on the actual board. GPIO34 is
an ESP32 input, not an opto-isolated input terminal, and requires appropriate
external signal conditioning.

HX711 is disabled by default: its former SCK GPIO33 conflicts with relay data.
Only after checking a wiring diagram, define `PIN_HX711_DOUT` and
`PIN_HX711_SCK` in `include/pins.h` and change `HX711_ENABLED` to `1`.
Pin validation rejects the relay bus and configured sensors but cannot prove a
pin is exposed or electrically suitable on this board. Calibrate the HX711
scale and tare procedure before using its readings.

NH3, CO2 and H2S sensors are not implemented; old retained gas readings are
cleared on connection and no gas values are published. DS18B20 is read but its
value is not published. Sensor fault
handling and automatic livestock control are not commissioned. Therefore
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

Set Wi-Fi and MQTT configuration in `include/app_config.h`, without committing
credentials. Rotate credentials previously stored in the repository.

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
