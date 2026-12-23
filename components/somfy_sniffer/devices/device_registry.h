#pragma once

#include <cstddef>
#include <cstdint>

namespace esphome {
namespace somfy_sniffer {
namespace devices {

struct SomfyDevice {
  char name[32]{};
  uint32_t address{0};
  uint16_t rolling_code{0};
  bool enabled{true};
};

class DeviceRegistry {
 public:
  static constexpr size_t MAX_DEVICES = 16;

  bool add(const SomfyDevice &device);
  bool update_rolling_code(uint32_t address, uint16_t rolling_code);
  const SomfyDevice *find(uint32_t address) const;
  size_t size() const { return count_; }

  // Persistence contract: NVS is authoritative at runtime. JSON import/export
  // is the portable backup format. A counter must be committed before RF TX.
  bool load_nvs();
  bool save_nvs() const;
  bool import_json(const char *json);
  bool export_json(char *buffer, size_t capacity) const;

 private:
  SomfyDevice devices_[MAX_DEVICES]{};
  size_t count_{0};
};

}  // namespace devices
}  // namespace somfy_sniffer
}  // namespace esphome
