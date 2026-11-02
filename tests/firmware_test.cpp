#include <cassert>
#include "../src/main.cpp"
int main(){
 bootId=22;radioOK=true;
 // Parametro real da revisao: dez minutos, sem renovacao por heartbeats.
 {
  PumpPolicy timed;timed.limits.manualMax=cfg::MANUAL_MAX_MS;
  assert(cfg::MANUAL_MAX_MS==600000);
  timed.house(false,true,100);timed.clearForManual(100);timed.tick(100);
  assert(timed.running);
  for(uint32_t t=60100;t<600100;t+=60000){
    timed.house(false,true,t);timed.tick(t);assert(timed.running);
  }
  timed.house(false,true,600100);timed.tick(600100);
  assert(!timed.running&&(timed.faults&TimeLimit));
 }
 // Bancada: audio desabilitado nao toca nem inicializa PWM.
 for(int i=0;i<1000;i++)setSpeaker(false);
 for(int i=0;i<1000;i++)setSpeaker(true);
 assert(pwmSetupCalls==0&&pwmWriteCalls==0);
 // Audio habilitado: uma inicializacao, duty apenas nas transicoes, nunca tone/noTone.
 setSpeaker(false,true);assert(pwmSetupCalls==0);
 for(int i=0;i<1000;i++)setSpeaker(true,true);
 assert(pwmSetupCalls==1&&pwmAttachCalls==1&&pwmWriteCalls==1&&pwmDuty==512);
 for(int i=0;i<1000;i++)setSpeaker(false,true);
 assert(pwmSetupCalls==1&&pwmWriteCalls==2&&pwmDuty==0);
 setSpeaker(true,true);setSpeaker(false,true);
 assert(pwmSetupCalls==1&&pwmWriteCalls==4&&toneCalls==0&&noToneCalls==0);
 // O decoder e a verificacao HMAC rejeitam alteracao de conteudo.
 Frame f;f.src=ROLE==Pump?House:Pump;f.dst=ROLE;f.kind=Reply;
 f.boot=11;f.pumpBoot=22;f.seq=1;f.challenge=33;f.command=1;
 uint8_t bytes[WIRE_SIZE];encode(f,bytes);assert(mac(bytes,bytes+BODY_SIZE));
 LoRa.incoming.assign(bytes,bytes+WIRE_SIZE);Frame decoded;assert(readFrame(decoded));
 LoRa.cursor=0;LoRa.incoming[34]^=1;assert(!readFrame(decoded));
 if constexpr(ROLE==Pump){
   housePeer.request(33,100);receivePump(f,110);assert(!policy.running);
   f.kind=Event;f.seq=2;f.command=2;f.flags=Manual;receivePump(f,200);
   assert(policy.running&&policy.state==State::Manual);assert(policy.startedAt==200);
   pumpLoop(201);
   assert(fakePins[cfg::RELAY]==(cfg::RELAY_PIN_ENABLED?LOW:HIGH));
   // Heartbeat nao prolonga a sessao.
   housePeer.request(44,59000);f.kind=Reply;f.challenge=44;f.seq=3;
   receivePump(f,59100);assert(policy.startedAt==200);
   policy.tick(60200);assert(!policy.running&&policy.locked);
   // Mesmo comando nao revive manualWanted depois de consumido.
   housePeer.request(55,60300);f.challenge=55;f.seq=4;receivePump(f,60400);
   assert(!policy.running&&!policy.manualWanted);
   // Novo comando so parte depois do intervalo minimo.
   f.kind=Event;f.seq=5;f.command=3;receivePump(f,60500);assert(!policy.running);
   policy.house(false,true,120300);policy.tick(120300);assert(policy.running);
   f.seq=6;f.command=4;f.flags=0;receivePump(f,120400);assert(!policy.running);
   f.seq=5;f.command=3;f.flags=Manual;receivePump(f,120500);assert(!policy.running);
   // Reboot da casa durante bombeamento exige nova sessao.
   policy.house(false,true,181000);policy.clearForManual(181000);policy.tick(181000);
   assert(policy.running);
   housePeer.request(66,181001);f.kind=Reply;f.boot=99;f.seq=1;f.challenge=66;
   f.command=1;f.flags=0;receivePump(f,181010);assert(!policy.running);
   fakeNow=181011;pumpLoop(fakeNow);assert(fakePins[cfg::RELAY]==HIGH);
 }else if constexpr(ROLE==House){
   switchInput.stable=false;offObserved=true;
   f.kind=Poll;f.src=Pump;f.boot=f.pumpBoot=22;f.seq=2;f.challenge=77;
   receiveEndpoint(f,100);assert(pumpSeen&&!manualRequested&&!autoArmed);
   // Uma sessao nova da bomba nao reaproveita a emergencia antiga.
   manualRequested=true;autoArmed=true;f.boot=f.pumpBoot=23;f.seq=1;
   receiveEndpoint(f,200);assert(!manualRequested&&!autoArmed);
   runningKnown=true;lastPumpAt=200;manualRequested=true;
   fakePins[cfg::SWITCH]=HIGH;fakePins[cfg::BUTTON]=HIGH;
   houseLoop(75200);assert(!manualRequested&&!runningKnown);
 }else{
   floatInput.stable=true;sensorReady=true;hasFlow=true;
   auto sample=endpointFrame(Event);
   assert((sample.flags&Demand)&&(sample.flags&Flow)&&(sample.flags&Ready));
 }
 // TX nao pode bloquear a verificacao das protecoes; erro de radio e latched.
 queuedValid=false;transmitting=false;LoRa.stallTx=true;
 queue(f,190000);serviceTx(190000);assert(transmitting);
 serviceTx(190500);assert(radioOK&&transmitting);
 serviceTx(191000);assert(!radioOK&&!transmitting);
 if constexpr(ROLE==Pump){pumpLoop(191001);assert(!policy.running);}
 printf("Firmware role %u: integration / authentication passed\n",ROLE);
}
