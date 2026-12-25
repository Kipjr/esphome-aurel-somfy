#include "somfy_rts.h"
namespace esphome { namespace somfy_sniffer { namespace protocols {
uint8_t SomfyRtsProtocol::checksum80(uint8_t b0,uint8_t b1,uint8_t b2) {
  return static_cast<uint8_t>(((b0>>4)^(b1>>4)^(b2>>4)^(b0&0x0F)^(b1&0x0F))&0x0F);
}
uint8_t SomfyRtsProtocol::encode80_byte7(uint8_t start,uint8_t repeat) {
  while(static_cast<uint16_t>(start)+(static_cast<uint16_t>(repeat)*4)>255 && repeat>0) repeat=static_cast<uint8_t>(repeat>15?repeat-15:0);
  return static_cast<uint8_t>(start+(repeat*4));
}
bool SomfyRtsProtocol::encode(const SomfyRtsFrame &in,uint8_t out[10]) {
  if(!out||in.address==0||in.address>0xFFFFFF||(in.bit_length!=56&&in.bit_length!=80)) return false;
  const bool standard=in.command>=COMMAND_MY&&in.command<=COMMAND_FLAG;
  const bool extended=in.bit_length==80&&(in.command==COMMAND_STEP_DOWN||in.command==COMMAND_TOGGLE||in.command==COMMAND_STEP_UP||in.command==COMMAND_FAVORITE||in.command==COMMAND_STOP);
  if(!standard&&!extended)return false;
  for(uint8_t i=0;i<10;i++) out[i]=0;
  out[0]=in.key; out[1]=static_cast<uint8_t>((in.command&0x0F)<<4);
  out[2]=static_cast<uint8_t>(in.rolling_code>>8); out[3]=static_cast<uint8_t>(in.rolling_code);
  out[4]=static_cast<uint8_t>(in.address>>16); out[5]=static_cast<uint8_t>(in.address>>8); out[6]=static_cast<uint8_t>(in.address);
  if(in.bit_length==80) {
    switch(in.command) {
      case COMMAND_STEP_UP: case COMMAND_STEP_DOWN:
        if(in.step_size==0||in.step_size>127) return false;
        out[1]=static_cast<uint8_t>((COMMAND_STEP_DOWN<<4)|(out[1]&0x0F));
        out[7]=132; out[8]=static_cast<uint8_t>(((in.step_size&0x70)>>4)|(in.command==COMMAND_STEP_UP?0x38:0x30));
        out[9]=static_cast<uint8_t>((in.step_size&0x0F)<<4); out[9]|=checksum80(out[7],out[8],out[9]); break;
      case COMMAND_FAVORITE: case COMMAND_STOP:
        out[1]=static_cast<uint8_t>((COMMAND_MY<<4)|(out[1]&0x0F));
        out[7]=196; out[8]=(in.command==COMMAND_FAVORITE)?44:47; out[9]=(in.command==COMMAND_FAVORITE)?0x90:0xF0;
        out[9]|=checksum80(out[7],out[8],out[9]); break;
      case COMMAND_TOGGLE:
        out[0]=164; out[1]|=0xF0; out[7]=196; out[8]=0; out[9]=0x10; out[9]|=checksum80(out[7],out[8],out[9]); break;
      case COMMAND_UP:
        out[7]=196; out[8]=32; out[9]=0; out[9]|=checksum80(out[7],out[8],out[9]); break;
      case COMMAND_DOWN:
        out[7]=196; out[8]=44; out[9]=0x80; out[9]|=checksum80(out[7],out[8],out[9]); break;
      default:
        if(in.command!=COMMAND_MY&&in.command!=COMMAND_MY_UP&&in.command!=COMMAND_UP_DOWN&&in.command!=COMMAND_MY_DOWN&&
           in.command!=COMMAND_MY_UP_DOWN&&in.command!=COMMAND_PROG&&in.command!=COMMAND_SUN_FLAG&&in.command!=COMMAND_FLAG) return false;
        out[7]=196; out[8]=0; out[9]=0x10; out[9]|=checksum80(out[7],out[8],out[9]); break;
    }
  }
  uint8_t checksum=0; for(uint8_t i=0;i<7;i++) checksum^=static_cast<uint8_t>(out[i]^(out[i]>>4));
  out[1]|=checksum&0x0F; for(uint8_t i=1;i<7;i++) out[i]^=out[i-1]; return true;
}
}}}
