#ifndef PINS_H
#define PINS_H

// ESP32 Relay X8 Modbus (303e32dc812) shift-register and RS-485 pins.
#define PIN_DC812_SHIFT_CLOCK 26
#define PIN_DC812_SHIFT_LATCH 25
#define PIN_DC812_SHIFT_DATA 33
#define PIN_DC812_INPUT_DATA 27
#define PIN_DC812_OUTPUT_ENABLE 13
#define PIN_DC812_RS485_ENABLE 32

// The board sample maps the first input shift position to bit 6.
#define DC812_WATER_LEVEL_LOW_INPUT_BIT 6

#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22
#define PIN_ONEWIRE 4

#define ENABLE_HX711 0

#endif // PINS_H
