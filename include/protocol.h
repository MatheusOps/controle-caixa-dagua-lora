#pragma once
#include <stdint.h>
#include <stddef.h>
#include "policy.h"
namespace water {
enum Node:uint8_t { House=1,Tank=2,Pump=3 };
enum Kind:uint8_t { Poll=1,Reply=2,Event=3,Status=4 };
enum Flags:uint16_t { Auto=1,Manual=2,Demand=4,Flow=8,Ready=16,Running=32,LocalGood=64,PhysicalEnabled=128 };
struct Frame {
  uint8_t src=0,dst=0,kind=0;
  uint64_t boot=0,pumpBoot=0;
  uint32_t seq=0,challenge=0,command=0;
  uint16_t flags=0,faults=0;
  uint32_t pulses=0,remaining=0;
  uint8_t state=0;
};
constexpr size_t BODY_SIZE=47,TAG_SIZE=16,WIRE_SIZE=BODY_SIZE+TAG_SIZE;
inline void put(uint8_t*p,uint64_t v,int n){for(int i=0;i<n;i++)p[i]=uint8_t(v>>(8*i));}
inline uint64_t get(const uint8_t*p,int n){uint64_t v=0;for(int i=0;i<n;i++)v|=uint64_t(p[i])<<(8*i);return v;}
inline void encode(const Frame&f,uint8_t*p){
  p[0]=0x57;p[1]=0x43;p[2]=1;p[3]=f.src;p[4]=f.dst;p[5]=f.kind;
  put(p+6,f.boot,8);put(p+14,f.seq,4);put(p+18,f.pumpBoot,8);
  put(p+26,f.challenge,4);put(p+30,f.command,4);put(p+34,f.flags,2);
  put(p+36,f.pulses,4);put(p+40,f.faults,2);p[42]=f.state;put(p+43,f.remaining,4);
}
inline bool decode(const uint8_t*p,size_t size,Frame&f){
  if(size!=WIRE_SIZE||p[0]!=0x57||p[1]!=0x43||p[2]!=1)return false;
  if(p[3]<1||p[3]>3||p[4]<1||p[4]>3||p[5]<1||p[5]>4)return false;
  f.src=p[3];f.dst=p[4];f.kind=p[5];f.boot=get(p+6,8);f.seq=get(p+14,4);
  f.pumpBoot=get(p+18,8);f.challenge=get(p+26,4);f.command=get(p+30,4);
  f.flags=get(p+34,2);f.pulses=get(p+36,4);f.faults=get(p+40,2);f.state=p[42];f.remaining=get(p+43,4);
  return f.boot!=0&&f.pumpBoot!=0;
}
// Uma resposta ao desafio atual renova a validade UMA vez; eventos nao renovam.
struct Peer {
  uint64_t boot=0;
  uint32_t lastSeq=0,challenge=0,issuedAt=0,token=0;
  bool waiting=false,seen=false;
  void request(uint32_t c,uint32_t now){challenge=c;issuedAt=now;waiting=true;}
  bool accept(const Frame&f,uint64_t pumpSession,uint32_t now,uint32_t window,bool&renew,bool&reboot){
    renew=false;reboot=false;
    if(f.pumpBoot!=pumpSession)return false;
    if(f.kind==Reply){
      if(!waiting||f.challenge!=challenge||elapsed(now,issuedAt,window))return false;
      if(seen&&f.boot==boot&&!newer(f.seq,lastSeq))return false;
      reboot=seen&&f.boot!=boot;
      boot=f.boot;lastSeq=f.seq;token=challenge;waiting=false;seen=true;renew=true;return true;
    }
    if(f.kind!=Event||!seen||f.boot!=boot||f.challenge!=token||!newer(f.seq,lastSeq))return false;
    lastSeq=f.seq;return true;
  }
};
}
