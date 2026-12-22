#include "somfy_sniffer.h"

#include "esphome/core/log.h"

namespace esphome {
namespace somfy_sniffer {

static const char *const TAG = "somfy_sniffer";

void SomfySniffer::setup() {
  if (enable_pin_ == nullptr || data_out_pin_ == nullptr || data_in_pin_ == nullptr || tx_rx_pin_ == nullptr ||
      address_sensor_ == nullptr || control_code_sensor_ == nullptr || rolling_code_sensor_ == nullptr) {
    ESP_LOGE(TAG, "Required pin or sensor is not configured");
    this->mark_failed();
    return;
  }

  // RFLink32 IO1 (ACT) drives the Aurel ENABLE input. HIGH enables the module.
  setup_output_pin(enable_pin_, true);
  // TX/RX LOW selects receive mode; DATA IN LOW prevents transmission.
  setup_output_pin(data_in_pin_, false);
  setup_output_pin(tx_rx_pin_, false);
  data_out_pin_->setup();

  last_edge_us_ = micros();
  data_out_pin_->attach_interrupt(&SomfySniffer::gpio_intr, this, gpio::INTERRUPT_ANY_EDGE);
  ESP_LOGI(TAG, "Somfy RTS receiver started; Aurel ENABLE active, receiver mode selected");
}

void IRAM_ATTR SomfySniffer::gpio_intr(SomfySniffer *arg) {
  const uint32_t now = micros();
  const uint32_t duration = now - arg->last_edge_us_;
  arg->last_edge_us_ = now;

  const uint8_t head = arg->queue_head_;
  const uint8_t next = (head + 1) & QUEUE_MASK;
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
    receiver_.pulse(static_cast<int>(duration));

    if (receiver_.hasFrame()) {
      if (receiver_.storeFrame(&frame_)) {
        ESP_LOGI(TAG, "Somfy RTS frame received: address=0x%06X control=%u rolling_code=%u",
                 static_cast<unsigned>(frame_.address),
                 static_cast<unsigned>(frame_.controlCode),
                 static_cast<unsigned>(frame_.rollingCode));
        address_sensor_->publish_state(frame_.address);
        control_code_sensor_->publish_state(frame_.controlCode);
        rolling_code_sensor_->publish_state(frame_.rollingCode);
      }
      receiver_.reset();
    }
  }
}

void SomfySniffer::dump_config() {
  ESP_LOGCONFIG(TAG, "Somfy RTS receiver:");
  LOG_PIN("  ENABLE / ACT: ", enable_pin_);
  LOG_PIN("  DATA OUT: ", data_out_pin_);
  LOG_PIN("  DATA IN: ", data_in_pin_);
  LOG_PIN("  TX/RX: ", tx_rx_pin_);
  LOG_SENSOR("", "Address", address_sensor_);
  LOG_SENSOR("", "Control code", control_code_sensor_);
  LOG_SENSOR("", "Rolling code", rolling_code_sensor_);
}

}  // namespace somfy_sniffer
}  // namespace esphome
