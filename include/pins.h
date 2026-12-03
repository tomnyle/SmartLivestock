#ifndef PINS_H
#define PINS_H

// DC812 / ESP32 Relay X8 shared shift-register bus.
#define PIN_SHIFT_OE 13
#define PIN_SHIFT_LATCH 25
#define PIN_SHIFT_CLOCK 26
#define PIN_RELAY_DATA 33
#define PIN_INPUT_DATA 27

// Relay indices are zero-based and correspond to the board labels 1-8.
#define RELAY_FAN 0
#define RELAY_EXHAUST 1
#define RELAY_HEATER 2
#define RELAY_PUMP 3
#define RELAY_FEEDER 4
#define RELAY_LIGHT 5
#define RELAY_MIST 6

// Existing sensor pin assignments require verification on the actual board.
#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22
#define PIN_ONEWIRE 4
#define PIN_WATER_LEVEL_LOW 34

// Automatic livestock control is not commissioned for this board.
#define DC812_AUTO_ENABLED 0

// The old HX711 SCK pin (GPIO33) belongs to the relay bus on the DC812.
// Enable only after defining verified, non-conflicting DOUT and SCK pins.
#define HX711_ENABLED 0
#if HX711_ENABLED
#if !defined(PIN_HX711_DOUT) || !defined(PIN_HX711_SCK)
#error "Define verified PIN_HX711_DOUT and PIN_HX711_SCK before enabling HX711"
#endif
#define X8_PIN_RESERVED(pin) ((pin) == PIN_SHIFT_OE || (pin) == PIN_SHIFT_LATCH || \
                              (pin) == PIN_SHIFT_CLOCK || (pin) == PIN_RELAY_DATA || \
                              (pin) == PIN_INPUT_DATA || (pin) == PIN_I2C_SDA || \
                              (pin) == PIN_I2C_SCL || (pin) == PIN_ONEWIRE || \
                              (pin) == PIN_WATER_LEVEL_LOW)
#if X8_PIN_RESERVED(PIN_HX711_DOUT) || X8_PIN_RESERVED(PIN_HX711_SCK) || \
    PIN_HX711_DOUT == PIN_HX711_SCK || PIN_HX711_SCK >= 34
#error "HX711 pins conflict with the board or an existing sensor, or SCK is input-only"
#endif
#endif

#endif // PINS_H
