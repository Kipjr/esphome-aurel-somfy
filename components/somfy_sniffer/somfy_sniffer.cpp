#include "somfy_sniffer.h"
#include <string>
#include "esphome/components/json/json_util.h"
#include "esphome/core/log.h"
#include "somfy_rts.h"
#include "somfy_blind.h"
namespace esphome { namespace somfy_sniffer {
static const char *const TAG="somfy_sniffer";
static constexpr uint32_t HALF_BIT=604,WAKEUP_MARK=9415,WAKEUP_SPACE=89565,HW_SYNC=2560,SW_SYNC_MARK=4550;
void SomfySniffer::setup(){
 if(!enable_pin_||!data_out_pin_||!data_in_pin_||!tx_rx_pin_||!address_sensor_||!control_code_sensor_||!rolling_code_sensor_){ESP_LOGE(TAG,"Required pin or sensor is not configured");mark_failed();return;}
 const bool valid=json::parse_json(json_config_,[this](JsonObject root)->bool{JsonObject r=root["radio"].as<JsonObject>();if(r["transmit_enabled"].is<bool>())transmit_enabled_=r["transmit_enabled"].as<bool>();if(r["receive_enabled"].is<bool>())receive_enabled_=r["receive_enabled"].as<bool>();JsonObject d=root["debug"].as<JsonObject>();if(d["raw_rf"].is<bool>())raw_rf_=d["raw_rf"].as<bool>();JsonObject s=root["signal"].as<JsonObject>();if(s["minimum_pulse_us"].is<uint32_t>())minimum_pulse_us_=s["minimum_pulse_us"].as<uint32_t>();if(s["maximum_pulse_us"].is<uint32_t>())maximum_pulse_us_=s["maximum_pulse_us"].as<uint32_t>();return true;});
 if(!valid){ESP_LOGE(TAG,"Invalid JSON configuration");mark_failed();return;}const bool loaded=registry_.load_nvs();
 if(registry_.import_json(json_config_.c_str())){if(!loaded||registry_.size()>0){if(!registry_.save_nvs())ESP_LOGE(TAG,"Could not persist device registry to NVS");}}else ESP_LOGW(TAG,"No devices imported from JSON; NVS entries remain available");
 radio_.set_pins(enable_pin_,data_in_pin_,tx_rx_pin_);if(!radio_.begin()){ESP_LOGE(TAG,"Aurel radio initialization failed");mark_failed();return;}
 if(receive_enabled_){data_out_pin_->setup();last_edge_us_=micros();data_out_pin_->attach_interrupt(&SomfySniffer::gpio_intr,this,gpio::INTERRUPT_ANY_EDGE);}
 ESP_LOGI(TAG,"Aurel RTX-MID-3V ready at 433.42 MHz; RX %s; TX %s; devices=%u groups=%u",receive_enabled_?"enabled":"disabled",transmit_enabled_?"enabled":"disabled",static_cast<unsigned>(registry_.size()),static_cast<unsigned>(registry_.group_count()));
}
void IRAM_ATTR SomfySniffer::gpio_intr(SomfySniffer*arg){const uint32_t now=micros(),duration=now-arg->last_edge_us_;arg->last_edge_us_=now;const uint8_t head=arg->queue_head_,next=(head+1)&QUEUE_MASK;if(next!=arg->queue_tail_){arg->pulse_queue_[head]=duration;arg->queue_head_=next;}}
void SomfySniffer::loop(){
 while(queue_tail_!=queue_head_){
  const uint8_t tail=queue_tail_;const uint32_t duration=pulse_queue_[tail];queue_tail_=(tail+1)&QUEUE_MASK;
  if(raw_rf_)ESP_LOGD(TAG,"RAW pulse duration_us=%u",static_cast<unsigned>(duration));
  if(duration<minimum_pulse_us_||duration>maximum_pulse_us_)continue;
  receiver_.pulse(static_cast<int>(duration));
  if(!receiver_.hasFrame())continue;
  if(receiver_.storeFrame(&frame_)){
   ESP_LOGI(TAG,"Somfy RTS received address=0x%06X command=%u rolling_code=%u",static_cast<unsigned>(frame_.address),static_cast<unsigned>(frame_.controlCode),static_cast<unsigned>(frame_.rollingCode));
   address_sensor_->publish_state(frame_.address);control_code_sensor_->publish_state(frame_.controlCode);rolling_code_sensor_->publish_state(frame_.rollingCode);
   devices::SomfyDevice*direct=registry_.find_mutable(frame_.address);devices::SomfyDevice*d=direct?direct:registry_.find_by_remote(frame_.address);
   if(direct&&frame_.rollingCode>direct->rolling_code){direct->rolling_code=frame_.rollingCode;registry_.save_nvs();}
   if(d){const uint32_t now=millis();devices::update_position(*d,now);
    switch(frame_.controlCode){
     case protocols::COMMAND_UP:devices::start_movement(*d,1.0f,now,false);break;
     case protocols::COMMAND_DOWN:devices::start_movement(*d,0.0f,now,false);break;
     case protocols::COMMAND_MY:d->movement=0;d->stop_at_target=false;registry_.save_nvs();break;
     default:break;
    }
   }
   const devices::SomfyGroup*received_group=registry_.find_group(frame_.address);
   if(received_group){
    devices::SomfyGroup*group=registry_.find_group_mutable(frame_.address);
    if(group&&frame_.rollingCode>group->rolling_code)group->rolling_code=frame_.rollingCode;
    const uint32_t group_now=millis();
    for(uint8_t i=0;i<received_group->member_count;i++){
     devices::SomfyDevice*member=registry_.find_mutable(received_group->members[i]);if(!member)continue;
     devices::update_position(*member,group_now);
     if(frame_.controlCode==protocols::COMMAND_UP)devices::start_movement(*member,1.0f,group_now,false);
     else if(frame_.controlCode==protocols::COMMAND_DOWN)devices::start_movement(*member,0.0f,group_now,false);
     else if(frame_.controlCode==protocols::COMMAND_MY){member->movement=0;member->stop_at_target=false;}
    }
    registry_.save_nvs();
   }
  }else{ESP_LOGW(TAG,"Somfy frame candidate rejected: checksum failure");}
  receiver_.reset();
 }
 const uint32_t now=millis();
 for(size_t i=0;i<registry_.size();i++){
  devices::SomfyDevice*d=registry_.at(i);if(!d)continue;
  const uint8_t moving=d->movement;const bool stop_at_target=d->stop_at_target;devices::update_position(*d,now);
  if(moving&&d->movement==0){
   if(stop_at_target){const uint8_t stop_code=d->bit_length==80?protocols::COMMAND_STOP:protocols::COMMAND_MY;if(!send_command(d->address,stop_code))d->stop_at_target=false;}
   registry_.save_nvs();
  }
 }
}
bool SomfySniffer::send_command(uint32_t address,uint8_t command){
 if(!transmit_enabled_){ESP_LOGE(TAG,"Transmission is disabled in JSON configuration");return false;}devices::SomfyDevice*d=registry_.find_mutable(address);if(!d||!d->enabled){ESP_LOGE(TAG,"Unknown or disabled device address=0x%06X",static_cast<unsigned>(address));return false;}
 const bool standard=command>=protocols::COMMAND_MY&&command<=protocols::COMMAND_FLAG;
 const bool extended=d->bit_length==80&&(command==protocols::COMMAND_STEP_DOWN||command==protocols::COMMAND_TOGGLE||command==protocols::COMMAND_STEP_UP||command==protocols::COMMAND_FAVORITE||command==protocols::COMMAND_STOP);
 if(!standard&&!extended){ESP_LOGE(TAG,"Unsupported command %u for %u-bit device",command,d->bit_length);return false;}
 uint16_t rolling=0;if(!registry_.increment_rolling_code(address,&rolling)||!registry_.save_nvs()){ESP_LOGE(TAG,"Rolling-code persistence failed; TX aborted");return false;}protocols::SomfyRtsFrame frame{};frame.key=d->key;frame.command=command;frame.rolling_code=rolling;frame.address=address;frame.bit_length=d->bit_length;uint8_t payload[10]{};
 if(!protocols::SomfyRtsProtocol::encode(frame,payload)){ESP_LOGE(TAG,"RTS encoding failed for bit length %u and command %u",frame.bit_length,command);return false;}ESP_LOGI(TAG,"TX RTS address=0x%06X command=%u rolling_code=%u bits=%u",static_cast<unsigned>(address),command,static_cast<unsigned>(rolling),frame.bit_length);transmit_payload_(payload,frame.bit_length);
 const uint32_t now=millis();if(command==protocols::COMMAND_UP)devices::start_movement(*d,1.0f,now);else if(command==protocols::COMMAND_DOWN)devices::start_movement(*d,0.0f,now);else if(command==protocols::COMMAND_MY||command==protocols::COMMAND_STOP)d->movement=0;registry_.save_nvs();return true;
}
bool SomfySniffer::send_group_command(uint32_t address,uint8_t command){
 if(!transmit_enabled_||command<protocols::COMMAND_MY||command>protocols::COMMAND_FLAG)return false;
 devices::SomfyGroup*g=registry_.find_group_mutable(address);if(!g||!g->enabled)return false;
 uint16_t rolling=0;if(!registry_.increment_group_rolling_code(address,&rolling)||!registry_.save_nvs()){ESP_LOGE(TAG,"Group rolling-code persistence failed; TX aborted");return false;}
 protocols::SomfyRtsFrame frame{};frame.key=g->key;frame.command=command;frame.rolling_code=rolling;frame.address=g->address;frame.bit_length=56;
 uint8_t payload[10]{};if(!protocols::SomfyRtsProtocol::encode(frame,payload))return false;
 transmit_payload_(payload,56);const uint32_t now=millis();
 for(uint8_t i=0;i<g->member_count;i++){devices::SomfyDevice*d=registry_.find_mutable(g->members[i]);if(!d)continue;
  if(command==protocols::COMMAND_UP)devices::start_movement(*d,1.0f,now,false);
  else if(command==protocols::COMMAND_DOWN)devices::start_movement(*d,0.0f,now,false);
  else if(command==protocols::COMMAND_MY){devices::update_position(*d,now);d->movement=0;d->stop_at_target=false;}
 }
 if(!registry_.save_nvs())ESP_LOGE(TAG,"Could not persist group member position estimates");return true;
}
bool SomfySniffer::set_position(uint32_t address,float position){if(position<0.0f||position>1.0f)return false;devices::SomfyDevice*d=registry_.find_mutable(address);if(!d||!d->enabled)return false;const uint32_t now=millis();devices::update_position(*d,now);if(position==d->current_position)return true;const uint8_t cmd=position>d->current_position?protocols::COMMAND_UP:protocols::COMMAND_DOWN;if(!send_command(address,cmd))return false;const uint32_t movement_started=millis();devices::start_movement(*d,position,movement_started,true);registry_.save_nvs();return true;}
bool SomfySniffer::stop(uint32_t address){const auto*d=registry_.find(address);if(!d)return false;return send_command(address,d->bit_length==80?protocols::COMMAND_STOP:protocols::COMMAND_MY);}
bool SomfySniffer::send_favourite(uint32_t address){auto*d=registry_.find_mutable(address);if(!d)return false;if(!send_command(address,d->bit_length==80?protocols::COMMAND_FAVORITE:protocols::COMMAND_MY))return false;if(d->favourite_position>=0.0f)devices::start_movement(*d,d->favourite_position,millis());return registry_.save_nvs();}
bool SomfySniffer::set_favourite_position(uint32_t address,float position){if(position<0.0f||position>1.0f)return false;auto*d=registry_.find_mutable(address);if(!d)return false;d->favourite_position=position;return registry_.save_nvs();}
bool SomfySniffer::set_tilt_position(uint32_t address,float position){if(position<0.0f||position>1.0f)return false;auto*d=registry_.find_mutable(address);if(!d||d->type!=devices::ShadeType::VENETIAN)return false;d->target_tilt=position;return registry_.save_nvs();}
float SomfySniffer::get_position(uint32_t address){const auto*d=registry_.find(address);if(!d)return -1.0f;auto snapshot=*d;devices::update_position(snapshot,millis());return snapshot.current_position;}
uint8_t SomfySniffer::get_movement(uint32_t address)const{const auto*d=registry_.find(address);return d?d->movement:0;}
bool SomfySniffer::is_enabled(uint32_t address)const{const auto*d=registry_.find(address);return d&&d->enabled;}
void SomfySniffer::transmit_payload_(const uint8_t payload[10],uint8_t bits){radio_.set_mode(radio::Mode::TRANSMIT);auto mark=[this](uint32_t us){radio_.write_level(true);delayMicroseconds(us);};auto space=[this](uint32_t us){radio_.write_level(false);delayMicroseconds(us);};mark(WAKEUP_MARK);space(WAKEUP_SPACE);for(uint8_t i=0;i<2;i++){mark(HW_SYNC);space(HW_SYNC);}mark(SW_SYNC_MARK);space(HALF_BIT);for(uint8_t b=0;b<bits/8;b++)for(int8_t bit=7;bit>=0;bit--){if(payload[b]&(1U<<bit)){space(HALF_BIT);mark(HALF_BIT);}else{mark(HALF_BIT);space(HALF_BIT);}}radio_.end_transmission();receiver_.reset();queue_tail_=queue_head_;last_edge_us_=micros();}
void SomfySniffer::dump_config(){ESP_LOGCONFIG(TAG,"Somfy RTS / Aurel RFLink component:");LOG_PIN("  ENABLE / ACT: ",enable_pin_);LOG_PIN("  DATA OUT: ",data_out_pin_);LOG_PIN("  DATA IN: ",data_in_pin_);LOG_PIN("  TX/RX: ",tx_rx_pin_);LOG_SENSOR("","Address",address_sensor_);LOG_SENSOR("","Control code",control_code_sensor_);LOG_SENSOR("","Rolling code",rolling_code_sensor_);ESP_LOGCONFIG(TAG,"  Receive enabled: %s",YESNO(receive_enabled_));ESP_LOGCONFIG(TAG,"  Transmit enabled: %s",YESNO(transmit_enabled_));ESP_LOGCONFIG(TAG,"  Devices: %u; groups: %u",static_cast<unsigned>(registry_.size()),static_cast<unsigned>(registry_.group_count()));}
}}
