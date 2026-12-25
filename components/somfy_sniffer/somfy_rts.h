#pragma once
#include <cstdint>
namespace esphome { namespace somfy_sniffer { namespace protocols {
enum SomfyCommand : uint8_t {
  COMMAND_MY=0x1, COMMAND_UP=0x2, COMMAND_MY_UP=0x3, COMMAND_DOWN=0x4,
  COMMAND_MY_DOWN=0x5, COMMAND_UP_DOWN=0x6, COMMAND_MY_UP_DOWN=0x7,
  COMMAND_PROG=0x8, COMMAND_SUN_FLAG=0x9, COMMAND_FLAG=0xA,
  COMMAND_STEP_UP=0xB, COMMAND_STEP_DOWN=0xC, COMMAND_TOGGLE=0xD,
  COMMAND_FAVORITE=0xE, COMMAND_STOP=0xF
};
struct SomfyRtsFrame {
  uint8_t key{0xA7};
  uint8_t command{0};
  uint16_t rolling_code{0};
  uint32_t address{0};
  uint8_t bit_length{56};
  uint8_t step_size{1};
};
class SomfyRtsProtocol {
 public:
  static bool encode(const SomfyRtsFrame &input, uint8_t output[10]);
 private:
  static uint8_t checksum80(uint8_t b0,uint8_t b1,uint8_t b2);
  static uint8_t encode80_byte7(uint8_t start,uint8_t repeat);
};
}}}
