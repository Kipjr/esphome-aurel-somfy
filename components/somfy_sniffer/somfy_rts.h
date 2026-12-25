#pragma once
#include <cstdint>
namespace esphome { namespace somfy_sniffer { namespace protocols {
enum SomfyCommand:uint8_t{
 COMMAND_MY=0x01,COMMAND_UP=0x02,COMMAND_MY_UP=0x03,COMMAND_DOWN=0x04,COMMAND_MY_DOWN=0x05,
 COMMAND_UP_DOWN=0x06,COMMAND_MY_UP_DOWN=0x07,COMMAND_PROG=0x08,COMMAND_SUN_FLAG=0x09,
 COMMAND_FLAG=0x0A,COMMAND_STEP_DOWN=0x0B,COMMAND_TOGGLE=0x0C,COMMAND_STEP_UP=0x8B,
 COMMAND_FAVORITE=0xC1,COMMAND_STOP=0xF1
};
struct SomfyRtsFrame{uint8_t key{0xA7};uint8_t command{0};uint16_t rolling_code{0};uint32_t address{0};uint8_t bit_length{56};uint8_t step_size{1};};
class SomfyRtsProtocol{
 public:static bool encode(const SomfyRtsFrame&,uint8_t output[10]);
 private:static uint8_t checksum80(uint8_t,uint8_t,uint8_t);static uint8_t encode80_byte7(uint8_t,uint8_t);
};
}}}
