#pragma once
#include <vector>
#include <cstdint>
#include <cstddef>
struct LoRaStub{
 std::vector<uint8_t> incoming,outgoing;size_t cursor=0;bool busy=false,stallTx=false;
 void setPins(int,int,int){}void setSPIFrequency(uint32_t){}
 int begin(long){return 1;}void setSpreadingFactor(int){}void setSignalBandwidth(long){}
 void setCodingRate4(int){}void setTxPower(int){}void setSyncWord(int){}void enableCrc(){}
 void receive(){}void idle(){}
 int beginPacket(){if(busy)return 0;outgoing.clear();return 1;}
 size_t write(const uint8_t*p,size_t n){outgoing.assign(p,p+n);return n;}
 int endPacket(bool){busy=stallTx;return 1;}
 int parsePacket(){return cursor==0?int(incoming.size()):0;}
 int available(){return int(incoming.size()-cursor);}
 int read(){return cursor<incoming.size()?incoming[cursor++]:-1;}
};
inline LoRaStub LoRa;
