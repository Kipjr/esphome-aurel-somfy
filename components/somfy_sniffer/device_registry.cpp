#include "device_registry.h"

#include <cstring>

#include "cJSON.h"
#include "nvs.h"

namespace esphome {
namespace somfy_sniffer {
namespace devices {

namespace {
constexpr uint32_t STORE_VERSION = 1;
constexpr char NVS_NAMESPACE[] = "somfy_rts";
constexpr char NVS_KEY[] = "devices";
struct DeviceStore {
  uint32_t version;
  uint8_t count;
  SomfyDevice devices[DeviceRegistry::MAX_DEVICES];
};
}  // namespace

bool DeviceRegistry::add(const SomfyDevice &device) {
  if (device.address == 0 || device.address > 0xFFFFFF)
    return false;
  for (size_t i = 0; i < count_; i++) {
    if (devices_[i].address == device.address) {
      const uint16_t current = devices_[i].rolling_code;
      devices_[i] = device;
      if (device.rolling_code < current)
        devices_[i].rolling_code = current;
      return true;
    }
  }
  if (count_ >= MAX_DEVICES)
    return false;
  devices_[count_++] = device;
  return true;
}

bool DeviceRegistry::update_rolling_code(uint32_t address, uint16_t rolling_code) {
  for (size_t i = 0; i < count_; i++) {
    if (devices_[i].address == address) {
      devices_[i].rolling_code = rolling_code;
      return true;
    }
  }
  return false;
}

bool DeviceRegistry::increment_rolling_code(uint32_t address, uint16_t *rolling_code) {
  for (size_t i = 0; i < count_; i++) {
    if (devices_[i].address == address && devices_[i].enabled) {
      devices_[i].rolling_code++;
      if (rolling_code != nullptr)
        *rolling_code = devices_[i].rolling_code;
      return true;
    }
  }
  return false;
}

const SomfyDevice *DeviceRegistry::find(uint32_t address) const {
  for (size_t i = 0; i < count_; i++) {
    if (devices_[i].address == address)
      return &devices_[i];
  }
  return nullptr;
}

bool DeviceRegistry::load_nvs() {
  nvs_handle_t handle;
  if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
    return false;
  DeviceStore store{};
  size_t length = sizeof(store);
  const esp_err_t result = nvs_get_blob(handle, NVS_KEY, &store, &length);
  nvs_close(handle);
  if (result != ESP_OK || length != sizeof(store) || store.version != STORE_VERSION ||
      store.count > MAX_DEVICES)
    return false;
  count_ = store.count;
  memcpy(devices_, store.devices, sizeof(devices_));
  return true;
}

bool DeviceRegistry::save_nvs() const {
  nvs_handle_t handle;
  if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK)
    return false;
  DeviceStore store{};
  store.version = STORE_VERSION;
  store.count = static_cast<uint8_t>(count_);
  memcpy(store.devices, devices_, sizeof(devices_));
  const esp_err_t result = nvs_set_blob(handle, NVS_KEY, &store, sizeof(store));
  const esp_err_t commit_result = result == ESP_OK ? nvs_commit(handle) : result;
  nvs_close(handle);
  return commit_result == ESP_OK;
}

bool DeviceRegistry::import_json(const char *json) {
  if (json == nullptr || json[0] == '\0')
    return false;
  cJSON *root = cJSON_Parse(json);
  if (root == nullptr)
    return false;
  cJSON *list = cJSON_GetObjectItemCaseSensitive(root, "devices");
  if (!cJSON_IsArray(list)) {
    cJSON_Delete(root);
    return false;
  }

  bool valid = true;
  cJSON *item = nullptr;
  cJSON_ArrayForEach(item, list) {
    cJSON *name = cJSON_GetObjectItemCaseSensitive(item, "name");
    cJSON *address = cJSON_GetObjectItemCaseSensitive(item, "address");
    cJSON *rolling = cJSON_GetObjectItemCaseSensitive(item, "rolling_code");
    cJSON *key = cJSON_GetObjectItemCaseSensitive(item, "key");
    cJSON *enabled = cJSON_GetObjectItemCaseSensitive(item, "enabled");
    if (!cJSON_IsString(name) || !cJSON_IsNumber(address) || !cJSON_IsNumber(rolling)) {
      valid = false;
      continue;
    }
    SomfyDevice device{};
    strncpy(device.name, name->valuestring, sizeof(device.name) - 1);
    device.address = static_cast<uint32_t>(address->valuedouble);
    device.rolling_code = static_cast<uint16_t>(rolling->valuedouble);
    if (cJSON_IsNumber(key))
      device.key = static_cast<uint8_t>(key->valueint);
    if (cJSON_IsBool(enabled))
      device.enabled = cJSON_IsTrue(enabled);
    if (!add(device))
      valid = false;
  }
  cJSON_Delete(root);
  return valid;
}

}  // namespace devices
}  // namespace somfy_sniffer
}  // namespace esphome
