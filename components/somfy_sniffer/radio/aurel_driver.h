#pragma once

#include <cstdint>

namespace esphome {
namespace somfy_sniffer {
namespace radio {

enum class Mode : uint8_t { OFF, RECEIVE, TRANSMIT };

// Aurel RTX-MID-3V only. Pin assignments remain board-defined and fixed:
// GPIO0 DATA OUT, GPIO1 ACT/ENABLE, GPIO8 DATA IN, GPIO10 TX/RX.
class AurelDriver {
 public:
  bool begin();
  bool set_mode(Mode mode);
  bool write_level(bool level);
  void end_transmission();
  Mode mode() const { return mode_; }

  static constexpr uint32_t FREQUENCY_HZ = 433420000;
  static constexpr uint32_t TX_STABILIZATION_US = 500;

 private:
  Mode mode_{Mode::OFF};
};

}  // namespace radio
}  // namespace somfy_sniffer
}  // namespace esphome
