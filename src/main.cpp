#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <esp_system.h>
#include <esp_task_wdt.h>
#include <mbedtls/md.h>
#include "config.h"
#include "protocol.h"

using namespace water;
constexpr uint8_t ROLE=NODE_ROLE;
uint64_t bootId=0,pumpId=0;
uint32_t txSeq=0;
bool radioOK=false;

struct Debounced {
  int pin; bool stable=false,raw=false,changed=false;uint32_t at=0;
  void begin(){pinMode(pin,INPUT_PULLUP);stable=raw=(digitalRead(pin)==LOW);at=millis();}
  bool tick(uint32_t now,uint32_t delayMs=cfg::DEBOUNCE_MS){
    changed=false;bool v=digitalRead(pin)==LOW;
    if(v!=raw){raw=v;at=now;}
    if(v!=stable&&elapsed(now,at,delayMs)){stable=v;changed=true;}
    return changed;
  }
};
Debounced switchInput{cfg::SWITCH},buttonInput{cfg::BUTTON},floatInput{cfg::FLOAT};
volatile uint32_t pulseCount=0;
void IRAM_ATTR pulseISR(){pulseCount++;}

bool mac(const uint8_t* body,uint8_t* tag){
  uint8_t digest[32];
  const auto* info=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if(!info||mbedtls_md_hmac(info,cfg::KEY,sizeof(cfg::KEY),body,BODY_SIZE,digest)!=0)return false;
  memcpy(tag,digest,TAG_SIZE);return true;
}
bool beginRadio(){
  SPI.begin(cfg::SCK,cfg::MISO,cfg::MOSI,cfg::NSS);
  LoRa.setPins(cfg::NSS,cfg::RESET,-1);LoRa.setSPIFrequency(4000000);
  if(!LoRa.begin(cfg::FREQUENCY_HZ))return false;
  LoRa.setSpreadingFactor(cfg::SF);LoRa.setSignalBandwidth(cfg::BANDWIDTH_HZ);
  LoRa.setCodingRate4(5);LoRa.setTxPower(cfg::TX_DBM);LoRa.setSyncWord(cfg::SYNC_WORD);
  LoRa.enableCrc();LoRa.receive();return true;
}
// Apenas uma transmissao pendente; polls separados, respostas com pequeno atraso.
Frame queued;bool queuedValid=false,transmitting=false;
uint32_t sendAt=0,txAt=0;
void queue(Frame f,uint32_t now,uint32_t delayMs=0){
  f.src=ROLE;f.boot=bootId;f.seq=++txSeq;
  queued=f;sendAt=now+delayMs;queuedValid=true;
}
bool due(uint32_t now,uint32_t deadline){return int32_t(now-deadline)>=0;}
void serviceTx(uint32_t now){
  if(!radioOK)return;
  if(transmitting){
    // beginPacket() retorna 0 enquanto TX esta em andamento. Ao terminar,
    // prepara um FIFO vazio; voltamos a RX sem transmitir esse FIFO.
    // Evita usar isTransmitting(), que e privado na biblioteca 0.8.0.
    if(LoRa.beginPacket()){transmitting=false;LoRa.receive();}
    else if(elapsed(now,txAt,1000)){LoRa.idle();transmitting=false;radioOK=false;}
    return;
  }
  if(!queuedValid||!due(now,sendAt))return;
  uint8_t bytes[WIRE_SIZE];encode(queued,bytes);
  if(!mac(bytes,bytes+BODY_SIZE)){radioOK=false;return;}
  if(!LoRa.beginPacket())return;
  if(LoRa.write(bytes,WIRE_SIZE)!=WIRE_SIZE||LoRa.endPacket(true)!=1){radioOK=false;return;}
  queuedValid=false;transmitting=true;txAt=now;
}
bool readFrame(Frame& f){
  if(!radioOK||transmitting)return false;
  int n=LoRa.parsePacket();if(!n)return false;
  uint8_t bytes[WIRE_SIZE],tag[TAG_SIZE];
  if(n!=int(WIRE_SIZE)){while(LoRa.available())LoRa.read();LoRa.receive();return false;}
  for(size_t i=0;i<WIRE_SIZE;i++)bytes[i]=uint8_t(LoRa.read());
  LoRa.receive();
  if(!mac(bytes,tag))return false;
  uint8_t diff=0;for(size_t i=0;i<TAG_SIZE;i++)diff|=tag[i]^bytes[BODY_SIZE+i];
  return diff==0&&decode(bytes,WIRE_SIZE,f)&&f.dst==ROLE;
}

