#pragma once

#include <cstddef>
#include <cstdint>

namespace esphome {
namespace somfy_sniffer {
namespace protocols {

struct RawPulse {
  uint32_t duration_us;
  bool level;
};

struct DecodedFrame {
  uint32_t address{0};
  uint16_t rolling_code{0};
  uint8_t command{0};
};

class Protocol {
 public:
  virtual ~Protocol() = default;
  virtual const char *name() const = 0;
  virtual bool decode(const RawPulse *pulses, size_t count, DecodedFrame &frame) = 0;
  virtual bool encode(const DecodedFrame &frame, RawPulse *output, size_t capacity, size_t &written) = 0;
};

}  // namespace protocols
}  // namespace somfy_sniffer
}  // namespace esphome
