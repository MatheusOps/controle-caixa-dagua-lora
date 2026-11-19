#pragma once
#include <stdint.h>

namespace water {
inline bool elapsed(uint32_t now,uint32_t then,uint32_t ms) { return uint32_t(now-then)>=ms; }
inline bool newer(uint32_t a,uint32_t b) { return int32_t(a-b)>0; }
enum class State:uint8_t { Stopped, AutoWaiting, Starting, Filling, Extra, Manual, Locked };
enum Fault:uint16_t { None=0, Communication=1, Sensor=2, TimeLimit=4, Actuator=8 };
struct Limits {
  uint32_t lease=75000, startFlow=30000, lostFlow=5000, manualMax=60000;
  uint32_t autoMax=14400000, extra=0, minOff=60000;
};
struct PumpPolicy {
  Limits limits;
  State state=State::Stopped;
  bool running=false, autoEnabled=false, manualWanted=false;
  bool houseSeen=false,tankSeen=false,demand=false,flow=false,sensorsReady=false;
  bool localOK=true, locked=false, hasStarted=false;
  uint16_t faults=0;
  uint32_t houseAt=0,tankAt=0,startedAt=0,stoppedAt=0,extraAt=0,noFlowAt=0;
  bool trackingNoFlow=false;

  void stop(uint32_t now) {
    if(running) stoppedAt=now;
    running=false; trackingNoFlow=false;
  }
  void trip(uint16_t f,uint32_t now) {
    faults|=f; locked=true; manualWanted=false; stop(now); state=State::Locked;
  }
  bool houseFresh(uint32_t now)const { return houseSeen&&!elapsed(now,houseAt,limits.lease); }
  bool tankFresh(uint32_t now)const { return tankSeen&&!elapsed(now,tankAt,limits.lease); }
  void house(bool enabled,bool manual,uint32_t now,bool renew=true) {
    if(renew) { houseSeen=true; houseAt=now; }
    if(autoEnabled!=enabled) { stop(now); manualWanted=false; }
    autoEnabled=enabled;
    manualWanted=!enabled&&manual;
    if(!enabled&&!manualWanted) stop(now);
  }
  void tank(bool needsWater,bool hasFlow,bool ready,uint32_t now,bool renew=true) {
    if(renew) { tankSeen=true; tankAt=now; }
    demand=needsWater; flow=hasFlow; sensorsReady=ready;
  }
  // ON->OFF reconhece falhas operacionais; nao libera protecao do atuador.
  bool clearForOff(uint32_t now) {
    if(autoEnabled||manualWanted)return false;
    stop(now);
    faults&=uint16_t(~(Communication|Sensor|TimeLimit));
    if(!houseFresh(now))faults|=Communication;
    if(!localOK)faults|=Actuator;
    locked=faults!=None;
    state=locked?State::Locked:State::Stopped;
    return !locked;
  }
  // Rearme deliberado: ON->OFF limpa falhas; OFF->ON autoriza automatico.
  bool clearForAuto(uint32_t now) {
    if(running||!localOK||!houseFresh(now)||!tankFresh(now)||!sensorsReady||(faults&Actuator))return false;
    faults=0; locked=false; return true;
  }
  bool clearForManual(uint32_t now) {
    if(running||!localOK||!houseFresh(now)||(faults&Actuator))return false;
    // Falhas de sensores/comunicacao/tempo permanecem visiveis, mas nao vetam manual.
    locked=false; return true;
  }
  void start(uint32_t now,bool manual) {
    running=true;hasStarted=true;startedAt=now;trackingNoFlow=false;
    state=manual?State::Manual:State::Starting;
  }
  void tick(uint32_t now) {
    if(!localOK) { trip(Actuator,now);return; }
    if(!houseFresh(now)) {
      if(running)trip(Communication,now);
      else {state=locked?State::Locked:State::Stopped;}
      return;
    }
    if(locked) { stop(now);state=State::Locked;return; }
    if(!autoEnabled) {
      if(!manualWanted) {stop(now);state=State::Stopped;return;}
      if(running&&state!=State::Manual)stop(now);
      if(!running) {
        if(!limits.manualMax)return;
        start(now,true);
      }
      if(elapsed(now,startedAt,limits.manualMax))trip(TimeLimit,now);
      return;
    }
    if(!tankFresh(now)||!sensorsReady) {
      if(running)trip(!tankFresh(now)?Communication:Sensor,now);
      else state=State::AutoWaiting;
      return;
    }
    if(!running) {
      state=State::AutoWaiting;
      if(!demand||!limits.autoMax||!limits.startFlow)return;
      if(hasStarted&&!elapsed(now,stoppedAt,limits.minOff))return;
      start(now,false);
    }
    if(elapsed(now,startedAt,limits.autoMax)) {trip(TimeLimit,now);return;}
    if(state==State::Starting) {
      if(flow)state=State::Filling;
      else if(elapsed(now,startedAt,limits.startFlow)) {trip(Sensor,now);return;}
    } else if(!flow) {
      if(!trackingNoFlow){trackingNoFlow=true;noFlowAt=now;}
      if(elapsed(now,noFlowAt,limits.lostFlow)){trip(Sensor,now);return;}
    } else trackingNoFlow=false;
    if(!demand&&state!=State::Extra) {
      if(!limits.extra) {stop(now);state=State::AutoWaiting;return;}
      state=State::Extra;extraAt=now;
    }
    if(state==State::Extra&&elapsed(now,extraAt,limits.extra)) {
      stop(now);state=State::AutoWaiting;
    }
  }
};
}