PumpPolicy policy;
Peer housePeer,tankPeer;
uint32_t commandSeen=0,commandAck=0;
bool commandKnown=false,previousAuto=false;
uint32_t pollAt=0,statusAt=0;
uint8_t pollStage=0,houseRetries=0,tankRetries=0;
uint16_t previousFaults=0;
bool previousRunning=false;
uint32_t feedbackMismatchAt=0;bool feedbackTracking=false;
uint16_t reportedFaults(uint32_t now){
  uint16_t f=policy.faults;
  if(!policy.houseFresh(now)||(policy.autoEnabled&&!policy.tankFresh(now)))f|=Communication;
  if(policy.autoEnabled&&policy.tankFresh(now)&&!policy.sensorsReady)f|=Sensor;
  return f;
}
void pumpStatus(uint8_t dst,uint32_t now,uint32_t token){
  Frame f;f.kind=Status;f.dst=dst;f.pumpBoot=bootId;f.challenge=token;
  f.command=commandAck;f.faults=reportedFaults(now);f.state=uint8_t(policy.state);
  f.flags=(policy.running?Running:0)|(policy.manualWanted?Manual:0)|(policy.localOK?LocalGood:0)|(cfg::RELAY_PIN_ENABLED?PhysicalEnabled:0);
  if(policy.running){uint32_t limit=policy.state==State::Manual?cfg::MANUAL_MAX_MS:cfg::AUTO_MAX_MS;
    uint32_t used=uint32_t(now-policy.startedAt);f.remaining=used<limit?limit-used:0;}
  queue(f,now,20);
}
void sendPoll(uint8_t dst,uint32_t now){
  auto& p=dst==House?housePeer:tankPeer;
  uint32_t challenge=esp_random();if(!challenge)challenge=1;
  p.request(challenge,now);
  Frame f;f.kind=Poll;f.dst=dst;f.pumpBoot=bootId;f.challenge=challenge;
  f.command=commandAck;f.faults=reportedFaults(now);f.state=uint8_t(policy.state);
  f.flags=(policy.running?Running:0)|(policy.manualWanted?Manual:0)|(cfg::RELAY_PIN_ENABLED?PhysicalEnabled:0);
  queue(f,now);
}
void receivePump(const Frame&f,uint32_t now){
  if(f.src!=House&&f.src!=Tank)return;
  bool renew=false,reboot=false;auto& peer=f.src==House?housePeer:tankPeer;
  if(!peer.accept(f,bootId,now,cfg::REPLY_WINDOW_MS,renew,reboot))return;
  if(reboot){
    if(policy.running)policy.trip(Communication,now);
    if(f.src==House){commandKnown=false;previousAuto=false;policy.manualWanted=false;}
  }
  if(f.src==Tank){
    policy.tank(f.flags&Demand,f.flags&Flow,f.flags&Ready,now,renew);
    if(policy.running&&policy.autoEnabled){
      if(!policy.demand&&cfg::EXTRA_FILL_MS==0)policy.stop(now);
    }
    pumpStatus(Tank,now,peer.token);
    return;
  }
  bool enabled=f.flags&Auto,manual=f.flags&Manual;
  // Estado malformado nao pode iniciar.
  if(enabled&&manual)return;
  bool newCommand=!commandKnown||newer(f.command,commandSeen);
  if(!newCommand&&f.command!=commandSeen)return;
  // Heartbeat pode renovar validade, nunca rearmar comando consumido.
  policy.house(enabled,newCommand?manual:policy.manualWanted,now,renew);
  if(newCommand){
    commandSeen=f.command;commandKnown=true;
    if(previousAuto&&!enabled&&!manual)policy.clearForOff(now);
    if(enabled&&!previousAuto)policy.clearForAuto(now);
    if(!enabled&&manual)policy.clearForManual(now);
    previousAuto=enabled;commandAck=f.command;
  }
  policy.tick(now);pumpStatus(House,now,peer.token);
}
void pumpLoop(uint32_t now){
  if(cfg::LOCAL_OK>=0)policy.localOK=digitalRead(cfg::LOCAL_OK)==LOW;
  if(!radioOK)policy.trip(Communication,now);
  policy.tick(now);
  // IN1 ativo-baixo: HIGH desliga; LOW liga. Ambiente de bancada exige bornes vazios.
  digitalWrite(cfg::RELAY,cfg::RELAY_PIN_ENABLED&&policy.running?
               (cfg::RELAY_ACTIVE_HIGH?HIGH:LOW):(cfg::RELAY_ACTIVE_HIGH?LOW:HIGH));
  if(cfg::CONTACTOR_FEEDBACK>=0&&cfg::OUTPUT_ENABLED){
    bool actual=digitalRead(cfg::CONTACTOR_FEEDBACK)==LOW;
    if(actual!=policy.running){
      if(!feedbackTracking){feedbackTracking=true;feedbackMismatchAt=now;}
      if(elapsed(now,feedbackMismatchAt,cfg::FEEDBACK_MS))policy.trip(Actuator,now);
    }else feedbackTracking=false;
  }
  // Heartbeat em ciclo de 60s. Poll casa; 2s depois poll caixa; retries 5/10s.
  if(elapsed(now,pollAt,cfg::HEARTBEAT_MS)){
    pollAt=now;pollStage=1;houseRetries=tankRetries=0;sendPoll(House,now);
  } else if(pollStage==1&&elapsed(now,pollAt,2000)&&!transmitting&&!queuedValid){
    pollStage=2;sendPoll(Tank,now);
  } else if(pollStage==2&&!transmitting&&!queuedValid){
    if(housePeer.waiting&&houseRetries<2&&elapsed(now,housePeer.issuedAt,5000)){
      houseRetries++;sendPoll(House,now);
    }else if(tankPeer.waiting&&tankRetries<2&&elapsed(now,tankPeer.issuedAt,5000)){
      tankRetries++;sendPoll(Tank,now);
    }
  }
  // Nao renovar issuedAt sem emitir novo desafio. Limitar retries por ciclo.
  if(elapsed(now,pollAt,15000))pollStage=0;
  if(housePeer.seen&&!transmitting&&!queuedValid&&
     (elapsed(now,statusAt,cfg::STATUS_MS)||previousRunning!=policy.running||previousFaults!=reportedFaults(now))){
    statusAt=now;previousRunning=policy.running;previousFaults=reportedFaults(now);
    pumpStatus(House,now,housePeer.token);
  }
}

