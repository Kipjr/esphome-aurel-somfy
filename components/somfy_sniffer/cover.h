#pragma once
#include "esphome/components/cover/cover.h"
#include "esphome/core/component.h"
#include "somfy_sniffer.h"
namespace esphome { namespace somfy_sniffer {
class SomfyCover : public cover::Cover, public PollingComponent {
 public:
  void set_parent(SomfySniffer *parent){parent_=parent;}
  void set_address(uint32_t address){address_=address;}
  void setup() override { update_state(); }
  void update() override { update_state(); }
  void control(const cover::CoverCall &call) override {
    if(!parent_||!parent_->is_enabled(address_)) return;
    if(call.get_stop()) { parent_->stop(address_); update_state(); return; }
    if(call.get_position().has_value()) parent_->set_position(address_,*call.get_position());
    update_state();
  }
  cover::CoverTraits get_traits() override {
    auto traits=cover::CoverTraits(); traits.set_supports_position(true); traits.set_supports_stop(true); traits.set_is_assumed_state(true); return traits;
  }
 protected:
  void update_state() {
    if(!parent_) return; const float p=parent_->get_position(address_); if(p<0.0f) return;
    position=p; const uint8_t m=parent_->get_movement(address_);
    current_operation=m==1?cover::COVER_OPERATION_OPENING:(m==2?cover::COVER_OPERATION_CLOSING:cover::COVER_OPERATION_IDLE);
    publish_state(false);
  }
  SomfySniffer *parent_{nullptr}; uint32_t address_{0};
};
}}
