#pragma once

#include <cstdint>

namespace esphome {
namespace somfy_sniffer {
namespace signal {

struct FilterConfig {
  uint16_t minimum_pulse_us{100};
  uint32_t maximum_pulse_us{120000};
  uint8_t timing_tolerance_percent{25};
  uint16_t repeat_window_ms{120};
};

struct Pulse {
  uint32_t duration_us{0};
  bool level{false};
  uint32_t timestamp_us{0};
};

class PulseFilter {
 public:
  explicit PulseFilter(const FilterConfig &config) : config_(config) {}
  bool accept(const Pulse &pulse) const {
    return pulse.duration_us >= config_.minimum_pulse_us &&
           pulse.duration_us <= config_.maximum_pulse_us;
  }
  const FilterConfig &config() const { return config_; }

 private:
  FilterConfig config_;
};

}  // namespace signal
}  // namespace somfy_sniffer
}  // namespace esphome
