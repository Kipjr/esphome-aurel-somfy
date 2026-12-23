#pragma once

#include <cstdint>

#include "frame.h"
#include "manchester_decoder.h"

class Receiver {
 public:
  Receiver();
  void pulse(int pulse);
  bool hasFrame() const;
  bool storeFrame(Frame *output);
  void reset();

 private:
  enum State : uint8_t {
    ST_HW_SYNC1,
    ST_HW_SYNC2,
    ST_HW_SYNC3,
    ST_HW_SYNC4,
    ST_SW_SYNC1,
    ST_SW_SYNC2,
    ST_PAYLOAD,
    ST_DONE
  };

  void hw_sync_pulse(int pulse);
  void sw_sync_pulse1(int pulse);
  void sw_sync_pulse2(int pulse);
  void payload_pulse(int pulse);
  bool is_long_pulse(int pulse) const;
  bool is_short_pulse(int pulse) const;
  void deobfuscate();
  bool has_valid_checksum() const;

  State state_{ST_HW_SYNC1};
  uint8_t bytes_[FRAME_SIZE]{};
  ManchesterDecoder decoder_;
};