// Casa e caixa: respostas a desafios + eventos, sem renovar lease por eventos.
uint32_t remoteToken=0,pumpSeq=0,lastPumpAt=0,eventAt=0;
bool pumpSeen=false,eventDirty=false;
uint8_t eventAttempts=0;
uint32_t commandId=1;
bool offObserved=false,autoArmed=false,manualRequested=false;
bool runningKnown=false,remoteRunning=false;
uint16_t remoteFaults=0;
uint32_t autoBlinkAt=0;bool autoBlink=false;
bool alarmMuted=false;uint16_t alarmPrevious=0;
bool speakerActive=false;
bool speakerInitialized=false;
int speakerLevel(bool enabled){
  return (enabled==cfg::SPEAKER_ACTIVE_LOW)?LOW:HIGH;
}
void beginSpeaker(){
  if constexpr(ROLE!=House)return;
  // Carregar o nivel silencioso ANTES de habilitar a saida.
  digitalWrite(cfg::SPEAKER,speakerLevel(false));
  pinMode(cfg::SPEAKER,OUTPUT);
  speakerActive=false;speakerInitialized=true;
}
void setSpeaker(bool enabled,bool outputAllowed=cfg::SPEAKER_ENABLED){
  if constexpr(ROLE!=House)return;
  if(!speakerInitialized)beginSpeaker();
  enabled=enabled&&outputAllowed;
  if(enabled==speakerActive)return;
  // Buzzer ativo: oscilador interno. Apenas liga/desliga, sem PWM/LEDC.
  digitalWrite(cfg::SPEAKER,speakerLevel(enabled));
  speakerActive=enabled;
}
uint32_t flowWindowAt=0,flowPulses=0,lastPulseTotal=0;
bool hasFlow=false,sensorReady=false;
uint32_t sensorBootAt=0;

