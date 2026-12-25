#pragma once
#include <cstdint>
#include "device_registry.h"
namespace esphome { namespace somfy_sniffer { namespace devices {
inline float clamp_position(float value){return value<0.0f?0.0f:(value>1.0f?1.0f:value);}
inline void update_position(SomfyDevice &d,uint32_t now){
 if(d.movement==0)return;const uint32_t elapsed=now-d.movement_started_ms;const uint32_t duration=d.movement==1?d.up_time_ms:d.down_time_ms;
 if(duration==0){d.current_position=d.target_position;d.movement=0;return;}
 const float delta=static_cast<float>(elapsed)/static_cast<float>(duration);
 d.current_position=clamp_position(d.movement_start_position+(d.movement==1?delta:-delta));
 if((d.movement==1&&d.current_position>=d.target_position)||(d.movement==2&&d.current_position<=d.target_position)){d.current_position=d.target_position;d.movement=0;}
}
inline void start_movement(SomfyDevice &d,float target,uint32_t now,bool stop_at_target=false){
 update_position(d,now);d.target_position=clamp_position(target);d.movement_start_position=d.current_position;d.movement_started_ms=now;
 d.movement=d.target_position>d.current_position?1:(d.target_position<d.current_position?2:0);d.stop_at_target=stop_at_target;
}
}}}
