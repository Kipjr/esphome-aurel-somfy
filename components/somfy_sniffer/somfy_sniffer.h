#pragma once
#include <cstdint>
#include <string>
#include "esphome/core/component.h"
#include "esphome/core/gpio.h"
#include "esphome/core/gpio_pin.h"
#include "esphome/core/hal.h"
#include "esphome/components/sensor/sensor.h"
#include "device_registry.h"
#include "aurel_driver.h"
#include "receiver.h"
namespace esphome { namespace somfy_sniffer {
class SomfySniffer final : public Component {
 public:
  void set_enable_pin(GPIOPin *pin) { enable_pin_=pin; }
  void set_data_out_pin(InternalGPIOPin *pin) { data_out_pin_=pin; }
  void set_data_in_pin(GPIOPin *pin) { data_in_pin_=pin; }
  void set_tx_rx_pin(GPIOPin *pin) { tx_rx_pin_=pin; }
  void set_address_sensor(sensor::Sensor *sensor) { address_sensor_=sensor; }
  void set_control_code_sensor(sensor::Sensor *sensor) { control_code_sensor_=sensor; }
  void set_rolling_code_sensor(sensor::Sensor *sensor) { rolling_code_sensor_=sensor; }
  void set_json_config(const std::string &value) { json_config_=value; }
  bool send_command(uint32_t address, uint8_t command);
  void setup() override; void loop() override; void dump_config() override;
 protected:
  static void IRAM_ATTR gpio_intr(SomfySniffer *arg);
  void transmit_payload_(const uint8_t payload[7]);
  static constexpr uint8_t QUEUE_SIZE=64, QUEUE_MASK=QUEUE_SIZE-1;
  GPIOPin *enable_pin_{nullptr}; InternalGPIOPin *data_out_pin_{nullptr};
  GPIOPin *data_in_pin_{nullptr}; GPIOPin *tx_rx_pin_{nullptr};
  sensor::Sensor *address_sensor_{nullptr}; sensor::Sensor *control_code_sensor_{nullptr};
  sensor::Sensor *rolling_code_sensor_{nullptr};
  volatile uint32_t pulse_queue_[QUEUE_SIZE]{}; volatile uint8_t queue_head_{0}, queue_tail_{0};
  volatile uint32_t last_edge_us_{0};
  Receiver receiver_; Frame frame_{}; radio::AurelDriver radio_; devices::DeviceRegistry registry_;
  std::string json_config_; bool raw_rf_{false}, transmit_enabled_{false};
  uint32_t minimum_pulse_us_{100}, maximum_pulse_us_{120000};
};
}}
