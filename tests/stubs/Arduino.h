#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <vector>
#define IRAM_ATTR
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define RISING 3
inline uint32_t fakeNow=0;
inline int fakePins[32]={};
inline uint32_t millis(){return fakeNow;}
inline void delay(uint32_t ms){fakeNow+=ms;}
inline int digitalRead(int pin){return fakePins[pin];}
struct PinEvent { bool mode; int pin,value; };
inline std::vector<PinEvent> pinEvents;
inline void digitalWrite(int pin,int value){pinEvents.push_back({false,pin,value});fakePins[pin]=value;}
inline void pinMode(int pin,int mode){pinEvents.push_back({true,pin,mode});}
inline int digitalPinToInterrupt(int p){return p;}
inline void attachInterrupt(int,void(*)(),int){}
inline void noInterrupts(){}
inline void interrupts(){}
inline unsigned toneCalls=0,noToneCalls=0;
inline void tone(int,unsigned int){toneCalls++;}
inline void noTone(int){noToneCalls++;}
inline unsigned pwmSetupCalls=0,pwmAttachCalls=0,pwmWriteCalls=0,pwmDuty=0;
inline double ledcSetup(uint8_t,double frequency,uint8_t){pwmSetupCalls++;return frequency;}
inline void ledcAttachPin(uint8_t,uint8_t){pwmAttachCalls++;}
inline void ledcWrite(uint8_t,uint32_t duty){pwmWriteCalls++;pwmDuty=duty;}
struct SerialStub{
 void begin(int){}
 template<typename... A>void printf(const char*,A...){}
};
inline SerialStub Serial;
