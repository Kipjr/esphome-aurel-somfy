#include "device_registry.h"
#include <cstring>
#include <string>
#include "esphome/components/json/json_util.h"
#include "nvs.h"
namespace esphome { namespace somfy_sniffer { namespace devices {
namespace {
constexpr uint32_t STORE_VERSION=3; constexpr char NVS_NAMESPACE[]="somfy_rts"; constexpr char NVS_KEY[]="devices"; constexpr char NVS_JSON_KEY[]="devices_json";
struct DeviceStore{uint32_t version;uint8_t count;uint8_t group_count;SomfyDevice devices[DeviceRegistry::MAX_DEVICES];SomfyGroup groups[DeviceRegistry::MAX_GROUPS];};
struct LegacyDevice{char name[32];uint32_t address;uint16_t rolling_code;uint8_t key;bool enabled;};
struct LegacyStore{uint32_t version;uint8_t count;LegacyDevice devices[DeviceRegistry::MAX_DEVICES];};
}
bool DeviceRegistry::add(const SomfyDevice& d){
 if(!d.address||d.address>0xFFFFFF||(d.bit_length!=56&&d.bit_length!=80))return false;
 for(size_t i=0;i<count_;i++)if(devices_[i].address==d.address){SomfyDevice n=d;if(n.rolling_code<devices_[i].rolling_code)n.rolling_code=devices_[i].rolling_code;
 n.current_position=devices_[i].current_position;n.target_position=devices_[i].target_position;n.favourite_position=devices_[i].favourite_position;
 n.current_tilt=devices_[i].current_tilt;n.favourite_tilt=devices_[i].favourite_tilt;
 if(!n.linked_remote_count){memcpy(n.linked_remotes,devices_[i].linked_remotes,sizeof(n.linked_remotes));n.linked_remote_count=devices_[i].linked_remote_count;}devices_[i]=n;return true;}
 if(count_>=MAX_DEVICES)return false;devices_[count_++]=d;return true;
}
bool DeviceRegistry::add_group(const SomfyGroup&g){if(!g.address||g.address>0xFFFFFF||g.member_count>MAX_GROUP_MEMBERS)return false;
 for(size_t i=0;i<group_count_;i++)if(groups_[i].address==g.address){SomfyGroup n=g;if(n.rolling_code<groups_[i].rolling_code)n.rolling_code=groups_[i].rolling_code;groups_[i]=n;return true;}if(group_count_>=MAX_GROUPS)return false;groups_[group_count_++]=g;return true;}
bool DeviceRegistry::update_rolling_code(uint32_t a,uint16_t c){auto*d=find_mutable(a);if(!d)return false;d->rolling_code=c;return true;}
bool DeviceRegistry::increment_rolling_code(uint32_t a,uint16_t*c){auto*d=find_mutable(a);if(!d||!d->enabled||d->rolling_code==UINT16_MAX)return false;++d->rolling_code;if(c)*c=d->rolling_code;return true;}
const SomfyDevice*DeviceRegistry::find(uint32_t a)const{for(size_t i=0;i<count_;i++)if(devices_[i].address==a)return &devices_[i];return nullptr;}
SomfyDevice*DeviceRegistry::find_mutable(uint32_t a){for(size_t i=0;i<count_;i++)if(devices_[i].address==a)return &devices_[i];return nullptr;}
SomfyDevice*DeviceRegistry::find_by_remote(uint32_t a){for(size_t i=0;i<count_;i++)for(uint8_t j=0;j<devices_[i].linked_remote_count;j++)if(devices_[i].linked_remotes[j]==a)return &devices_[i];return nullptr;}
bool DeviceRegistry::increment_group_rolling_code(uint32_t a,uint16_t*c){auto*g=find_group_mutable(a);if(!g||!g->enabled||g->rolling_code==UINT16_MAX)return false;++g->rolling_code;if(c)*c=g->rolling_code;return true;}
const SomfyGroup*DeviceRegistry::find_group(uint32_t a)const{for(size_t i=0;i<group_count_;i++)if(groups_[i].address==a)return &groups_[i];return nullptr;}
SomfyGroup*DeviceRegistry::find_group_mutable(uint32_t a){for(size_t i=0;i<group_count_;i++)if(groups_[i].address==a)return &groups_[i];return nullptr;}
const SomfyGroup*DeviceRegistry::group_at(size_t i)const{return i<group_count_?&groups_[i]:nullptr;}
bool DeviceRegistry::link_remote(uint32_t a,uint32_t r){auto*d=find_mutable(a);if(!d||!r||r>0xFFFFFF)return false;for(uint8_t i=0;i<d->linked_remote_count;i++)if(d->linked_remotes[i]==r)return true;if(d->linked_remote_count>=7)return false;d->linked_remotes[d->linked_remote_count++]=r;return true;}
bool DeviceRegistry::unlink_remote(uint32_t a,uint32_t r){auto*d=find_mutable(a);if(!d)return false;for(uint8_t i=0;i<d->linked_remote_count;i++)if(d->linked_remotes[i]==r){for(uint8_t j=i+1;j<d->linked_remote_count;j++)d->linked_remotes[j-1]=d->linked_remotes[j];d->linked_remotes[--d->linked_remote_count]=0;return true;}return false;}
bool DeviceRegistry::load_nvs(){
 nvs_handle_t h;if(nvs_open(NVS_NAMESPACE,NVS_READONLY,&h)!=ESP_OK)return false;DeviceStore s{};size_t len=sizeof(s);esp_err_t r=nvs_get_blob(h,NVS_KEY,&s,&len);
 if(r==ESP_OK&&len==sizeof(s)&&s.version==STORE_VERSION&&s.count<=MAX_DEVICES&&s.group_count<=MAX_GROUPS){count_=s.count;group_count_=s.group_count;memcpy(devices_,s.devices,sizeof(devices_));memcpy(groups_,s.groups,sizeof(groups_));nvs_close(h);return true;}
 LegacyStore old{};len=sizeof(old);r=nvs_get_blob(h,NVS_KEY,&old,&len);
 if(r==ESP_OK&&len==sizeof(old)&&old.version==1&&old.count<=MAX_DEVICES){count_=old.count;group_count_=0;for(size_t i=0;i<count_;i++){auto&d=devices_[i];memset(&d,0,sizeof(d));strlcpy(d.name,old.devices[i].name,sizeof(d.name));d.address=old.devices[i].address;d.rolling_code=old.devices[i].rolling_code;d.key=old.devices[i].key;d.enabled=old.devices[i].enabled;}nvs_close(h);return true;}
 size_t n=0;if(nvs_get_str(h,NVS_JSON_KEY,nullptr,&n)!=ESP_OK||n==0||n>8192){nvs_close(h);return false;}std::string json(n,'\0');r=nvs_get_str(h,NVS_JSON_KEY,json.data(),&n);nvs_close(h);return r==ESP_OK&&import_json(json.c_str());
}
bool DeviceRegistry::save_nvs()const{
 nvs_handle_t h;if(nvs_open(NVS_NAMESPACE,NVS_READWRITE,&h)!=ESP_OK)return false;
 DeviceStore s{};s.version=STORE_VERSION;s.count=count_;s.group_count=group_count_;
 memcpy(s.devices,devices_,sizeof(devices_));memcpy(s.groups,groups_,sizeof(groups_));
 esp_err_t result=nvs_set_blob(h,NVS_KEY,&s,sizeof(s));
 if(result!=ESP_OK){nvs_close(h);return false;}
 JsonDocument doc;JsonArray list=doc["devices"].to<JsonArray>();
 for(size_t i=0;i<count_;i++){
  const auto&d=devices_[i];JsonObject o=list.add<JsonObject>();
  o["name"]=d.name;o["address"]=d.address;o["rolling_code"]=d.rolling_code;o["key"]=d.key;o["enabled"]=d.enabled;
  o["type"]=static_cast<uint8_t>(d.type);o["bit_length"]=d.bit_length;o["up_time_ms"]=d.up_time_ms;o["down_time_ms"]=d.down_time_ms;
  o["tilt_time_ms"]=d.tilt_time_ms;o["current_position"]=d.current_position;o["favourite_position"]=d.favourite_position;
  o["current_tilt"]=d.current_tilt;o["favourite_tilt"]=d.favourite_tilt;
  JsonArray rem=o["linked_remotes"].to<JsonArray>();for(uint8_t j=0;j<d.linked_remote_count;j++)rem.add(d.linked_remotes[j]);
 }
 JsonArray gl=doc["groups"].to<JsonArray>();
 for(size_t i=0;i<group_count_;i++){
  const auto&g=groups_[i];JsonObject o=gl.add<JsonObject>();o["name"]=g.name;o["address"]=g.address;o["key"]=g.key;
  o["rolling_code"]=g.rolling_code;o["enabled"]=g.enabled;JsonArray m=o["members"].to<JsonArray>();
  for(uint8_t j=0;j<g.member_count;j++)m.add(g.members[j]);
 }
 const size_t n=measureJson(doc)+1;
 if(n<=3500){
  std::string json(n,'\\0');const size_t written=serializeJson(doc,json.data(),n);
  if(written>0&&written<n)nvs_set_str(h,NVS_JSON_KEY,json.c_str());
 }
 const esp_err_t committed=nvs_commit(h);nvs_close(h);return committed==ESP_OK;
}
bool DeviceRegistry::import_json(const char*text){
 if(!text||!text[0])return false;return json::parse_json(std::string(text),[this](JsonObject root)->bool{
 JsonArray list=root["devices"].as<JsonArray>();if(list.isNull())return false;bool valid=true;
 for(JsonObject o:list){if(!o["name"].is<const char*>()||!o["address"].is<uint32_t>()){valid=false;continue;}SomfyDevice d{};strlcpy(d.name,o["name"].as<const char*>(),sizeof(d.name));d.address=o["address"].as<uint32_t>();
 if(o["rolling_code"].is<uint16_t>())d.rolling_code=o["rolling_code"].as<uint16_t>();if(o["key"].is<uint8_t>())d.key=o["key"].as<uint8_t>();if(o["enabled"].is<bool>())d.enabled=o["enabled"].as<bool>();
 if(o["type"].is<uint8_t>()&&o["type"].as<uint8_t>()<=4)d.type=static_cast<ShadeType>(o["type"].as<uint8_t>());if(o["bit_length"].is<uint8_t>())d.bit_length=o["bit_length"].as<uint8_t>();
 if(o["up_time_ms"].is<uint32_t>())d.up_time_ms=o["up_time_ms"].as<uint32_t>();if(o["down_time_ms"].is<uint32_t>())d.down_time_ms=o["down_time_ms"].as<uint32_t>();if(o["tilt_time_ms"].is<uint32_t>())d.tilt_time_ms=o["tilt_time_ms"].as<uint32_t>();
 if(o["current_position"].is<float>())d.current_position=o["current_position"].as<float>();if(o["favourite_position"].is<float>())d.favourite_position=o["favourite_position"].as<float>();if(o["current_tilt"].is<float>())d.current_tilt=o["current_tilt"].as<float>();if(o["favourite_tilt"].is<float>())d.favourite_tilt=o["favourite_tilt"].as<float>();
 JsonArray rem=o["linked_remotes"].as<JsonArray>();for(JsonVariant v:rem)if(d.linked_remote_count<7&&v.is<uint32_t>())d.linked_remotes[d.linked_remote_count++]=v.as<uint32_t>();if(!add(d))valid=false;}
 JsonArray groups=root["groups"].as<JsonArray>();for(JsonObject o:groups){if(!o["address"].is<uint32_t>()){valid=false;continue;}SomfyGroup g{};if(o["name"].is<const char*>())strlcpy(g.name,o["name"].as<const char*>(),sizeof(g.name));g.address=o["address"].as<uint32_t>();if(o["key"].is<uint8_t>())g.key=o["key"].as<uint8_t>();if(o["rolling_code"].is<uint16_t>())g.rolling_code=o["rolling_code"].as<uint16_t>();if(o["enabled"].is<bool>())g.enabled=o["enabled"].as<bool>();JsonArray m=o["members"].as<JsonArray>();for(JsonVariant v:m)if(g.member_count<MAX_GROUP_MEMBERS&&v.is<uint32_t>())g.members[g.member_count++]=v.as<uint32_t>();if(!add_group(g))valid=false;}return valid;});
}
}}}
