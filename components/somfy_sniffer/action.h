#pragma once

#include <cstdint>

#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "somfy_sniffer.h"

namespace esphome {
namespace somfy_sniffer {

template<typename... Ts>
class SendCommandAction : public Action<Ts...>, public Parented<SomfySniffer> {
 public:
  void set_address(TemplatableValue<uint32_t, Ts...> value) { address_ = value; }
  void set_command(TemplatableValue<uint8_t, Ts...> value) { command_ = value; }

  void play(const Ts &...x) override {
    this->parent_->send_command(this->address_.value(x...), this->command_.value(x...));
  }

 protected:
  TemplatableValue<uint32_t, Ts...> address_;
  TemplatableValue<uint8_t, Ts...> command_;
};

}  // namespace somfy_sniffer
}  // namespace esphome
