#include "somfy_rts.h"
namespace esphome { namespace somfy_sniffer { namespace protocols {
bool SomfyRtsProtocol::encode(const SomfyRtsFrame &input, uint8_t output[7]) {
  if (output == nullptr || input.address == 0 || input.address > 0xFFFFFF || input.command > 0x0F) return false;
  output[0]=input.key; output[1]=static_cast<uint8_t>((input.command & 0x0F)<<4);
  output[2]=static_cast<uint8_t>(input.rolling_code>>8); output[3]=static_cast<uint8_t>(input.rolling_code);
  output[4]=static_cast<uint8_t>(input.address>>16); output[5]=static_cast<uint8_t>(input.address>>8); output[6]=static_cast<uint8_t>(input.address);
  uint8_t checksum=0; for (uint8_t i=0;i<7;i++) checksum ^= static_cast<uint8_t>((output[i]>>4)^(output[i]&0x0F));
  output[1] |= checksum & 0x0F; for (uint8_t i=1;i<7;i++) output[i] ^= output[i-1]; return true;
}
}}}
