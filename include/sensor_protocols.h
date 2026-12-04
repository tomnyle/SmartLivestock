#ifndef SENSOR_PROTOCOLS_H
#define SENSOR_PROTOCOLS_H

#include <stddef.h>
#include <stdint.h>

inline bool parseMhZ19bResponse(const uint8_t* frame, size_t length, uint16_t& ppm) {
  if (frame == nullptr || length != 9 || frame[0] != 0xff || frame[1] != 0x86) {
    return false;
  }

  uint8_t sum = 0;
  for (size_t i = 1; i < 8; ++i) sum = static_cast<uint8_t>(sum + frame[i]);
  const uint8_t checksum = static_cast<uint8_t>(0xff - sum + 1);
  if (frame[8] != checksum) return false;

  const uint16_t value = static_cast<uint16_t>(frame[2] << 8) | frame[3];
  if (value > 10000) return false;
  ppm = value;
  return true;
}

inline float moduleVoltageFromDivider(float adcVoltage,
                                      float dividerTopOhms,
                                      float dividerBottomOhms) {
  if (dividerTopOhms < 0.0f || dividerBottomOhms <= 0.0f) return -1.0f;
  return adcVoltage * (dividerTopOhms + dividerBottomOhms) / dividerBottomOhms;
}

#endif // SENSOR_PROTOCOLS_H
