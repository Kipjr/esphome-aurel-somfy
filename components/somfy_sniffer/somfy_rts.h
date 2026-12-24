#pragma once
#include <cstdint>
namespace esphome { namespace somfy_sniffer { namespace protocols {
struct SomfyRtsFrame { uint8_t key{0xA7}; uint8_t command{0}; uint16_t rolling_code{0}; uint32_t address{0}; };
class SomfyRtsProtocol {
 public:
  static constexpr uint8_t COMMAND_MY=0x1, COMMAND_UP=0x2, COMMAND_MY_UP=0x3, COMMAND_DOWN=0x4,
    COMMAND_MY_DOWN=0x5, COMMAND_UP_DOWN=0x6, COMMAND_PROG=0x8;
  static bool encode(const SomfyRtsFrame &input, uint8_t output[7]);
};
}}}
