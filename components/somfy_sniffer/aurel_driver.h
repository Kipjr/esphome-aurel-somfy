#pragma once
#include <cstdint>
#include "esphome/core/gpio.h"
#include "esphome/core/hal.h"
namespace esphome { namespace somfy_sniffer { namespace radio {
enum class Mode : uint8_t { OFF, RECEIVE, TRANSMIT };
class AurelDriver {
 public:
  void set_pins(GPIOPin *enable, GPIOPin *data_in, GPIOPin *tx_rx) {
    enable_ = enable; data_in_ = data_in; tx_rx_ = tx_rx;
  }
  bool begin() {
    if (enable_ == nullptr || data_in_ == nullptr || tx_rx_ == nullptr) return false;
    enable_->setup(); data_in_->setup(); tx_rx_->setup();
    data_in_->digital_write(false); tx_rx_->digital_write(false); enable_->digital_write(true);
    delayMicroseconds(500); mode_ = Mode::RECEIVE; return true;
  }
  bool set_mode(Mode mode) {
    if (enable_ == nullptr || data_in_ == nullptr || tx_rx_ == nullptr) return false;
    if (mode == Mode::OFF) { data_in_->digital_write(false); enable_->digital_write(false); }
    else { enable_->digital_write(true); tx_rx_->digital_write(mode == Mode::TRANSMIT); data_in_->digital_write(false); delayMicroseconds(500); }
    mode_ = mode; return true;
  }
  bool write_level(bool level) {
    if (mode_ != Mode::TRANSMIT || data_in_ == nullptr) return false;
    data_in_->digital_write(level); return true;
  }
  void end_transmission() { if (data_in_ != nullptr) data_in_->digital_write(false); set_mode(Mode::RECEIVE); }
  Mode mode() const { return mode_; }
  static constexpr uint32_t FREQUENCY_HZ = 433420000;
 private:
  GPIOPin *enable_{nullptr}; GPIOPin *data_in_{nullptr}; GPIOPin *tx_rx_{nullptr}; Mode mode_{Mode::OFF};
};
}}}
