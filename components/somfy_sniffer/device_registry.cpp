#include "device_registry.h"

#include <cstring>
#include <string>

#include "esphome/components/json/json_util.h"
#include "nvs.h"

namespace esphome { namespace somfy_sniffer { namespace devices {
namespace {
constexpr uint32_t STORE_VERSION = 1;
constexpr char NVS_NAMESPACE[] = "somfy_rts";
constexpr char NVS_KEY[] = "devices";
constexpr char NVS_JSON_KEY[] = "devices_json";
struct DeviceStore {
  uint32_t version;
  uint8_t count;
  SomfyDevice devices[DeviceRegistry::MAX_DEVICES];
};
}  // namespace

bool DeviceRegistry::add(const SomfyDevice &device) {
  if (device.address == 0 || device.address > 0xFFFFFF) return false;
  for (size_t i = 0; i < count_; i++) {
    if (devices_[i].address == device.address) {
      const uint16_t current = devices_[i].rolling_code;
      devices_[i] = device;
      if (device.rolling_code < current) devices_[i].rolling_code = current;
      return true;
    }
  }
  if (count_ >= MAX_DEVICES) return false;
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
      if (devices_[i].rolling_code == UINT16_MAX) return false;
      devices_[i].rolling_code++;
      if (rolling_code != nullptr) *rolling_code = devices_[i].rolling_code;
      return true;
    }
  }
  return false;
}

const SomfyDevice *DeviceRegistry::find(uint32_t address) const {
  for (size_t i = 0; i < count_; i++) {
    if (devices_[i].address == address) return &devices_[i];
  }
  return nullptr;
}

bool DeviceRegistry::load_nvs() {
  nvs_handle_t handle;
  if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) return false;

  DeviceStore store{};
  size_t length = sizeof(store);
  const esp_err_t result = nvs_get_blob(handle, NVS_KEY, &store, &length);
  if (result == ESP_OK && length == sizeof(store) && store.version == STORE_VERSION &&
      store.count <= MAX_DEVICES) {
    count_ = store.count;
    memcpy(devices_, store.devices, sizeof(devices_));
    nvs_close(handle);
    return true;
  }

  size_t json_length = 0;
  if (nvs_get_str(handle, NVS_JSON_KEY, nullptr, &json_length) != ESP_OK ||
      json_length == 0 || json_length > 4096) {
    nvs_close(handle);
    return false;
  }

  std::string json(json_length, '\0');
  const esp_err_t json_result = nvs_get_str(handle, NVS_JSON_KEY, json.data(), &json_length);
  nvs_close(handle);
  if (json_result != ESP_OK) return false;
  return import_json(json.c_str());
}

bool DeviceRegistry::save_nvs() const {
  nvs_handle_t handle;
  if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK) return false;

  DeviceStore store{};
  store.version = STORE_VERSION;
  store.count = static_cast<uint8_t>(count_);
  memcpy(store.devices, devices_, sizeof(devices_));
  esp_err_t result = nvs_set_blob(handle, NVS_KEY, &store, sizeof(store));

  JsonDocument document;
  JsonArray list = document["devices"].to<JsonArray>();
  for (size_t i = 0; i < count_; i++) {
    JsonObject item = list.add<JsonObject>();
    item["name"] = devices_[i].name;
    item["address"] = devices_[i].address;
    item["rolling_code"] = devices_[i].rolling_code;
    item["key"] = devices_[i].key;
    item["enabled"] = devices_[i].enabled;
  }

  const size_t json_length = measureJson(document) + 1;
  std::string json(json_length, '\0');
  const size_t written = serializeJson(document, json.data(), json_length);
  if (written == 0 || written >= json_length) {
    result = ESP_FAIL;
  } else if (result == ESP_OK) {
    result = nvs_set_str(handle, NVS_JSON_KEY, json.c_str());
  }

  const esp_err_t committed = result == ESP_OK ? nvs_commit(handle) : result;
  nvs_close(handle);
  return committed == ESP_OK;
}

bool DeviceRegistry::import_json(const char *json) {
  if (json == nullptr || json[0] == '\0') return false;

  return json::parse_json(std::string(json), [this](JsonObject root) -> bool {
    JsonArray list = root["devices"].as<JsonArray>();
    if (list.isNull()) return false;

    bool valid = true;
    for (JsonObject item : list) {
      if (!item["name"].is<const char *>() || !item["address"].is<uint32_t>() ||
          !item["rolling_code"].is<uint16_t>()) {
        valid = false;
        continue;
      }

      SomfyDevice device{};
      strlcpy(device.name, item["name"].as<const char *>(), sizeof(device.name));
      device.address = item["address"].as<uint32_t>();
      device.rolling_code = item["rolling_code"].as<uint16_t>();
      if (item["key"].is<uint8_t>()) device.key = item["key"].as<uint8_t>();
      if (item["enabled"].is<bool>()) device.enabled = item["enabled"].as<bool>();
      if (!add(device)) valid = false;
    }
    return valid;
  });
}

}}}  // namespace esphome::somfy_sniffer::devices
