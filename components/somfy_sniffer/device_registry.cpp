#include "device_registry.h"

#include <cstring>

#include "cJSON.h"
#include "nvs.h"

namespace esphome { namespace somfy_sniffer { namespace devices {
namespace {
constexpr uint32_t STORE_VERSION=1;
constexpr char NVS_NAMESPACE[]="somfy_rts";
constexpr char NVS_KEY[]="devices";
constexpr char NVS_JSON_KEY[]="devices_json";
struct DeviceStore { uint32_t version; uint8_t count; SomfyDevice devices[DeviceRegistry::MAX_DEVICES]; };
}

bool DeviceRegistry::add(const SomfyDevice &device) {
  if (device.address==0 || device.address>0xFFFFFF) return false;
  for (size_t i=0;i<count_;i++) if (devices_[i].address==device.address) {
    const uint16_t current=devices_[i].rolling_code; devices_[i]=device;
    if (device.rolling_code<current) devices_[i].rolling_code=current;
    return true;
  }
  if (count_>=MAX_DEVICES) return false;
  devices_[count_++]=device; return true;
}
bool DeviceRegistry::update_rolling_code(uint32_t address,uint16_t rolling_code) {
  for (size_t i=0;i<count_;i++) if (devices_[i].address==address) {devices_[i].rolling_code=rolling_code;return true;}
  return false;
}
bool DeviceRegistry::increment_rolling_code(uint32_t address,uint16_t *rolling_code) {
  for (size_t i=0;i<count_;i++) if (devices_[i].address==address && devices_[i].enabled) {
    if (devices_[i].rolling_code==UINT16_MAX) return false;
    devices_[i].rolling_code++;
    if (rolling_code) *rolling_code=devices_[i].rolling_code;
    return true;
  }
  return false;
}
const SomfyDevice *DeviceRegistry::find(uint32_t address) const {
  for (size_t i=0;i<count_;i++) if (devices_[i].address==address) return &devices_[i];
  return nullptr;
}

bool DeviceRegistry::load_nvs() {
  nvs_handle_t handle;
  if (nvs_open(NVS_NAMESPACE,NVS_READONLY,&handle)!=ESP_OK) return false;
  DeviceStore store{}; size_t length=sizeof(store);
  const esp_err_t result=nvs_get_blob(handle,NVS_KEY,&store,&length);
  if (result==ESP_OK && length==sizeof(store) && store.version==STORE_VERSION && store.count<=MAX_DEVICES) {
    count_=store.count; memcpy(devices_,store.devices,sizeof(devices_)); nvs_close(handle); return true;
  }
  size_t json_length=0;
  if (nvs_get_str(handle,NVS_JSON_KEY,nullptr,&json_length)!=ESP_OK || json_length==0 || json_length>4096) {
    nvs_close(handle); return false;
  }
  char *json=new char[json_length];
  const esp_err_t json_result=nvs_get_str(handle,NVS_JSON_KEY,json,&json_length);
  nvs_close(handle);
  const bool imported=json_result==ESP_OK && import_json(json);
  delete[] json;
  return imported;
}

bool DeviceRegistry::save_nvs() const {
  nvs_handle_t handle;
  if (nvs_open(NVS_NAMESPACE,NVS_READWRITE,&handle)!=ESP_OK) return false;
  DeviceStore store{}; store.version=STORE_VERSION; store.count=static_cast<uint8_t>(count_);
  memcpy(store.devices,devices_,sizeof(devices_));
  esp_err_t result=nvs_set_blob(handle,NVS_KEY,&store,sizeof(store));

  cJSON *root=cJSON_CreateObject();
  cJSON *list=cJSON_CreateArray();
  if (!root || !list) { if(root)cJSON_Delete(root); if(list)cJSON_Delete(list); nvs_close(handle); return false; }
  cJSON_AddItemToObject(root,"devices",list);
  for (size_t i=0;i<count_;i++) {
    cJSON *item=cJSON_CreateObject();
    if (!item) { result=ESP_FAIL; break; }
    cJSON_AddStringToObject(item,"name",devices_[i].name);
    cJSON_AddNumberToObject(item,"address",devices_[i].address);
    cJSON_AddNumberToObject(item,"rolling_code",devices_[i].rolling_code);
    cJSON_AddNumberToObject(item,"key",devices_[i].key);
    cJSON_AddBoolToObject(item,"enabled",devices_[i].enabled);
    cJSON_AddItemToArray(list,item);
  }
  char *json=cJSON_PrintUnformatted(root);
  if (result==ESP_OK && json==nullptr) result=ESP_FAIL;
  if (result==ESP_OK) result=nvs_set_str(handle,NVS_JSON_KEY,json);
  if (json) cJSON_free(json);
  cJSON_Delete(root);
  const esp_err_t committed=result==ESP_OK?nvs_commit(handle):result;
  nvs_close(handle);
  return committed==ESP_OK;
}

bool DeviceRegistry::import_json(const char *json) {
  if (!json || !json[0]) return false;
  cJSON *root=cJSON_Parse(json); if (!root) return false;
  cJSON *list=cJSON_GetObjectItemCaseSensitive(root,"devices");
  if (!cJSON_IsArray(list)) {cJSON_Delete(root);return false;}
  bool valid=true; cJSON *item=nullptr;
  cJSON_ArrayForEach(item,list) {
    cJSON *name=cJSON_GetObjectItemCaseSensitive(item,"name");
    cJSON *address=cJSON_GetObjectItemCaseSensitive(item,"address");
    cJSON *rolling=cJSON_GetObjectItemCaseSensitive(item,"rolling_code");
    cJSON *key=cJSON_GetObjectItemCaseSensitive(item,"key");
    cJSON *enabled=cJSON_GetObjectItemCaseSensitive(item,"enabled");
    if (!cJSON_IsString(name)||!cJSON_IsNumber(address)||!cJSON_IsNumber(rolling)) {valid=false;continue;}
    SomfyDevice device{}; strncpy(device.name,name->valuestring,sizeof(device.name)-1);
    device.address=static_cast<uint32_t>(address->valuedouble);
    device.rolling_code=static_cast<uint16_t>(rolling->valuedouble);
    if(cJSON_IsNumber(key)) device.key=static_cast<uint8_t>(key->valueint);
    if(cJSON_IsBool(enabled)) device.enabled=cJSON_IsTrue(enabled);
    if(!add(device)) valid=false;
  }
  cJSON_Delete(root); return valid;
}
}}}
