#include <cassert>
#include <cmath>
#include "sensor_protocols.h"

int main() {
  uint8_t response[9] = {0xff, 0x86, 0x01, 0xf4, 0, 0, 0, 0, 0};
  uint8_t sum = 0;
  for (unsigned i = 1; i < 8; ++i) sum = static_cast<uint8_t>(sum + response[i]);
  response[8] = static_cast<uint8_t>(0xff - sum + 1);

  uint16_t ppm = 0;
  assert(parseMhZ19bResponse(response, sizeof(response), ppm));
  assert(ppm == 500);

  response[8] ^= 0x01;
  assert(!parseMhZ19bResponse(response, sizeof(response), ppm));
  response[8] ^= 0x01;
  assert(!parseMhZ19bResponse(response, 8, ppm));
  response[1] = 0x85;
  assert(!parseMhZ19bResponse(response, sizeof(response), ppm));

  assert(std::fabs(moduleVoltageFromDivider(3.0f, 12000.0f, 20000.0f) - 4.8f) < 0.001f);
  assert(moduleVoltageFromDivider(2.5f, 12000.0f, 0.0f) < 0.0f);
}
