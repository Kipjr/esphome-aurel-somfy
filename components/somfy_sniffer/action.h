#pragma once
#include <cstdint>
#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "somfy_sniffer.h"
namespace esphome { namespace somfy_sniffer {
class SendCommandAction : public Action<>, public Parented<SomfySniffer> {
 public:
  void set_address(TemplatableValue<uint32_t> value) { address_=value; }
  void set_command(TemplatableValue<uint8_t> value) { command_=value; }
  void play() override { this->parent_->send_command(address_.value(),command_.value()); }
 protected:
  TemplatableValue<uint32_t> address_; TemplatableValue<uint8_t> command_;
};
}}