Frame endpointFrame(uint8_t kind){
  Frame f;f.kind=kind;f.dst=Pump;f.pumpBoot=pumpId;f.challenge=remoteToken;f.command=commandId;
  if(ROLE==House){f.flags=(autoArmed&&switchInput.stable?Auto:0)|(manualRequested?Manual:0);}
  else {bool need=floatInput.stable==cfg::FLOAT_DEMAND_LOW;
    f.flags=(need?Demand:0)|(hasFlow?Flow:0)|(sensorReady?Ready:0);f.pulses=flowPulses;}
  return f;
}
void markEvent(uint32_t now){eventDirty=true;eventAttempts=0;eventAt=now;}
void applyPumpInfo(const Frame&f,uint32_t now){
  if(ROLE!=House)return;
  lastPumpAt=now;runningKnown=true;remoteRunning=f.flags&Running;remoteFaults=f.faults;
  // Poll traz telemetria mas nao confirma recebimento de evento.
  if(f.kind==Status&&f.command==commandId){
    eventDirty=false;
    if(manualRequested&&!remoteRunning&&!(f.flags&Manual)){
      manualRequested=false;commandId++;markEvent(now);
    }
  }
}
void receiveEndpoint(const Frame&f,uint32_t now){
  if(f.src!=Pump||f.boot!=f.pumpBoot)return;
  if(f.kind==Poll){
    if(pumpSeen&&f.boot==pumpId&&!newer(f.seq,pumpSeq))return;
    if(!pumpSeen||f.boot!=pumpId){
      // Novo ESP da bomba: nenhuma sessao manual antiga pode voltar.
      if(ROLE==House){manualRequested=false;autoArmed=false;offObserved=!switchInput.stable;commandId++;}
      eventDirty=false;pumpId=f.boot;pumpSeen=true;
    }
    pumpSeq=f.seq;remoteToken=f.challenge;
    applyPumpInfo(f,now);
    queue(endpointFrame(Reply),now,100+(esp_random()%100));return;
  }
  if(f.kind!=Status||!pumpSeen||f.boot!=pumpId||f.challenge!=remoteToken||!newer(f.seq,pumpSeq))return;
  pumpSeq=f.seq;
  if(ROLE==House)applyPumpInfo(f,now);
  else eventDirty=false;
}
void endpointEvents(uint32_t now){
  if(eventDirty&&pumpSeen&&!queuedValid&&!transmitting&&due(now,eventAt)){
    if(eventAttempts>=4){eventDirty=false;return;}
    queue(endpointFrame(Event),now,esp_random()%150);eventAttempts++;eventAt=now+800;
  }
}
bool burst(uint32_t now,uint8_t count){
  uint32_t period=uint32_t(count)*400+5000,phase=now%period;
  return phase<uint32_t(count)*400&&(phase%400)<100;
}
void houseLoop(uint32_t now){
  if(switchInput.tick(now)){
    manualRequested=false;commandId++;
    if(!switchInput.stable){offObserved=true;autoArmed=false;}
    else if(offObserved&&pumpSeen){autoArmed=true;autoBlink=true;autoBlinkAt=now;}
    markEvent(now);
  }
  if(buttonInput.tick(now)&&buttonInput.stable){
    if(!switchInput.stable&&pumpSeen){
      // Um clique cancela inclusive partida ainda pendente.
      manualRequested=!manualRequested;commandId++;markEvent(now);
    } else alarmMuted=true;
  }
  uint16_t faults=remoteFaults;
  if(!radioOK||!runningKnown||elapsed(now,lastPumpAt,cfg::LEASE_MS)){
    faults|=Communication;runningKnown=false;
    if(manualRequested){manualRequested=false;commandId++;markEvent(now);}
  }
  // Quando se encerra uma sessao por perda de comunicacao, nao ha retomada automatica.
  if(faults!=alarmPrevious){alarmMuted=false;alarmPrevious=faults;}
  bool led1=runningKnown&&remoteRunning;
  if(autoBlink){uint32_t t=uint32_t(now-autoBlinkAt);if(t<600)led1=t<100||(t>=300&&t<400);else autoBlink=false;}
  digitalWrite(cfg::LED_PUMP,led1?HIGH:LOW);
  // Alterna codigos presentes em slots de 7s; prioridade nao esconde outras falhas.
  uint8_t codes[4],n=0;
  for(uint8_t i=0;i<4;i++)if(faults&(1<<i))codes[n++]=i+1;
  digitalWrite(cfg::LED_FAULT,n&&burst(now%7000,codes[(now/7000)%n])?HIGH:LOW);
  // Modulo ativo validado: bipe de 150 ms a cada 10 s durante falha nao silenciada.
  setSpeaker(faults&&!alarmMuted&&(now%10000)<150);
  endpointEvents(now);
}
void tankLoop(uint32_t now){
  if(floatInput.tick(now,cfg::FLOAT_STABLE_MS))markEvent(now);
  if(!sensorReady&&elapsed(now,sensorBootAt,cfg::FLOAT_STABLE_MS)){sensorReady=true;markEvent(now);}
  if(elapsed(now,flowWindowAt,cfg::FLOW_WINDOW_MS)){
    flowWindowAt=now;
    noInterrupts();uint32_t total=pulseCount;interrupts();
    flowPulses=uint32_t(total-lastPulseTotal);lastPulseTotal=total;
    bool v=flowPulses>=cfg::MIN_FLOW_PULSES;
    if(v!=hasFlow){hasFlow=v;markEvent(now);}
  }
  endpointEvents(now);
}
void setup(){
  if(ROLE==House)beginSpeaker();
  if(ROLE==Pump){digitalWrite(cfg::RELAY,cfg::RELAY_ACTIVE_HIGH?LOW:HIGH);pinMode(cfg::RELAY,OUTPUT);}
  Serial.begin(115200);
  bootId=(uint64_t(esp_random())<<32)|esp_random();if(!bootId)bootId=1;
  esp_task_wdt_init(3,true);esp_task_wdt_add(nullptr);
  if(ROLE==House){
    switchInput.begin();buttonInput.begin();offObserved=!switchInput.stable;
    pinMode(cfg::LED_PUMP,OUTPUT);pinMode(cfg::LED_FAULT,OUTPUT);
    digitalWrite(cfg::LED_PUMP,HIGH);digitalWrite(cfg::LED_FAULT,HIGH);
    delay(500);digitalWrite(cfg::LED_PUMP,LOW);digitalWrite(cfg::LED_FAULT,LOW);
  }else if(ROLE==Tank){
    floatInput.begin();pinMode(cfg::FLOW,INPUT);attachInterrupt(digitalPinToInterrupt(cfg::FLOW),pulseISR,RISING);
    sensorBootAt=millis();
  }else{
    policy.limits={cfg::LEASE_MS,cfg::START_FLOW_MS,cfg::LOST_FLOW_MS,cfg::MANUAL_MAX_MS,
                   cfg::AUTO_MAX_MS,cfg::EXTRA_FILL_MS,cfg::MIN_OFF_MS};
    if(cfg::LOCAL_OK>=0)pinMode(cfg::LOCAL_OK,INPUT_PULLUP);
    if(cfg::CONTACTOR_FEEDBACK>=0)pinMode(cfg::CONTACTOR_FEEDBACK,INPUT_PULLUP);
    pollAt=millis()-cfg::HEARTBEAT_MS;
  }
  radioOK=beginRadio();
  Serial.printf("No=%u radio=%s SAIDA_FISICA=%s chave=%s\n",ROLE,radioOK?"OK":"FALHA",
                cfg::OUTPUT_ENABLED?"HABILITADA":"DESABILITADA",cfg::keyReady()?"privada":"BANCADA");
  Serial.printf("firmware=%s manualMaxSeg=%lu som=%s\n",cfg::VERSION,
                (unsigned long)(cfg::MANUAL_MAX_MS/1000),cfg::SPEAKER_ENABLED?"ATIVO":"DESABILITADO");
  if(ROLE==House)Serial.printf("buzzer=ATIVO_NIVEL_BAIXO GPIO=%d repouso=HIGH\n",cfg::SPEAKER);
  if(ROLE==Pump&&cfg::RELAY_BENCH_ENABLED)
    Serial.printf("RELE_BANCADA=HABILITADO - BORNES VAZIOS, SEM CONTATOR/MOTOR\n");
}
void loop(){
  uint32_t now=millis();esp_task_wdt_reset();
  Frame f;if(readFrame(f)){if(ROLE==Pump)receivePump(f,now);else receiveEndpoint(f,now);}
  if(ROLE==Pump)pumpLoop(now);else if(ROLE==House)houseLoop(now);else tankLoop(now);
  serviceTx(now);
  static uint32_t logAt=0;
  if(elapsed(now,logAt,5000)){logAt=now;
    if(ROLE==Pump)Serial.printf("estado=%u comando=%u falhas=%u casa=%u caixa=%u\n",uint8_t(policy.state),policy.running,policy.faults,policy.houseFresh(now),policy.tankFresh(now));
    else if(ROLE==House)Serial.printf("auto=%u manual=%u bombaConhecida=%u bomba=%u falhas=%u\n",autoArmed,manualRequested,runningKnown,remoteRunning,remoteFaults);
    else Serial.printf("boiaBaixa=%u fluxo=%u pulsosRamal=%lu\n",floatInput.stable==cfg::FLOAT_DEMAND_LOW,hasFlow,(unsigned long)flowPulses);
  }
  delay(1);
}
