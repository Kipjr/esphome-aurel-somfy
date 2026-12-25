#pragma once
#include <cstddef>
#include <cstdint>
namespace esphome { namespace somfy_sniffer { namespace devices {
enum class ShadeType:uint8_t{ROLLER=0,VENETIAN=1,AWNING=2,CURTAIN=3,GARAGE=4};
struct SomfyDevice{
 char name[32]{};uint32_t address{0};uint16_t rolling_code{0};uint8_t key{0xA7};bool enabled{true};ShadeType type{ShadeType::ROLLER};uint8_t bit_length{56};
 uint32_t up_time_ms{10000},down_time_ms{10000},tilt_time_ms{7000};float current_position{0.0f},target_position{0.0f},favourite_position{-1.0f},current_tilt{0.0f},target_tilt{0.0f},favourite_tilt{-1.0f};
 uint32_t linked_remotes[7]{};uint8_t linked_remote_count{0};uint8_t movement{0};bool stop_at_target{false};uint32_t movement_started_ms{0};float movement_start_position{0.0f};
};
struct SomfyGroup{char name[32]{};uint32_t address{0};uint8_t key{0xA7};uint16_t rolling_code{0};bool enabled{true};uint32_t members[16]{};uint8_t member_count{0};};
class DeviceRegistry{
 public:
  static constexpr size_t MAX_DEVICES=16,MAX_GROUPS=16,MAX_GROUP_MEMBERS=16;
  bool add(const SomfyDevice&);bool add_group(const SomfyGroup&);bool update_rolling_code(uint32_t,uint16_t);bool increment_rolling_code(uint32_t,uint16_t*);
  bool increment_group_rolling_code(uint32_t,uint16_t*);
  const SomfyDevice*find(uint32_t)const;SomfyDevice*find_mutable(uint32_t);SomfyDevice*at(size_t i){return i<count_?&devices_[i]:nullptr;}SomfyDevice*find_by_remote(uint32_t);
  const SomfyGroup*find_group(uint32_t)const;SomfyGroup*find_group_mutable(uint32_t);const SomfyGroup*group_at(size_t i)const;size_t group_count()const{return group_count_;}size_t size()const{return count_;}
  bool link_remote(uint32_t,uint32_t);bool unlink_remote(uint32_t,uint32_t);bool load_nvs();bool save_nvs()const;bool import_json(const char*);
 private:SomfyDevice devices_[MAX_DEVICES]{};SomfyGroup groups_[MAX_GROUPS]{};size_t count_{0},group_count_{0};
};
}}}
