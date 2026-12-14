// Empty hardware substitute for the host-only tests. No device or serial I/O.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <cassert>
using byte=uint8_t;
#define F(s) s
#define PSTR(s) s
#define snprintf_P snprintf
#define PI 3.141592653589793
#define min(a,b) ((a)<(b)?(a):(b))
#define max(a,b) ((a)>(b)?(a):(b))
#define constrain(a,b,c) min(max(a,b),c)
enum {LOW=0, INPUT=0, OUTPUT=1, INPUT_PULLUP=2, RISING=3};
unsigned long clockMs=0;
unsigned long millis(){return clockMs;}
unsigned long micros(){return clockMs*1000;}
void delay(unsigned long ms){clockMs+=ms;}
void pinMode(byte,int){}
void digitalWrite(byte,int v){assert(v==LOW);}
void analogWrite(byte,int){assert(false && "no hardware output in simulation");}
int digitalRead(byte){return LOW;}
int digitalPinToInterrupt(byte i){return i;}
void attachInterrupt(int,void(*)(),int){}
void noInterrupts(){}
void interrupts(){}
struct {
  std::string input,output;
  void begin(long){}
  int available(){return (int)input.size();}
  int read(){char c=input.front();input.erase(0,1);return c;}
  void print(const char*){}
  void println(const char*){}
  int availableForWrite(){return 16;}
  int write(const uint8_t* data,int n){assert(n<=16);output.append((const char*)data,n);return n;}
} Serial;
struct {
  void begin(){}
  void setWireTimeout(unsigned long,bool){}
  bool getWireTimeoutFlag(){return false;}
  void clearWireTimeoutFlag(){}
  void setClock(unsigned long){}
  void beginTransmission(byte){}
  byte endTransmission(bool=true){return 0;}
  void write(byte){}
  byte requestFrom(byte,byte){return 0;}
  bool available(){return false;}
  int read(){return -1;}
} Wire;
