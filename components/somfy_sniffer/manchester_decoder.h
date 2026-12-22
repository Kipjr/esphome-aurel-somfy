#pragma once

#include <cstddef>
#include <cstdint>

class ManchesterDecoder {
 public:
  ManchesterDecoder(uint8_t *bytes, size_t bytes_size) : bytes_(bytes), bytes_size_(bytes_size) {
    init(true, false);
  }

  void init(bool next_bit, bool second_pulse) {
    next_bit_ = next_bit;
    second_pulse_ = second_pulse;
    byte_idx_ = 0;
    bit_idx_ = 0;
    if (bytes_size_ > 0) {
      bytes_[0] = 0;
    }
  }

  void add_short_pulse() {
    if (second_pulse_) {
      store_bit();
      second_pulse_ = false;
    } else {
      second_pulse_ = true;
    }
  }

  bool add_long_pulse() {
    if (!second_pulse_) {
      return false;
    }
    store_bit();
    next_bit_ = !next_bit_;
    return true;
  }

  bool is_last_bit() const {
    return byte_idx_ == bytes_size_ - 1 && bit_idx_ == 7;
  }

  bool completed() const {
    return byte_idx_ == bytes_size_ && bit_idx_ == 0;
  }

  void store_bit() {
    if (byte_idx_ >= bytes_size_) {
      return;
    }
    bytes_[byte_idx_] <<= 1;
    bytes_[byte_idx_] |= next_bit_;
    if (++bit_idx_ == 8) {
      ++byte_idx_;
      bit_idx_ = 0;
      if (byte_idx_ < bytes_size_) {
        bytes_[byte_idx_] = 0;
      }
    }
  }

 private:
  bool second_pulse_{false};
  bool next_bit_{false};
  uint8_t *bytes_;
  size_t bytes_size_;
  size_t byte_idx_{0};
  size_t bit_idx_{0};
};
