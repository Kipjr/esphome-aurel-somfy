#include "somfy_sniffer.h"

#include <string>

#include "esphome/components/json/json_util.h"
#include "esphome/core/log.h"
#include "somfy_rts.h"

namespace esphome { namespace somfy_sniffer {
static const char *const TAG = "somfy_sniffer";
static constexpr uint32_t HALF_BIT = 604, WAKEUP_MARK = 9415, WAKEUP_SPACE = 89565,
                          HW_SYNC = 2560, SW_SYNC_MARK = 4550;

void SomfySniffer::setup() {
  if (!enable_pin_ || !data_out_pin_ || !data_in_pin_ || !tx_rx_pin_ || !address_sensor_ ||
      !control_code_sensor_ || !rolling_code_sensor_) {
    ESP_LOGE(TAG, "Required pin or sensor is not configured");
    mark_failed();
    return;
  }

  const bool config_valid = json::parse_json(json_config_, [this](JsonObject root) -> bool {
    JsonObject radio_cfg = root["radio"].as<JsonObject>();
    if (radio_cfg["transmit_enabled"].is<bool>())
      transmit_enabled_ = radio_cfg["transmit_enabled"].as<bool>();

    JsonObject debug_cfg = root["debug"].as<JsonObject>();
    if (debug_cfg["raw_rf"].is<bool>())
      raw_rf_ = debug_cfg["raw_rf"].as<bool>();

    JsonObject signal_cfg = root["signal"].as<JsonObject>();
    if (signal_cfg["minimum_pulse_us"].is<uint32_t>())
      minimum_pulse_us_ = signal_cfg["minimum_pulse_us"].as<uint32_t>();
    if (signal_cfg["maximum_pulse_us"].is<uint32_t>())
      maximum_pulse_us_ = signal_cfg["maximum_pulse_us"].as<uint32_t>();

    return true;
  });
  if (!config_valid) {
    ESP_LOGE(TAG, "Invalid JSON configuration");
    mark_failed();
    return;
  }

  const bool loaded = registry_.load_nvs();
  if (registry_.import_json(json_config_.c_str())) {
    if (!loaded || registry_.size() > 0) {
      if (!registry_.save_nvs()) ESP_LOGE(TAG, "Could not persist device registry to NVS");
    }
  } else {
    ESP_LOGW(TAG, "No devices imported from JSON; NVS entries remain available");
  }

  radio_.set_pins(enable_pin_, data_in_pin_, tx_rx_pin_);
  if (!radio_.begin()) {
    ESP_LOGE(TAG, "Aurel radio initialization failed");
    mark_failed();
    return;
  }
  data_out_pin_->setup();
  last_edge_us_ = micros();
  data_out_pin_->attach_interrupt(&SomfySniffer::gpio_intr, this, gpio::INTERRUPT_ANY_EDGE);
  ESP_LOGI(TAG, "Aurel RTX-MID-3V ready at 433.42 MHz; TX %s; devices=%u",
           transmit_enabled_ ? "enabled" : "disabled", static_cast<unsigned>(registry_.size()));
}

void IRAM_ATTR SomfySniffer::gpio_intr(SomfySniffer *arg) {
  const uint32_t now = micros(), duration = now - arg->last_edge_us_;
  arg->last_edge_us_ = now;
  const uint8_t head = arg->queue_head_, next = (head + 1) & QUEUE_MASK;
  if (next != arg->queue_tail_) {
    arg->pulse_queue_[head] = duration;
    arg->queue_head_ = next;
  }
}

void SomfySniffer::loop() {
  while (queue_tail_ != queue_head_) {
    const uint8_t tail = queue_tail_;
    const uint32_t duration = pulse_queue_[tail];
    queue_tail_ = (tail + 1) & QUEUE_MASK;
    if (raw_rf_) ESP_LOGD(TAG, "RAW pulse duration_us=%u", static_cast<unsigned>(duration));
    if (duration < minimum_pulse_us_ || duration > maximum_pulse_us_) continue;
    receiver_.pulse(static_cast<int>(duration));
    if (receiver_.hasFrame()) {
      if (receiver_.storeFrame(&frame_)) {
        ESP_LOGI(TAG, "Somfy RTS frame received: address=0x%06X control=%u rolling_code=%u",
                 static_cast<unsigned>(frame_.address), static_cast<unsigned>(frame_.controlCode),
                 static_cast<unsigned>(frame_.rollingCode));
        address_sensor_->publish_state(frame_.address);
        control_code_sensor_->publish_state(frame_.controlCode);
        rolling_code_sensor_->publish_state(frame_.rollingCode);
      } else {
        ESP_LOGW(TAG, "Somfy frame candidate rejected: checksum failure");
      }
      receiver_.reset();
    }
  }
}

bool SomfySniffer::send_command(uint32_t address, uint8_t command) {
  if (!transmit_enabled_) {
    ESP_LOGE(TAG, "Transmission is disabled in JSON configuration");
    return false;
  }
  if (command > 0x0F) {
    ESP_LOGE(TAG, "Invalid Somfy RTS command: %u", command);
    return false;
  }
  const devices::SomfyDevice *configured = registry_.find(address);
  if (!configured || !configured->enabled) {
    ESP_LOGE(TAG, "Unknown or disabled device address=0x%06X", static_cast<unsigned>(address));
    return false;
  }

  uint16_t rolling = 0;
  if (!registry_.increment_rolling_code(address, &rolling) || !registry_.save_nvs()) {
    ESP_LOGE(TAG, "Rolling-code persistence failed; TX aborted");
    return false;
  }
  const devices::SomfyDevice *device = registry_.find(address);
  protocols::SomfyRtsFrame frame{};
  frame.key = device->key;
  frame.command = command;
  frame.rolling_code = rolling;
  frame.address = address;
  uint8_t payload[7]{};
  if (!protocols::SomfyRtsProtocol::encode(frame, payload)) {
    ESP_LOGE(TAG, "RTS encoding failed");
    return false;
  }
  ESP_LOGI(TAG, "Transmitting Somfy RTS: address=0x%06X command=%u rolling_code=%u",
           static_cast<unsigned>(address), command, static_cast<unsigned>(rolling));
  transmit_payload_(payload);
  return true;
}

void SomfySniffer::transmit_payload_(const uint8_t payload[7]) {
  radio_.set_mode(radio::Mode::TRANSMIT);
  auto mark = [this](uint32_t us) { radio_.write_level(true); delayMicroseconds(us); };
  auto space = [this](uint32_t us) { radio_.write_level(false); delayMicroseconds(us); };
  mark(WAKEUP_MARK);
  space(WAKEUP_SPACE);
  for (uint8_t i = 0; i < 2; i++) {
    mark(HW_SYNC);
    space(HW_SYNC);
  }
  mark(SW_SYNC_MARK);
  space(HALF_BIT);
  for (uint8_t byte_index = 0; byte_index < 7; byte_index++) {
    const uint8_t byte = payload[byte_index];
    for (int8_t bit = 7; bit >= 0; bit--) {
      if (byte & (1U << bit)) {
        space(HALF_BIT);
        mark(HALF_BIT);
      } else {
        mark(HALF_BIT);
        space(HALF_BIT);
      }
    }
  }
  radio_.end_transmission();
  receiver_.reset();
  queue_tail_ = queue_head_;
  last_edge_us_ = micros();
}

void SomfySniffer::dump_config() {
  ESP_LOGCONFIG(TAG, "Somfy RTS / Aurel RFLink component:");
  LOG_PIN("  ENABLE / ACT: ", enable_pin_);
  LOG_PIN("  DATA OUT: ", data_out_pin_);
  LOG_PIN("  DATA IN: ", data_in_pin_);
  LOG_PIN("  TX/RX: ", tx_rx_pin_);
  LOG_SENSOR("", "Address", address_sensor_);
  LOG_SENSOR("", "Control code", control_code_sensor_);
  LOG_SENSOR("", "Rolling code", rolling_code_sensor_);
  ESP_LOGCONFIG(TAG, "  Transmit enabled: %s", YESNO(transmit_enabled_));
  ESP_LOGCONFIG(TAG, "  Raw RF diagnostics: %s", YESNO(raw_rf_));
  ESP_LOGCONFIG(TAG, "  Configured devices: %u", static_cast<unsigned>(registry_.size()));
}
}}
