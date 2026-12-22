#include "receiver.h"

Receiver::Receiver() : decoder_(bytes_, sizeof(bytes_)) {
  reset();
}

void Receiver::pulse(int pulse) {
  switch (state_) {
    case ST_HW_SYNC1:
    case ST_HW_SYNC2:
    case ST_HW_SYNC3:
    case ST_HW_SYNC4:
      hw_sync_pulse(pulse);
      break;
    case ST_SW_SYNC1:
      sw_sync_pulse1(pulse);
      break;
    case ST_SW_SYNC2:
      sw_sync_pulse2(pulse);
      break;
    case ST_PAYLOAD:
      payload_pulse(pulse);
      break;
    case ST_DONE:
      break;
  }
}

bool Receiver::hasFrame() const {
  return state_ == ST_DONE;
}

bool Receiver::storeFrame(Frame *output) {
  if (output == nullptr || !hasFrame() || !has_valid_checksum()) {
    return false;
  }
  output->controlCode = bytes_[1] >> 4;
  output->rollingCode = (static_cast<uint16_t>(bytes_[2]) << 8) | bytes_[3];
  output->address = (static_cast<uint32_t>(bytes_[4]) << 16) |
                    (static_cast<uint32_t>(bytes_[5]) << 8) | bytes_[6];
  return true;
}

void Receiver::reset() {
  state_ = ST_HW_SYNC1;
  for (auto &byte : bytes_) {
    byte = 0;
  }
  decoder_.init(true, false);
}

void Receiver::hw_sync_pulse(int pulse) {
  if (pulse > 1792 && pulse < 3328) {
    state_ = static_cast<State>(state_ + 1);
  } else {
    reset();
  }
}

void Receiver::sw_sync_pulse1(int pulse) {
  if (pulse > 3136 && pulse < 5824) {
    state_ = ST_SW_SYNC2;
  } else {
    reset();
  }
}

void Receiver::sw_sync_pulse2(int pulse) {
  if (is_long_pulse(pulse)) {
    decoder_.init(true, true);
    state_ = ST_PAYLOAD;
  } else if (is_short_pulse(pulse)) {
    decoder_.init(false, false);
    state_ = ST_PAYLOAD;
  } else {
    reset();
  }
}

void Receiver::payload_pulse(int pulse) {
  if (is_long_pulse(pulse)) {
    if (!decoder_.add_long_pulse()) {
      reset();
      return;
    }
  } else if (is_short_pulse(pulse)) {
    decoder_.add_short_pulse();
  } else {
    reset();
    return;
  }

  // The final bit is known from the preceding pulse; do not require a final edge.
  if (decoder_.is_last_bit()) {
    decoder_.store_bit();
  }
  if (decoder_.completed()) {
    deobfuscate();
    state_ = ST_DONE;
  }
}

bool Receiver::is_long_pulse(int pulse) const {
  return pulse > 896 && pulse < 1664;
}

bool Receiver::is_short_pulse(int pulse) const {
  return pulse > 448 && pulse < 832;
}

void Receiver::deobfuscate() {
  for (size_t i = FRAME_SIZE - 1; i > 0; --i) {
    bytes_[i] ^= bytes_[i - 1];
  }
}

bool Receiver::has_valid_checksum() const {
  uint8_t checksum = 0;
  for (size_t i = 0; i < FRAME_SIZE; ++i) {
    checksum ^= bytes_[i] ^ (bytes_[i] >> 4);
  }
  return (checksum & 0x0F) == 0;
}
