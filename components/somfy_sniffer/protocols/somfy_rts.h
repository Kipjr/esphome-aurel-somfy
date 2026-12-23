#pragma once

#include "protocol.h"

namespace esphome {
namespace somfy_sniffer {
namespace protocols {

class SomfyRtsProtocol final : public Protocol {
 public:
  const char *name() const override { return "somfy_rts"; }
  bool decode(const RawPulse *pulses, size_t count, DecodedFrame &frame) override;
  bool encode(const DecodedFrame &frame, RawPulse *output, size_t capacity, size_t &written) override;

  static constexpr uint8_t COMMAND_MY = 0x1;
  static constexpr uint8_t COMMAND_UP = 0x2;
  static constexpr uint8_t COMMAND_MY_UP = 0x3;
  static constexpr uint8_t COMMAND_DOWN = 0x4;
  static constexpr uint8_t COMMAND_MY_DOWN = 0x5;
  static constexpr uint8_t COMMAND_UP_DOWN = 0x6;
  static constexpr uint8_t COMMAND_PROG = 0x8;
};

}  // namespace protocols
}  // namespace somfy_sniffer
}  // namespace esphome
