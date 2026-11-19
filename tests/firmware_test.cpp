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
 // Limite automatico real: nao interromper em 3h15, desligar/bloquear em 4h.
 {
  PumpPolicy timed;timed.limits.autoMax=cfg::AUTO_MAX_MS;
  assert(cfg::AUTO_MAX_MS==14400000);
  assert(timed.limits.autoMax==Limits{}.autoMax);
  const uint32_t started=100;
  timed.house(true,false,started);timed.tank(true,true,true,started);timed.tick(started);
  assert(timed.running);
  for(uint32_t delta : {11700000u,14399999u}){
    uint32_t t=started+delta;
    timed.house(true,false,t);timed.tank(true,true,true,t);timed.tick(t);
    assert(timed.running&&!(timed.faults&TimeLimit));
  }
  uint32_t end=started+14400000;
  timed.house(true,false,end);timed.tank(true,true,true,end);timed.tick(end);
  assert(!timed.running&&timed.locked&&(timed.faults&TimeLimit));
  timed.house(true,false,end+1);timed.tank(true,true,true,end+1);timed.tick(end+1);
  assert(!timed.running&&timed.locked);
 }
 // Parametros reais 0.5.3: automatico sem espera e tolerancia 120s/30s.
 {
  const auto configured=[](){
    PumpPolicy p;
    p.limits={cfg::LEASE_MS,cfg::START_FLOW_MS,cfg::LOST_FLOW_MS,cfg::MANUAL_MAX_MS,
              cfg::AUTO_MAX_MS,cfg::EXTRA_FILL_MS,cfg::MIN_OFF_MS};return p;
  };
  const auto refresh=[](PumpPolicy& p,uint32_t t,bool demand,bool flow){
    p.house(true,false,t);p.tank(demand,flow,true,t);p.tick(t);
  };
  assert(cfg::MIN_OFF_MS==0&&cfg::START_FLOW_MS==120000&&cfg::LOST_FLOW_MS==30000);
  assert(Limits{}.minOff==0&&Limits{}.startFlow==120000&&Limits{}.lostFlow==30000);
  auto p=configured();refresh(p,100,true,true);assert(p.running);
  refresh(p,101,false,true);assert(!p.running);
  refresh(p,102,true,false);assert(p.running&&p.startedAt==102);
  // Sem fluxo desde a partida: nao dispara antes de 120s; dispara no limite.
  refresh(p,60102,true,false);assert(p.running);
  refresh(p,120101,true,false);assert(p.running);
  refresh(p,120102,true,false);assert(!p.running&&p.locked&&(p.faults&Sensor));
  // Fluxo recebido pouco antes do limite inicial muda para monitoracao de perda.
  p=configured();refresh(p,100,true,false);
  refresh(p,60100,true,false);refresh(p,120099,true,true);
  assert(p.running&&p.state==State::Filling);
  refresh(p,120100,true,false);assert(p.running);
  refresh(p,150099,true,false);assert(p.running);
  refresh(p,150100,true,false);assert(!p.running&&(p.faults&Sensor));
  // Fluxo retomado zera a contagem de falta; cheio e OFF ainda param de imediato.
  p=configured();refresh(p,100,true,true);refresh(p,200,true,false);
  refresh(p,30199,true,true);assert(p.running&&!p.trackingNoFlow);
  refresh(p,30200,true,false);refresh(p,60199,true,false);assert(p.running);
  refresh(p,60199,false,false);assert(!p.running&&p.faults==None);
  refresh(p,60201,true,true);assert(p.running);
  p.house(false,false,60202);p.tick(60202);assert(!p.running);
 }
 // Regressao: modulo ativo LOW, silencio antes de OUTPUT e nenhum PWM.
 pinEvents.clear();speakerInitialized=false;speakerActive=false;
 beginSpeaker();
 if constexpr(ROLE==House){
   assert(cfg::SPEAKER_ENABLED&&cfg::SPEAKER_ACTIVE_LOW);
   assert(pinEvents.size()==2);
   assert(!pinEvents[0].mode&&pinEvents[0].pin==cfg::SPEAKER&&pinEvents[0].value==HIGH);
   assert(pinEvents[1].mode&&pinEvents[1].value==OUTPUT);
   assert(fakePins[cfg::SPEAKER]==HIGH&&!speakerActive);
   for(int i=0;i<1000;i++)setSpeaker(false);
   assert(pinEvents.size()==2);
   setSpeaker(true);assert(speakerActive&&fakePins[cfg::SPEAKER]==LOW);
   for(int i=0;i<1000;i++)setSpeaker(true);
   assert(pinEvents.size()==3);
   setSpeaker(false);assert(!speakerActive&&fakePins[cfg::SPEAKER]==HIGH);
   setSpeaker(true);setSpeaker(true,false);
   assert(!speakerActive&&fakePins[cfg::SPEAKER]==HIGH);
   // Uma falha nova toca; passado o pulso fica silencioso; silenciamento persiste.
   fakePins[cfg::SWITCH]=fakePins[cfg::BUTTON]=HIGH;
   switchInput.stable=switchInput.raw=false;
   buttonInput.stable=buttonInput.raw=false;
   runningKnown=true;lastPumpAt=100;remoteFaults=Sensor;
   alarmPrevious=0;alarmMuted=false;
   houseLoop(100);assert(speakerActive&&fakePins[cfg::SPEAKER]==LOW);
   houseLoop(150);assert(!speakerActive&&fakePins[cfg::SPEAKER]==HIGH);
   alarmMuted=true;houseLoop(10000);assert(!speakerActive);
   remoteFaults=Sensor|TimeLimit;houseLoop(10001);assert(speakerActive&&!alarmMuted);
   remoteFaults=0;houseLoop(10002);assert(!speakerActive);
   // Reset do estado de teste antes da integracao de protocolo existente.
   runningKnown=false;remoteFaults=0;alarmPrevious=0;alarmMuted=false;
 }else{
   assert(!cfg::SPEAKER_ENABLED);
   setSpeaker(true,true);setSpeaker(false);
   assert(pinEvents.empty()&&!speakerInitialized);
 }
 assert(pwmSetupCalls==0&&pwmAttachCalls==0&&pwmWriteCalls==0);
 assert(toneCalls==0&&noToneCalls==0);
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
   // Novo comando manual parte sem intervalo minimo entre partidas.
   f.kind=Event;f.seq=5;f.command=3;receivePump(f,60500);assert(policy.running&&policy.startedAt==60500);
   policy.house(false,true,120300);policy.tick(120300);assert(policy.running);
   f.seq=6;f.command=4;f.flags=0;receivePump(f,120400);assert(!policy.running);
   f.seq=5;f.command=3;f.flags=Manual;receivePump(f,120500);assert(!policy.running);
   // Reboot da casa durante bombeamento exige nova sessao.
   policy.house(false,true,181000);policy.clearForManual(181000);policy.tick(181000);
   assert(policy.running);
   housePeer.request(66,181001);f.kind=Reply;f.boot=99;f.seq=1;f.challenge=66;
   f.command=1;f.flags=0;receivePump(f,181010);assert(!policy.running);
   fakeNow=181011;pumpLoop(fakeNow);assert(fakePins[cfg::RELAY]==HIGH);
   // Comando ON->OFF real reconhece falha e manda rele para HIGH.
   policy=PumpPolicy{};housePeer=Peer{};commandKnown=false;previousAuto=false;
   policy.tank(false,false,true,182000);
   housePeer.request(88,182000);
   f=Frame{};f.src=House;f.dst=Pump;f.kind=Reply;f.boot=101;f.pumpBoot=bootId;
   f.challenge=88;f.seq=1;f.command=1;f.flags=Auto;
   receivePump(f,182010);assert(policy.autoEnabled&&!policy.running);
   policy.trip(Sensor,182020);
   f.kind=Event;f.seq=2;f.command=2;f.flags=0;
   receivePump(f,182030);
   assert(policy.faults==None&&!policy.locked&&!policy.running&&!policy.manualWanted);
   assert(reportedFaults(182030)==None&&commandAck==2);
   pumpLoop(182031);assert(fakePins[cfg::RELAY]==HIGH);
   // Mesmo baixando a boia em OFF, nao parte.
   policy.tank(true,true,true,182040);policy.tick(182040);assert(!policy.running);
   // Comando ON antigo nao pode desfazer OFF; heartbeat OFF nao limpa falha nova.
   f.seq=3;f.command=1;f.flags=Auto;receivePump(f,182050);assert(!policy.autoEnabled&&!policy.running);
   policy.trip(Sensor,182060);
   f.seq=4;f.command=2;f.flags=0;receivePump(f,182070);assert(policy.faults==Sensor&&policy.locked);
   f.seq=5;f.command=3;f.flags=Auto;receivePump(f,182080);assert(policy.running&&policy.faults==None);
   f.seq=6;f.command=4;f.flags=0;receivePump(f,182090);
   pumpLoop(182091);assert(!policy.running&&fakePins[cfg::RELAY]==HIGH);
   // Protecao do atuador continua bloqueada mesmo com novo ciclo de chave.
   f.seq=7;f.command=5;f.flags=Auto;receivePump(f,182100);
   policy.trip(Actuator|Sensor,182110);
   f.seq=8;f.command=6;f.flags=0;receivePump(f,182120);
   assert(policy.faults==Actuator&&policy.locked&&!policy.running);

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
