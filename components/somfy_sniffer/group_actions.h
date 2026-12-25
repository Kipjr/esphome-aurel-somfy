#pragma once
#include <cstdint>
#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "somfy_sniffer.h"
namespace esphome { namespace somfy_sniffer {
template<typename... Ts> class SendGroupCommandAction : public Action<Ts...>, public Parented<SomfySniffer> {
 public:
  void set_group_address(TemplatableValue<uint32_t,Ts...> v){group_address_=v;}
  void set_command(TemplatableValue<uint8_t,Ts...> v){command_=v;}
  void play(const Ts&...x) override { parent_->send_group_command(group_address_.value(x...),command_.value(x...)); }
 protected: TemplatableValue<uint32_t,Ts...> group_address_; TemplatableValue<uint8_t,Ts...> command_;
};
template<typename... Ts> class SetPositionAction : public Action<Ts...>, public Parented<SomfySniffer> {
 public:
  void set_address(TemplatableValue<uint32_t,Ts...> v){address_=v;}
  void set_position(TemplatableValue<float,Ts...> v){position_=v;}
  void play(const Ts&...x) override { parent_->set_position(address_.value(x...),position_.value(x...)); }
 protected: TemplatableValue<uint32_t,Ts...> address_; TemplatableValue<float,Ts...> position_;
};
template<typename... Ts> class SendFavouriteAction : public Action<Ts...>, public Parented<SomfySniffer> {
 public:
  void set_address(TemplatableValue<uint32_t,Ts...> v){address_=v;}
  void play(const Ts&...x) override { parent_->send_favourite(address_.value(x...)); }
 protected: TemplatableValue<uint32_t,Ts...> address_;
};
template<typename... Ts> class SetFavouritePositionAction : public Action<Ts...>, public Parented<SomfySniffer> {
 public:
  void set_address(TemplatableValue<uint32_t,Ts...> v){address_=v;}
  void set_position(TemplatableValue<float,Ts...> v){position_=v;}
  void play(const Ts&...x) override { parent_->set_favourite_position(address_.value(x...),position_.value(x...)); }
 protected: TemplatableValue<uint32_t,Ts...> address_; TemplatableValue<float,Ts...> position_;
};
}}
