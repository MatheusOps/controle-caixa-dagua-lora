#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>
#include "protocol.h"
using namespace water;
int checks=0;
#define CHECK(x) do{assert(x);checks++;}while(0)
PumpPolicy ready(uint32_t now=100){
  PumpPolicy p;p.limits={75000,30000,5000,60000,14400000,0,60000};
  p.house(true,false,now);p.tank(true,false,true,now);return p;
}
int main(){
  {PumpPolicy p;p.tick(100);CHECK(!p.running);}
  {auto p=ready();p.tick(100);CHECK(p.running);CHECK(p.state==State::Starting);
   p.tank(true,true,true,500);p.tick(500);CHECK(p.state==State::Filling);
   p.tank(false,true,true,1000,false);p.tick(1000);CHECK(!p.running);}
  {auto p=ready();p.house(false,false,100);p.tick(100);CHECK(!p.running);}
  {auto p=ready();p.tick(100);p.house(false,false,200,false);p.tick(200);CHECK(!p.running);}
  {auto p=ready();p.tank(true,true,true,100);p.tick(100);
   p.house(true,false,60100);p.tick(75100);CHECK(!p.running);CHECK(p.faults&Communication);}
  {auto p=ready();p.tank(true,true,true,100);p.tick(100);
   p.tank(true,true,true,60100);p.tick(75100);CHECK(!p.running);CHECK(p.faults&Communication);}
  {auto p=ready();p.tick(100);p.tick(30100);CHECK(!p.running);CHECK(p.faults&Sensor);}
  {auto p=ready();p.tank(true,true,true,100);p.tick(100);
   p.tank(true,false,true,1000,false);p.tick(1000);CHECK(p.running);
   p.tick(6000);CHECK(!p.running);CHECK(p.locked);}
  {PumpPolicy p;p.house(false,true,100);CHECK(p.clearForManual(100));p.tick(100);
   CHECK(p.running);CHECK(p.state==State::Manual);CHECK(!p.tankSeen);
   p.tick(60100);CHECK(!p.running);CHECK(p.faults&TimeLimit);
   p.house(false,true,60101);p.tick(60101);CHECK(!p.running);}
  {PumpPolicy p;p.house(false,true,100);p.clearForManual(100);p.tick(100);
   p.tick(75100);CHECK(!p.running);CHECK(p.faults&Communication);}
  {auto p=ready();p.localOK=false;p.house(false,true,100);
   CHECK(!p.clearForManual(100));p.tick(100);CHECK(!p.running);CHECK(p.faults&Actuator);}
  {auto p=ready();p.tank(true,true,true,100);p.tick(100);p.house(false,false,1000,false);
   p.house(false,true,2000,false);p.clearForManual(2000);p.tick(2000);CHECK(p.running);
   p.house(false,true,61000);p.tick(61000);CHECK(p.running);}
  {auto p=ready();p.limits.extra=1000;p.tank(true,true,true,100);p.tick(100);
   p.tank(false,true,true,200,false);p.tick(200);CHECK(p.state==State::Extra);
   p.tank(true,true,true,400,false);p.tick(400);CHECK(p.extraAt==200);
   p.tank(false,true,true,800,false);p.tick(800);CHECK(p.extraAt==200);
   p.tick(1200);CHECK(!p.running);}
  {auto p=ready();p.limits.autoMax=1000;p.tank(true,true,true,100);p.tick(100);
   p.tick(1100);CHECK(!p.running);CHECK(p.faults&TimeLimit);}
  // Manual aceita nova partida logo apos parar, inclusive ao sair do AUTO.
  {PumpPolicy p;p.house(false,true,100);p.clearForManual(100);p.tick(100);CHECK(p.running);
   p.house(false,false,101);p.tick(101);CHECK(!p.running);
   p.house(false,true,102);p.clearForManual(102);p.tick(102);CHECK(p.running);CHECK(p.startedAt==102);
   p.house(true,false,103);p.tick(103);CHECK(!p.running);
   p.house(false,true,104);p.clearForManual(104);p.tick(104);CHECK(p.running);}
  // OFF reconhece falhas, para sem nova partida e preserva o intervalo minimo.
  for(uint16_t fault : {uint16_t(Sensor),uint16_t(TimeLimit),uint16_t(Communication),uint16_t(Sensor|TimeLimit)}){
    auto p=ready();p.tank(true,true,true,100);p.tick(100);CHECK(p.running);
    p.trip(fault,200);p.house(false,false,300);CHECK(p.clearForOff(300));
    CHECK(p.faults==None&&!p.locked&&!p.running&&!p.manualWanted);
    p.tank(true,true,true,400);p.tick(400);CHECK(!p.running);
    p.house(true,false,500);CHECK(p.clearForAuto(500));p.tick(500);CHECK(!p.running);
    p.house(true,false,60200);p.tank(true,true,true,60200);p.tick(60200);CHECK(p.running);
  }
  {auto p=ready();p.trip(Sensor|Actuator,100);p.house(false,false,200);
   CHECK(!p.clearForOff(200));CHECK(p.faults==Actuator&&p.locked&&!p.running);}
  {auto p=ready();p.localOK=false;p.house(false,false,200);
   CHECK(!p.clearForOff(200));CHECK(p.faults==Actuator&&p.locked);}
  {auto p=ready();p.trip(Communication,100);p.house(false,false,200,false);
   CHECK(!p.clearForOff(75100));CHECK(p.faults==Communication&&p.locked);}
  {auto p=ready();p.trip(Sensor,100);CHECK(!p.clearForOff(200));CHECK(p.faults==Sensor);}
  {uint32_t n=std::numeric_limits<uint32_t>::max()-100;
   PumpPolicy p;p.house(false,true,n);p.clearForManual(n);p.tick(n);CHECK(p.running);
   p.tick(n+60000);CHECK(!p.running);CHECK(p.faults&TimeLimit);}
  {Peer p;Frame f;f.src=House;f.dst=Pump;f.kind=Reply;f.boot=11;f.pumpBoot=22;
   f.seq=1;f.challenge=33;bool renew,reboot;p.request(33,100);
   CHECK(p.accept(f,22,200,4000,renew,reboot));CHECK(renew);CHECK(!reboot);
   CHECK(!p.accept(f,22,201,4000,renew,reboot)); // duplicate does not renew
   f.kind=Event;f.seq=2;CHECK(p.accept(f,22,202,4000,renew,reboot));CHECK(!renew);
   CHECK(!p.accept(f,22,203,4000,renew,reboot));
   f.seq=3;f.pumpBoot=99;CHECK(!p.accept(f,22,204,4000,renew,reboot));
   f.pumpBoot=22;f.challenge=44;CHECK(!p.accept(f,22,205,4000,renew,reboot));
   p.request(44,300);f.kind=Reply;f.challenge=33;CHECK(!p.accept(f,22,301,4000,renew,reboot));
   f.challenge=44;CHECK(!p.accept(f,22,4300,4000,renew,reboot));
   p.request(55,5000);f.challenge=55;f.boot=12;f.seq=1;
   CHECK(p.accept(f,22,5100,4000,renew,reboot));CHECK(reboot);}
  {Frame f;f.src=House;f.dst=Pump;f.kind=Event;f.boot=123;f.pumpBoot=456;
   f.seq=789;f.challenge=12;f.command=34;f.flags=Manual;f.remaining=60000;
   uint8_t bytes[WIRE_SIZE]={};encode(f,bytes);Frame g;
   CHECK(decode(bytes,WIRE_SIZE,g));CHECK(g.boot==123&&g.pumpBoot==456&&g.command==34);
   CHECK(g.remaining==60000);CHECK(!decode(bytes,WIRE_SIZE-1,g));
   bytes[2]=99;CHECK(!decode(bytes,WIRE_SIZE,g));}
  puts("Policy / protocol tests passed");printf("%d assertions\n",checks);
}
