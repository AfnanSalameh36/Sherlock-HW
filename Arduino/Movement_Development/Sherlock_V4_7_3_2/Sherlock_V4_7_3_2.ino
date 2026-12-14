#include <Wire.h>
#include <VL53L0X.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// V4.7.3.2: progressive turns and odometry-guided recovery. Default build is stationary.
// Enable motor output only for a separately approved physical test build.
#ifndef SHERLOCK_ENABLE_MOTORS
#define SHERLOCK_ENABLE_MOTORS 1
#endif
const bool ENABLE_MOTORS = SHERLOCK_ENABLE_MOTORS != 0;

const byte IN1[]={4,6,8,10}, IN2[]={5,7,9,11};
const byte EA[]={2,3,18,19}, EB[]={22,23,24,25};
const int ES[]={1,-1,1,-1}, CAP[]={150,90,150,150};
const byte TOF_COUNT=6;
const byte XS[TOF_COUNT]={26,27,28,29,30,31};
const byte ADDR[TOF_COUNT]={0x30,0x31,0x32,0x33,0x34,0x35};
const char* const NAME[TOF_COUNT]={"FR","FC","FL","REAR","SIDE_LEFT","SIDE_RIGHT"};
const unsigned long I2C_HZ=50000UL; // Change only this selection for the 100 kHz comparison.
static_assert(I2C_HZ==50000UL || I2C_HZ==100000UL, "Select 50 or 100 kHz");
const unsigned long WIRE_TIMEOUT_US=10000UL;
const unsigned long RANGE_BUDGET_US=33000UL, RANGE_PERIOD_MS=60UL, POLL_MS=10UL;
const float CPR=990.0, R=0.0325, ARM=0.30;
const float KP=1.5, KI=2.0, HKP=1.5, MAX_RPM=40.0;
const float SPEED=0.12, MAX_W=0.30;
const unsigned long APPROACH_PROGRESS_MS=3000UL;
const float APPROACH_MIN_PROGRESS_M=0.02;
unsigned long progressMs=0;
float progressX=0;
const float CAUTION_SPEED=0.06;
byte rawStatus[TOF_COUNT]={0};
unsigned long valid[TOF_COUNT]={0}, noReturn[TOF_COUNT]={0};
unsigned long invalid[TOF_COUNT]={0}, errors[TOF_COUNT]={0};
unsigned long timeouts=0, maxImuUs=0, maxLoopUs=0, piDtMs=0, piGapUs=0, maxPiUs=0;
char initState[TOF_COUNT]={}; // N not attempted, F failed, C configured, R start accepted
const uint16_t STOP_MM=150, WARN_MM=300, PLAN_MM=250, TURN_SIDE_MM=250;
const uint16_t REAR_START_MM=350, REAR_STOP_MM=200, TIE_MM=30;

const float REVERSE_CM=10.0, REVERSE_SPEED=0.04;
VL53L0X tof[TOF_COUNT];
volatile long enc[4]={0}; long prev[4]={0};
float rpm[4]={0}, goal[4]={0}, integ[4]={0};
int pwm[4]={0}, lastDir[4]={0};
unsigned long stall[4]={0}, lastRange[TOF_COUNT]={0}, maxRangeGap[TOF_COUNT]={0};
bool seen[TOF_COUNT]={false};
uint16_t mm[TOF_COUNT]={0};
byte rangeState[TOF_COUNT]={0}; // 0 unknown/invalid, 1 valid, 2 OOR, 3 communication error
bool imuOK=false,tofOK=false,imuConfigured=false;
float bias[3]={0}, yaw=0, yawRate=0, prevRate=0;
float targetYaw=0, startYaw=0, x=0,y=0, distanceGoal=0;
unsigned long imuUs=0,motorMs=0,tofMs=0,printMs=0,started=0,limitMs=0,settleMs=0;
enum Mode {IDLE,FORWARD,ROTATE,SETTLE,REVERSE}; Mode mode=IDLE;
enum AutoStage {OFF,APPROACH,PLAN,TURN,VERIFY,BACKOFF,BLOCKED,SENSOR_RECOVERY,PAUSED,FAULT,RETRACE,HOME}; AutoStage stage=OFF;
const unsigned long RECOVERY_LIMIT=45000UL;
const float CLEAR_PROGRESS=0.20;
float gx=0,gy=0,recoveryX=0,recoveryY=0,encounterYaw=0;
unsigned long recoverySince=0,stableSince=0,stageMs=0,pausedSince=0;
int selectedBranch=0;
byte failedBranches=0;
bool encounter=false;
bool autoActive=false,faultLatched=false;
AutoStage interruptedStage=OFF,pausedStage=OFF;

// Positive yaw is right. Targets are cumulative offsets from H0, never from the last turn.
const int INITIAL_DEG=30, STEP_DEG=15, MAX_DEG=60;
static_assert(INITIAL_DEG>2 && STEP_DEG>4 && MAX_DEG>=INITIAL_DEG && MAX_DEG<180,
              "Check angle limits against the two-degree turn tolerance");
const int ANGLE_COUNT=1+(MAX_DEG-INITIAL_DEG)/STEP_DEG;
static_assert(ANGLE_COUNT<=8 && (MAX_DEG-INITIAL_DEG)%STEP_DEG==0, "Use up to eight whole steps");
const float POSE_TOL_M=0.025, MIN_RETURN_GAIN_M=0.01;
const byte MAX_RETURN_STEPS=8;
const uint16_t RETURN_MARGIN_MM=50;
int initialBranch=0;
byte angleIndex=0, attempted[2]={0}, failedAngles[2]={0}, adjusted=0;
bool noProgress=false, backoffInterrupted=false;
struct Leg {float sx,sy,heading; int8_t direction;};
// One forward probe per angle, one adjustment and possible extra probe per side, one initial backoff.
const byte LEG_CAPACITY=2*(ANGLE_COUNT+2)+1;
Leg trail[LEG_CAPACITY];
byte legs=0, cursor=0, returnSteps=0;
float lastReturnDistance=0;

// One budget per BACKOFF leg, including coast and temporary sensor holds.
const float BACKOFF_TOL_M=0.025f, BACKOFF_MIN_SPEED=0.030f, BACKOFF_GAIN_M=0.004f;
const unsigned long BACKOFF_STALL_MS=1000UL, BACKOFF_LIMIT_MS=6000UL;
unsigned long backoffStart=0, backoffTick=0, backoffQuiet=0;
float backoffTravel=0,backoffMark=0,backoffLast=0;
bool backoffDriving=false;
int requiredSensor=-1;

// Event lines share the telemetry writer. Never wait for serial space in a decision.
char events[6][72];
byte eventHead=0,eventCount=0;
#define NOTE(...) do { \
  if(eventCount<6){ \
    snprintf_P(events[(eventHead+eventCount)%6],sizeof(events[0]),__VA_ARGS__); \
    ++eventCount; \
  } \
} while(0)

void e0(){enc[0]+=digitalRead(EB[0])==LOW?1:-1;}
void e1(){enc[1]+=digitalRead(EB[1])==LOW?1:-1;}
void e2(){enc[2]+=digitalRead(EB[2])==LOW?1:-1;}
void e3(){enc[3]+=digitalRead(EB[3])==LOW?1:-1;}
void drive(byte i,int p){
  p=constrain(p,-CAP[i],CAP[i]); if(!ENABLE_MOTORS)p=0;
  if(p>0){digitalWrite(IN1[i],LOW);analogWrite(IN2[i],p);}
  else if(p<0){digitalWrite(IN2[i],LOW);analogWrite(IN1[i],-p);}
  else{digitalWrite(IN1[i],LOW);digitalWrite(IN2[i],LOW);}
  pwm[i]=p;
}
void zeroDrive(){for(byte i=0;i<4;i++){goal[i]=integ[i]=0;lastDir[i]=0;stall[i]=0;drive(i,0);}}
void stopAll(){zeroDrive();mode=IDLE;stage=OFF;settleMs=0;autoActive=false;}
void abortRun(const char* why){stopAll();faultLatched=true;stage=FAULT;Serial.print(F("FAULT: "));Serial.println(why);}

// AVR Boards 1.8.8 has these APIs even without WIRE_HAS_TIMEOUT.
bool wireTimedOut(){
  if(!Wire.getWireTimeoutFlag())return false;
  ++timeouts;
  Wire.clearWireTimeoutFlag();
  Wire.setClock(I2C_HZ);
  return true;
}
bool checkAddress(byte address, byte expected){
  Wire.beginTransmission(address);
  byte result=Wire.endTransmission();
  return !wireTimedOut() && result==expected; // 2 = address NACK, never accept a timeout as absence
}
bool wr(byte a,byte r,byte v){
  Wire.beginTransmission(a);
  Wire.write(r);
  Wire.write(v);
  byte result=Wire.endTransmission();
  return !wireTimedOut() && result==0;
}
bool rd(byte a,byte r,byte* b,byte n){
  Wire.beginTransmission(a);
  Wire.write(r);
  byte result=Wire.endTransmission(false);
  if(wireTimedOut() || result!=0)return false;
  byte received=Wire.requestFrom(a,n);
  if(wireTimedOut() || received!=n)return false;
  for(byte i=0;i<n;i++){
    if(!Wire.available())return false;
    b[i]=Wire.read();
  }
  return true;
}
bool gyro(float* g){byte b[6];if(!rd(0x68,0x43,b,6))return false;for(byte i=0;i<3;i++)g[i]=(int16_t)(((uint16_t)b[2*i]<<8)|b[2*i+1])/131.0;return true;}
bool initIMU(){byte b=0;imuConfigured=rd(0x68,0x75,&b,1)&&b==0x68&&wr(0x68,0x6B,1)&&wr(0x68,0x1B,0)&&wr(0x68,0x1C,0)&&wr(0x68,0x1A,3)&&wr(0x68,0x19,4);return imuConfigured;}
bool calibrate(){stopAll();imuOK=false;float sum[3]={0},lo[3]={1000,1000,1000},hi[3]={-1000,-1000,-1000},g[3];Serial.println(F("CALIBRATING - KEEP STILL"));for(int j=0;j<1000;j++){if(!gyro(g))return false;for(byte i=0;i<3;i++){sum[i]+=g[i];lo[i]=min(lo[i],g[i]);hi[i]=max(hi[i],g[i]);}delay(5);}for(byte i=0;i<3;i++){if(hi[i]-lo[i]>2)return false;bias[i]=sum[i]/1000.0;}if(!gyro(g))return false;yaw=targetYaw=0;yawRate=prevRate=-(g[2]-bias[2]);imuUs=micros();imuOK=true;Serial.println(F("IMU READY"));return true;}
void updateIMU(){
  if(!imuOK || micros()-imuUs<10000UL)return;
  float g[3];
  if(!gyro(g)){imuOK=false;abortRun("IMU I2C ERROR");return;}
  unsigned long now=micros(), gap=now-imuUs;
  maxImuUs=max(maxImuUs,gap);
  float dt=gap/1000000.0;
  imuUs=now;
  if(dt>0.05){imuOK=false;abortRun("IMU SAMPLE GAP");return;}
  yawRate=-(g[2]-bias[2]);
  yaw+=0.5*(yawRate+prevRate)*dt;
  prevRate=yawRate;
}
void shut(byte i){digitalWrite(XS[i],LOW);pinMode(XS[i],OUTPUT);}
// Pololu calls can contain multiple Wire operations. Check the sticky flag even on failure.
bool pololuOK(byte i,bool result){
  return !wireTimedOut() && result && tof[i].last_status==0;
}
bool initToF(){
  // All XSHUT lines have been held low since setup. Release one at a time without pull-ups.
  if(!checkAddress(0x29,2))return false;
  for(byte i=0;i<TOF_COUNT;i++){
    initState[i]='F';
    if(!checkAddress(ADDR[i],2))return false;
    pinMode(XS[i],INPUT);
    delay(200);
    tof[i].setTimeout(200);
    if(!checkAddress(0x29,0) || !pololuOK(i,tof[i].init()))return false;
    tof[i].setAddress(ADDR[i]);
    if(!pololuOK(i,true) || !checkAddress(ADDR[i],0) || !checkAddress(0x29,2))return false;
    if(!pololuOK(i,tof[i].setMeasurementTimingBudget(RANGE_BUDGET_US)))return false;
    initState[i]='C';
  }
  return true;
}
bool startToF(){
  for(byte i=0;i<TOF_COUNT;i++){
    initState[i]='F';
    tof[i].startContinuous(RANGE_PERIOD_MS);
    if(!pololuOK(i,true) || !checkAddress(ADDR[i],0))return false;
    initState[i]='R';
    updateIMU();
  }
  return true;
}

void pollRange(byte i){
  byte status,b[12];
  if(!rd(ADDR[i],0x13,&status,1)){
    rangeState[i]=3;
    ++errors[i];
    return;
  }
  if(!(status&7))return; // No ready result. Keep aging the previous sample.
  if(!rd(ADDR[i],0x14,b,12) || !wr(ADDR[i],0x0B,1)){
    rangeState[i]=3;
    ++errors[i];
    return;
  }
  unsigned long now=millis();
  if(seen[i])maxRangeGap[i]=max(maxRangeGap[i],now-lastRange[i]);
  seen[i]=true;
  lastRange[i]=now;
  mm[i]=((uint16_t)b[10]<<8)|b[11];
  byte raw=(b[0]>>3)&15;
  rawStatus[i]=raw;
  if(mm[i]==8190 || mm[i]==8191 || (raw==11 && mm[i]>2000 && mm[i]<=8190)){
    rangeState[i]=2;
    ++noReturn[i];
  }else if(raw==11 && mm[i]>0 && mm[i]<=2000){
    rangeState[i]=1;
    ++valid[i];
  }else{
    rangeState[i]=0;
    ++invalid[i];
  }
}
void updateToF(){
  unsigned long now=millis();
  if(!tofOK || now-tofMs<POLL_MS)return;
  tofMs=now;
  static byte i=0;
  pollRange(i);
  i=(i+1)%TOF_COUNT; // Advance on errors and not-ready polls too.
}
bool fresh(byte i){return seen[i] && millis()-lastRange[i]<=250;}
// The 35 x 30 cm chassis and sensor offsets have not been measured as a swept footprint.
const uint16_t SIDE_TURN_MIN_MM=250;
const byte REAR_SENSOR=3, LEFT_SENSOR=4, RIGHT_SENSOR=5;

bool measured(byte i){return fresh(i)&&rangeState[i]==1;}
// OOR is a status, never a measured distance. A new OOR sample, a mode
// change, pause or sensor hold must not grant another movement window.
const unsigned long REAR_OOR_LIMIT_MS=500UL;
unsigned long rearOorSince=0;
bool rearOorTiming=false, rearOorExpired=false;
void monitorRear(){
  if(measured(REAR_SENSOR)){
    rearOorTiming=rearOorExpired=false;
    return;
  }
  if(!rearOorTiming && autoActive && (mode==FORWARD || mode==REVERSE || mode==ROTATE)
     && fresh(REAR_SENSOR) && rangeState[REAR_SENSOR]==2){
    rearOorTiming=true;
    rearOorSince=millis();
  }
  if(rearOorTiming && millis()-rearOorSince>=REAR_OOR_LIMIT_MS)rearOorExpired=true;
}
bool rearProvisional(){
  return fresh(REAR_SENSOR) && rangeState[REAR_SENSOR]==2 && !rearOorExpired;
}
bool rearUsable(){return measured(REAR_SENSOR) || rearProvisional();}
bool rearCanStart(){
  return rearProvisional() || (measured(REAR_SENSOR) && mm[REAR_SENSOR]>=REAR_START_MM);
}
bool frontUsable(){
  bool anyMeasured=false;
  for(byte i=0;i<3;i++){
    if(!fresh(i)||(rangeState[i]!=1&&rangeState[i]!=2))return false;
    anyMeasured|=rangeState[i]==1;
  }
  return anyMeasured;
}
uint16_t nearest(){
  uint16_t distance=65535;
  for(byte i=0;i<3;i++)if(measured(i))distance=min(distance,mm[i]);
  return distance;
}
bool still(){for(byte i=0;i<4;i++)if(fabs(rpm[i])>2)return false;return fabs(yawRate)<=2;}

void ik(float v,float w){float f=60.0/(2*PI*R);goal[0]=goal[2]=(v+ARM*w)*f;goal[1]=goal[3]=(v-ARM*w)*f;float m=0;for(byte i=0;i<4;i++)m=max(m,(float)fabs(goal[i]));if(m>MAX_RPM)for(byte i=0;i<4;i++)goal[i]*=MAX_RPM/m;}
void encUpdate(float dt){long c[4];float d[4];noInterrupts();for(byte i=0;i<4;i++)c[i]=enc[i];interrupts();for(byte i=0;i<4;i++){long delta=(c[i]-prev[i])*ES[i];prev[i]=c[i];rpm[i]=delta*60.0/(CPR*dt);d[i]=delta*2*PI*R/CPR;}float dx=(d[0]+d[1]+d[2]+d[3])/4,dy=(d[0]-d[1]-d[2]+d[3])/4;float a=(yaw-startYaw)*PI/180;float h=yaw*PI/180;gx+=dx*cos(h)-dy*sin(h);gy+=dx*sin(h)+dy*cos(h);if(mode!=IDLE){x+=dx*cos(a)-dy*sin(a);y+=dx*sin(a)+dy*cos(a);}}

void resetSegment(){zeroDrive();x=y=0;startYaw=yaw;started=millis();settleMs=0;}
void approach(){
  resetSegment();distanceGoal=0;targetYaw=yaw;limitMs=0;
  progressMs=millis();progressX=0;mode=FORWARD;stage=APPROACH;
}
void reverseMove(){resetSegment();distanceGoal=REVERSE_CM/100.0;targetYaw=yaw;limitMs=12000;mode=REVERSE;}
void rotate(float deg){resetSegment();targetYaw=yaw+deg;limitMs=8000UL+(unsigned long)(fabs(deg)*100);mode=ROTATE;}
void beginSettle(){zeroDrive();mode=SETTLE;started=millis();settleMs=0;}

float signedAngle(float target,float current){
  float delta=fmod(target-current,360.0);
  if(delta>180.0)delta-=360.0;
  if(delta< -180.0)delta+=360.0;
  return delta;
}
byte branchBit(int branch){return branch<0?1:2;}
void clearRecovery(){
  encounter=false;
  failedBranches=adjusted=angleIndex=legs=cursor=returnSteps=0;
  selectedBranch=initialBranch=0;
  attempted[0]=attempted[1]=failedAngles[0]=failedAngles[1]=0;
  lastReturnDistance=0;
  noProgress=backoffInterrupted=false;
  requiredSensor=-1;
}
void startRecovery(){
  if(encounter)return;
  encounter=true;
  encounterYaw=yaw;
  recoveryX=gx;
  recoveryY=gy;
  recoverySince=millis();
  NOTE(PSTR("ENCOUNTER START H0_ddeg=%ld P0_mm=(%ld,%ld)"),lroundf(yaw*10),lroundf(gx*1000),lroundf(gy*1000));
}
void enter(AutoStage next){stage=next;stageMs=millis();}
void settleFor(AutoStage next){enter(next);beginSettle();}
void blocked(const char* reason){
  zeroDrive();
  mode=IDLE;
  enter(BLOCKED);
  NOTE(PSTR("BLOCKED reason=%s"),reason);
}
bool rememberLeg(int direction){
  if(legs>=LEG_CAPACITY){blocked("history limit");return false;}
  trail[legs++]={gx,gy,yaw,(int8_t)direction};
  return true;
}
bool rotationReadings(){
  return frontUsable()&&rearUsable()&&measured(LEFT_SENSOR)&&measured(RIGHT_SENSOR);
}
uint16_t turnScore(int branch){
  if(failedBranches&branchBit(branch))return 0;
  byte corner=branch<0?2:0, side=branch<0?LEFT_SENSOR:RIGHT_SENSOR;
  if(!measured(corner)||mm[corner]<TURN_SIDE_MM)return 0;
  return min(mm[corner],mm[side]);
}
int frontLimit(uint16_t threshold){
  for(byte i=0;i<3;i++)if(measured(i)&&mm[i]<=threshold)return i;
  return -1;
}
int sweepLimit(){
  int i=frontLimit(STOP_MM);
  if(i>=0)return i;
  if(measured(REAR_SENSOR) && mm[REAR_SENSOR]<=STOP_MM)return REAR_SENSOR;
  if(mm[LEFT_SENSOR]<SIDE_TURN_MIN_MM)return LEFT_SENSOR;
  if(mm[RIGHT_SENSOR]<SIDE_TURN_MIN_MM)return RIGHT_SENSOR;
  return -1;
}
void reportLimit(const char* action,int i){
  if(i==REAR_SENSOR && !measured(i))NOTE(PSTR("%s: REAR unavailable"),action);
  else if(i>=0)NOTE(PSTR("%s: %s %u mm"),action,NAME[i],mm[i]);
}
// Project global odometry onto the original reverse axis. Segment resets cannot
// refund travel. Only net progress advances the watchdog's high-water mark.
void sampleBackoff(){
  const Leg &leg=trail[legs-1];
  float h=leg.heading*PI/180;
  float net=(leg.sx-gx)*cos(h)+(leg.sy-gy)*sin(h);
  if(net>backoffLast)backoffTravel+=net-backoffLast;
  backoffLast=net;
  unsigned long now=millis();
  if(backoffDriving)backoffQuiet+=now-backoffTick;
  backoffTick=now;
  if(net-backoffMark>=BACKOFF_GAIN_M){
    backoffMark=net;
    backoffQuiet=0;
  }
}
void rememberInterruption(){
  if(stage==BACKOFF && mode==REVERSE){
    sampleBackoff();
    backoffDriving=false;
    backoffInterrupted=true;
  }
  if(stage==RETRACE)lastReturnDistance=0; // A forced stop isn't evidence of no progress.
}
void holdSensors(int sensor){
  rememberInterruption();
  interruptedStage=stage;
  zeroDrive();
  mode=IDLE;
  requiredSensor=sensor;
  enter(SENSOR_RECOVERY);
  stableSince=0;
  if(sensor<0){
    for(byte i=0;i<TOF_COUNT;i++){
      if(!fresh(i)||rangeState[i]==0||rangeState[i]==3||(i==REAR_SENSOR&&!rearUsable())||(i>REAR_SENSOR&&!measured(i))){
        sensor=i;break;
      }
    }
  }
  if(sensor<0)NOTE(PSTR("HOLD all front OOR"));
  else if(sensor==REAR_SENSOR && fresh(REAR_SENSOR) && rangeState[REAR_SENSOR]==2 && rearOorExpired)
    NOTE(PSTR("HOLD REAR provisional limit"));
  else NOTE(PSTR("HOLD %s %s"),NAME[sensor],rangeState[sensor]==3?"I2C":!fresh(sensor)?"STALE":rangeState[sensor]==2?"OOR":"INVALID");
}
bool readyFor(AutoStage next){
  if(!frontUsable() || !rearUsable())return false;
  if(next==APPROACH || !encounter)return true;
  return rotationReadings() && (requiredSensor<0 || measured(requiredSensor));
}
bool newFrame(unsigned long now){
  // All receipts must postdate the last settled stop, including after an interruption.
  for(byte i=0;i<TOF_COUNT;i++)if(now-lastRange[i]>=now-stageMs)return false;
  return true;
}
void returnStopped(const char* reason){
  NOTE(PSTR("BACKTRACK STOP %s"),reason);
  settleFor(HOME);
}
int sideLimit(uint16_t minimum){
  if(mm[LEFT_SENSOR]<minimum)return LEFT_SENSOR;
  if(mm[RIGHT_SENSOR]<minimum)return RIGHT_SENSOR;
  return -1;
}
const char* backoffEnd();
void safetyCheck(){
  monitorRear();
  if(!autoActive||stage==BLOCKED)return;
  if(encounter && millis()-recoverySince>=RECOVERY_LIMIT){blocked("45 s limit");return;}
  if(mode==IDLE||mode==SETTLE)return;
  if(!imuOK){abortRun("IMU NOT READY");return;}
  if(!readyFor(stage)){holdSensors(-1);return;}
  if(mode==ROTATE){
    int stop=sweepLimit();
    if(stop>=0){
      reportLimit("SWEEP STOP",stop);
      if(stage==RETRACE)returnStopped("sweep");
      else settleFor(stage);
    }
    return;
  }
  if(mode==REVERSE || stage==RETRACE){
    if(mode==FORWARD){
      for(byte i=0;i<3;i++)if(!measured(i)){holdSensors(i);return;}
    }
    int stop=sideLimit(stage==RETRACE?SIDE_TURN_MIN_MM:STOP_MM+1);
    if(mode==REVERSE && measured(REAR_SENSOR) && mm[REAR_SENSOR]<=REAR_STOP_MM)stop=REAR_SENSOR;
    if(mode==FORWARD && nearest()<=PLAN_MM)stop=frontLimit(PLAN_MM);
    if(stop>=0){
      reportLimit("TRANSLATION STOP",stop);
      if(stage==RETRACE)returnStopped("clearance");
      else settleFor(BACKOFF);
    }else if(stage==BACKOFF){
      const char* why=backoffEnd();
      if(why){
        NOTE(PSTR("BACKOFF STOP %s"),why);
        settleFor(BACKOFF);
      }
    }
    return;
  }
  if(mode==FORWARD && nearest()<=PLAN_MM){
    startRecovery();
    settleFor(selectedBranch?VERIFY:PLAN);
  }
}
void finishSegment(){
  zeroDrive();
  mode=IDLE;
  enter(stage);
}

int targetOffset(){return selectedBranch*(INITIAL_DEG+angleIndex*STEP_DEG);}
float branchDelta(){return signedAngle(encounterYaw+targetOffset(),yaw);}
byte branchIndex(){return selectedBranch<0?0:1;}
byte angleBit(){return (byte)(1U<<angleIndex);}
void exhaust(){
  failedBranches|=branchBit(selectedBranch);
  NOTE(PSTR("%s DIRECTION EXHAUSTED"),selectedBranch<0?"LEFT":"RIGHT");
  if(failedBranches==3){blocked("both directions exhausted");return;}
  cursor=legs;
  lastReturnDistance=0;
  NOTE(PSTR("BACKTRACK START legs=%u"),cursor);
  enter(RETRACE);
}
void adjustOrFinish(){
  // For measured rear returns retain 350 mm: 100 mm nominal travel + 200 mm rear stop + 50 mm reserve.
  byte bit=selectedBranch?branchBit(selectedBranch):4;
  int stop=sideLimit(STOP_MM+1);
  if(!rearCanStart())stop=REAR_SENSOR;
  if(stop>=0)reportLimit("NO BACKOFF",stop);
  else if(!(adjusted&bit)){
    if(!rememberLeg(-1))return;
    adjusted|=bit;
    NOTE(PSTR("BACKWARD ADJUSTMENT REQUIRED"));
    backoffStart=backoffTick=millis();
    backoffQuiet=0;
    backoffTravel=backoffMark=backoffLast=0;
    backoffDriving=backoffInterrupted=false;
    enter(BACKOFF);
    reverseMove();
    return;
  }else NOTE(PSTR("BACKOFF already used"));
  if(selectedBranch)exhaust();
  else blocked("no safe turn or backoff");
}
// Called only with fresh recovery readings. Never use a failed branch or
// an already exhausted angle as justification for another turn.
bool backoffGoal(){
  if(selectedBranch && fabs(branchDelta())<=2)return nearest()>PLAN_MM;
  if(sweepLimit()>=0)return false;
  return selectedBranch ? turnScore(selectedBranch)>0 : (turnScore(-1)||turnScore(1));
}
const char* backoffEnd(){
  if(backoffGoal())return "clearance";
  if(backoffTravel>=REVERSE_CM/100.0f-BACKOFF_TOL_M)return "distance";
  if(backoffQuiet>=BACKOFF_STALL_MS)return "no progress";
  if(millis()-backoffStart>=BACKOFF_LIMIT_MS)return "time limit";
  return nullptr;
}
void tryAngle(){
  // A missing corner while advancing the index must resume this target, not VERIFY.
  enter(TURN);
  byte corner=selectedBranch<0?2:0;
  int stop=sweepLimit();
  if(!measured(corner)){holdSensors(corner);return;}
  if(mm[corner]<TURN_SIDE_MM)stop=corner;
  if(stop>=0){
    reportLimit("TURN UNSAFE",stop);
    adjustOrFinish();
    return;
  }
  if(fabs(branchDelta())<=2){enter(VERIFY);return;}
  attempted[branchIndex()]|=angleBit();
  NOTE(PSTR("%s TURN H0 offset=%d deg"),angleIndex?"PROGRESSIVE":"INITIAL",targetOffset());
  rotate(branchDelta());
}
void plan(){
  if(!encounter && nearest()>PLAN_MM){approach();return;}
  if(!encounter){startRecovery();enter(PLAN);return;}
  bool safe=sweepLimit()<0;
  uint16_t left=safe?turnScore(-1):0,right=safe?turnScore(1):0;
  if(!left&&!right){
    int stop=sweepLimit();
    if(stop>=0)reportLimit("SWEEP UNSAFE",stop);
    else{
      for(int dir=-1;dir<=1;dir+=2){
        if(failedBranches&branchBit(dir))continue;
        byte corner=dir<0?2:0;
        if(!measured(corner)){holdSensors(corner);return;}
        reportLimit("CORNER BELOW TURN MIN",corner);
      }
    }
    adjustOrFinish();
    return;
  }
  selectedBranch=left&&(!right||left>right+TIE_MM)?-1:1;
  if(!initialBranch)initialBranch=selectedBranch;
  angleIndex=0;
  NOTE(PSTR("%s DIRECTION %s"),failedBranches?"OPPOSITE":"INITIAL",selectedBranch<0?"LEFT":"RIGHT");
  tryAngle();
}
void verifyAngle(){
  if(!noProgress && nearest()>PLAN_MM){
    if(!rememberLeg(1))return;
    NOTE(PSTR("VERIFY clear, checking forward progress"));
    approach();
    return;
  }
  if(noProgress)NOTE(PSTR("VERIFY no forward progress"));
  else reportLimit("VERIFY BLOCKED",frontLimit(PLAN_MM));
  noProgress=false;
  failedAngles[branchIndex()]|=angleBit();
  if(angleIndex+1>=ANGLE_COUNT){adjustOrFinish();return;}
  ++angleIndex;
  tryAngle();
}

// Undo translations in reverse order, projecting the measured residual onto the
// original travel axis. Never issue a correction outside the recorded corridor.
void retrace(){
  if(!cursor || hypot(gx-recoveryX,gy-recoveryY)<=POSE_TOL_M){enter(HOME);return;}
  const Leg &leg=trail[cursor-1];
  float dx=gx-leg.sx,dy=gy-leg.sy,dist=hypot(dx,dy);
  if(dist<=POSE_TOL_M){--cursor;lastReturnDistance=0;return;}
  if(returnSteps>=MAX_RETURN_STEPS){returnStopped("step limit");return;}
  if(lastReturnDistance>0 && lastReturnDistance-dist<MIN_RETURN_GAIN_M){
    returnStopped("no distance gain");return;
  }
  lastReturnDistance=0;
  float h=leg.heading*PI/180;
  float along=leg.direction*(dx*cos(h)+dy*sin(h));
  if(along<=0.015 || fabs(dy*cos(h)-dx*sin(h))>POSE_TOL_M){
    returnStopped("off recorded path");return;
  }
  float delta=signedAngle(leg.heading,yaw);
  if(fabs(delta)>2){
    int stop=sweepLimit();
    if(stop>=0){reportLimit("RETURN TURN",stop);returnStopped("sweep");return;}
    ++returnSteps;
    rotate(delta);
    return;
  }
  float step=min(along,REVERSE_CM/100.0f);
  bool backward=leg.direction>0;
  int stop=sideLimit(SIDE_TURN_MIN_MM);
  if(backward){
    if(!rearCanStart())stop=REAR_SENSOR;
  }else{
    // Reverse the earlier backoff only where there is room to stop in front.
    for(byte i=0;i<3;i++)if(!measured(i)){holdSensors(i);return;}
    uint16_t need=PLAN_MM+RETURN_MARGIN_MM+(uint16_t)ceil(step*1000);
    int front=frontLimit(need-1);
    if(front>=0)stop=front;
  }
  if(stop>=0){reportLimit("RETURN UNSAFE",stop);returnStopped("clearance");return;}
  ++returnSteps;
  lastReturnDistance=dist;
  resetSegment();
  distanceGoal=step;
  targetYaw=yaw+delta;
  limitMs=12000;
  mode=backward?REVERSE:FORWARD;
  NOTE(PSTR("BACKTRACK %s %ld mm"),backward?"REVERSE":"FORWARD",lroundf(step*1000));
}
void restoreHeading(){
  float delta=signedAngle(encounterYaw,yaw);
  if(fabs(delta)>2){
    int stop=sweepLimit();
    if(stop>=0){reportLimit("H0 TURN UNSAFE",stop);blocked("cannot restore H0");return;}
    rotate(delta);
    return;
  }
  float error=hypot(gx-recoveryX,gy-recoveryY);
  if(error<=POSE_TOL_M)NOTE(PSTR("P0 RESTORED WITHIN TOLERANCE"));
  else NOTE(PSTR("P0 OFFSET %ld mm, reassess here"),lroundf(error*1000));
  NOTE(PSTR("H0 RESTORED, TRYING OPPOSITE DIRECTION"));
  selectedBranch=0;
  enter(PLAN);
}
void updateAuto(){
  if(!autoActive||faultLatched||mode!=IDLE||stage==BLOCKED)return;
  unsigned long now=millis();
  if(encounter && now-recoverySince>=RECOVERY_LIMIT){blocked("45 s limit");return;}
  if(backoffInterrupted){
    sampleBackoff();
    if(now-backoffStart>=BACKOFF_LIMIT_MS){
      backoffInterrupted=false;
      NOTE(PSTR("BACKOFF expired in hold"));
    }
  }
  if(stage==SENSOR_RECOVERY){
    if(!readyFor(interruptedStage)||!still()){stableSince=0;return;}
    if(!stableSince)stableSince=now;
    if(now-stableSince<1000UL)return;
    requiredSensor=-1;
    enter(interruptedStage);
    NOTE(PSTR("SENSORS stable, reassess"));
    return;
  }
  if(!still())return;
  if(!readyFor(stage)){holdSensors(-1);return;}
  if(encounter && stage!=APPROACH && !newFrame(now))return;
  switch(stage){
    case PLAN: plan();break;
    case TURN: tryAngle();break; // Resume the same absolute target after a hold.
    case VERIFY: if(now-stageMs>=500UL)verifyAngle();break;
    case BACKOFF:
      if(backoffInterrupted){
        backoffInterrupted=false;
        const Leg &leg=trail[legs-1];
        float remaining=REVERSE_CM/100.0f-backoffTravel;
        if(!backoffEnd() && rearCanStart() && sideLimit(STOP_MM+1)<0 &&
           fabs(signedAngle(leg.heading,yaw))<=2){
          reverseMove();
          distanceGoal=remaining;
          break;
        }
        NOTE(PSTR("BACKOFF resume declined"));
      }
      sampleBackoff();
      NOTE(PSTR("BACKOFF END travel_mm=%ld"),lroundf(backoffTravel*1000));
      if(!selectedBranch)plan();
      else if(fabs(branchDelta())<=2)enter(VERIFY);
      else tryAngle();
      break;
    case RETRACE: retrace();break;
    case HOME: restoreHeading();break;
    case APPROACH: // Interrupted forward movement keeps its original progress origin.
      if(nearest()<=PLAN_MM){
        startRecovery();
        enter(selectedBranch?VERIFY:PLAN);
      }else{
        progressMs=millis();progressX=x;
        mode=FORWARD;
      }
      break;
    default: break;
  }
}
void serialUpdate(){
  static char line[12];
  static byte length=0;
  static bool discard=false;
  for(byte n=0;n<24&&Serial.available();n++){
    char c=Serial.read();
    if(c=='\r')continue;
    if(c!='\n'){
      if(length<sizeof(line)-1)line[length++]=c;
      else discard=true;
      continue;
    }
    line[length]=0;
    length=0;
    bool complete=!discard;
    discard=false;
    if(!complete||faultLatched)continue;
    if(!strcmp(line,"S")||!strcmp(line,"PAUSE")){
      if(autoActive){
        rememberInterruption();
        pausedStage=stage;
        pausedSince=millis();
        autoActive=false;
        zeroDrive();
        mode=IDLE;
        stage=PAUSED;
      }
    }else if(!strcmp(line,"AUTO")&&stage==OFF&&ENABLE_MOTORS&&imuOK&&frontUsable()&&still()){
      clearRecovery();
      autoActive=true;
      settleFor(PLAN);
    }else if(!strcmp(line,"RESUME")&&stage==PAUSED&&ENABLE_MOTORS&&imuOK&&frontUsable()&&still()){
      if(encounter)recoverySince+=millis()-pausedSince;
      autoActive=true;
      if(pausedStage==SENSOR_RECOVERY)stableSince=0;
      settleFor(pausedStage);
    }else if(!strcmp(line,"STOP")&&(autoActive||stage==PAUSED)){
      stopAll();
      clearRecovery();
    }
  }
}

void movement(){
 if(mode==IDLE)return;
 if(mode==SETTLE){zeroDrive();if(millis()-started>3000){abortRun("SETTLE TIMEOUT");return;}if(still()){if(!settleMs)settleMs=millis();if(millis()-settleMs>=500)finishSegment();}else settleMs=0;return;}
 if(!(autoActive&&stage==APPROACH&&mode==FORWARD)&&millis()-started>limitMs){abortRun("MOTION TIMEOUT");return;}
 float w=constrain(HKP*(targetYaw-yaw)*PI/180,-MAX_W,MAX_W);
  if(mode==ROTATE){
    if(fabs(targetYaw-yaw)<=2){settleFor(stage==TURN?VERIFY:stage);return;}
    ik(0,w);return;
  }
 if(mode==REVERSE && stage==BACKOFF){
   sampleBackoff();
   const char* why=backoffEnd();
   if(why){
     NOTE(PSTR("BACKOFF STOP %s"),why);
     settleFor(BACKOFF);
     return;
   }
   backoffDriving=true;
   float remaining=REVERSE_CM/100.0f-backoffTravel;
   float v=constrain(remaining*0.8f,BACKOFF_MIN_SPEED,REVERSE_SPEED);
   // Keep both wheel groups above the floor while preserving the reverse sign.
   float correction=(v-BACKOFF_MIN_SPEED)/ARM;
   w=constrain(w,-correction,correction);
   ik(-v,w);
   return;
 }
 if(mode==REVERSE){float remaining=distanceGoal+x;if(remaining<=0.015){beginSettle();return;} // limit heading correction so neither side drives forward
 float v=min(REVERSE_SPEED,remaining*0.8);w=constrain(w,-v/ARM,v/ARM);ik(-v,w);return;}
  if(stage==RETRACE){
    float remaining=distanceGoal-x;
    if(remaining<=0.015){beginSettle();return;}
    float v=min(REVERSE_SPEED,remaining*0.8);
    w=constrain(w,-v/ARM,v/ARM);
    ik(v,w);return;
  }
  if(millis()-progressMs>=APPROACH_PROGRESS_MS){
    if(x-progressX<APPROACH_MIN_PROGRESS_M){
      startRecovery();
      noProgress=selectedBranch!=0;
      settleFor(selectedBranch?VERIFY:PLAN);
      return;
    }
    progressMs=millis();
    progressX=x;
  }
  if(encounter&&x>=CLEAR_PROGRESS&&hypot(gx-recoveryX,gy-recoveryY)>=0.10){
    NOTE(PSTR("RECOVERY SUCCESS"));
    clearRecovery();
  }
  float v=nearest()<=WARN_MM?CAUTION_SPEED:SPEED;
  w=constrain(w,-v/ARM,v/ARM);
  ik(v,w);
}

void piControl(float dt){for(byte i=0;i<4;i++){if(mode==IDLE||mode==SETTLE||fabs(goal[i])<0.1||!ENABLE_MOTORS){integ[i]=0;stall[i]=0;drive(i,0);continue;}int dir=goal[i]>0?1:-1;if(lastDir[i]&&lastDir[i]!=dir){integ[i]=0;stall[i]=0;drive(i,0);if(fabs(rpm[i])>2)continue;}lastDir[i]=dir;float target=fabs(goal[i]),measured=dir*rpm[i];if(measured<-3){abortRun("WRONG WHEEL DIRECTION");return;}float err=target-measured,ni=integ[i]+err*dt,c=KP*err+KI*ni;if((c>=0&&c<=CAP[i])||(c>CAP[i]&&err<0)||(c<0&&err>0))integ[i]=ni;if(target>=5&&millis()-started>1500&&measured<target*.25&&abs(pwm[i])>=CAP[i]*.9){if(!stall[i])stall[i]=millis();if(millis()-stall[i]>500){abortRun("MOTOR STALL");return;}}else stall[i]=0;drive(i,dir*(int)constrain(KP*err+KI*integ[i],0.0,(float)CAP[i]));}}
// One line formatted per pass at most. Only enqueue bytes that fit in the TX ring.
void telemetry(){
  static char buf[120];
  const byte rangeEnd=TOF_COUNT+3;
#if SHERLOCK_ENABLE_MOTORS
  const byte frameEnd=rangeEnd+4;
#else
  const byte frameEnd=rangeEnd;
#endif
  static byte offset=0, length=0, row=frameEnd;
  if(offset==length){
    if(eventCount){
      length=snprintf_P(buf,sizeof(buf),PSTR("%s\r\n"),events[eventHead]);
      eventHead=(eventHead+1)%6;
      --eventCount;
      offset=0;
    }else{
      unsigned long now=millis();
      if(row==frameEnd){
        if(now-printMs<1000UL)return;
        printMs=now;
        row=0;
      }
      int n;
      if(row==0){
        n=snprintf_P(buf,sizeof(buf),PSTR("V4.7.3.2 ms=%lu Hz=%lu imu=%u tof=%u to=%lu en=%u stage=%u fail=%u branch=%d\r\n"),
                     now,I2C_HZ,imuOK,tofOK,timeouts,ENABLE_MOTORS,stage,failedBranches,selectedBranch);
      }else if(row==1){
        n=snprintf_P(buf,sizeof(buf),PSTR("us imu_max=%lu loop_max=%lu pi=%lu pi_max=%lu dt_ms=%lu\r\n"),
                     maxImuUs,maxLoopUs,piGapUs,maxPiUs,piDtMs);
      }else if(row==2){
        n=snprintf_P(buf,sizeof(buf),PSTR("heading_0.1deg yaw=%d H0=%d target=%d encounter=%u first=%d try=%u/%u bad=%u/%u legs=%u adj=%u ret=%u\r\n"),
                     (int)lroundf(10*signedAngle(yaw,0)),(int)lroundf(10*signedAngle(encounterYaw,0)),
                     (int)lroundf(10*signedAngle(targetYaw,0)),(unsigned)encounter,initialBranch,
                     attempted[0],attempted[1],failedAngles[0],failedAngles[1],legs,adjusted,returnSteps);
#if SHERLOCK_ENABLE_MOTORS
      }else if(row>=rangeEnd){
        byte wheel=row-rangeEnd; // 0 FL, 1 FR, 2 rear left, 3 rear right.
        n=snprintf_P(buf,sizeof(buf),PSTR("wheel=%u target_0.1rpm=%ld measured_0.1rpm=%ld pwm=%d\r\n"),
                     (unsigned)wheel,lroundf(10*goal[wheel]),lroundf(10*rpm[wheel]),pwm[wheel]);
#endif
      }else{
        byte i=row-3;
        char state=rangeState[i]==3?'E':!seen[i]?'U':rangeState[i]==1?'V':rangeState[i]==2?'O':'I';
        unsigned long age=seen[i]?now-lastRange[i]:0;
        n=snprintf_P(buf,sizeof(buf),PSTR("%s %c %c%c mm=%u raw=%u age=%lu gap=%lu V/I/O/E=%lu/%lu/%lu/%lu\r\n"),
                     NAME[i],initState[i],state,fresh(i)?' ':'*',mm[i],rawStatus[i],age,maxRangeGap[i],
                     valid[i],invalid[i],noReturn[i],errors[i]);
      }
      ++row;
      if(n<=0 || (size_t)n>=sizeof(buf))return;
      length=n;
      offset=0;
    }
  }
  int room=Serial.availableForWrite();
  if(room>0)offset+=Serial.write((const uint8_t*)buf+offset,min(room,length-offset));
}

void setup(){
  Serial.begin(115200);
  for(byte i=0;i<4;i++){
    digitalWrite(IN1[i],LOW);digitalWrite(IN2[i],LOW);
    pinMode(IN1[i],OUTPUT);pinMode(IN2[i],OUTPUT);
    pinMode(EA[i],INPUT_PULLUP);pinMode(EB[i],INPUT_PULLUP);
  }
  stopAll();
  attachInterrupt(digitalPinToInterrupt(EA[0]),e0,RISING);
  attachInterrupt(digitalPinToInterrupt(EA[1]),e1,RISING);
  attachInterrupt(digitalPinToInterrupt(EA[2]),e2,RISING);
  attachInterrupt(digitalPinToInterrupt(EA[3]),e3,RISING);
  for(byte i=0;i<TOF_COUNT;i++){
    shut(i);
    initState[i]='N';
  }
  Wire.begin();
  Wire.setWireTimeout(WIRE_TIMEOUT_US,true);
  Wire.clearWireTimeoutFlag();
  Wire.setClock(I2C_HZ);
  Serial.println(F("SHERLOCK V4.7.3.2 / AUTO, PAUSE, RESUME, STOP"));
  delay(500);
  if(!initIMU())abortRun("IMU INIT FAILED");
  bool configured=initToF();
  Wire.setClock(I2C_HZ);
  if(imuConfigured){
    delay(3000); // Baseline startup settling only. No ranging during calibration.
    if(!calibrate())abortRun("CALIBRATION FAILED");
  }
  tofOK=configured && startToF();
  Wire.setClock(I2C_HZ);
  if(!tofOK){
    for(byte i=0;i<TOF_COUNT;i++)shut(i);
    abortRun("TOF INIT FAILED");
  }
  motorMs=tofMs=millis();
}

void loop(){
  static unsigned long lastLoopUs=0, lastPiUs=0;
  static bool haveLoop=false, havePi=false;
  unsigned long nowUs=micros();
  if(haveLoop)maxLoopUs=max(maxLoopUs,nowUs-lastLoopUs);
  lastLoopUs=nowUs;
  haveLoop=true;
  updateIMU();
  updateToF();
  updateIMU();
  serialUpdate();
  safetyCheck();
  unsigned long now=millis();
  if(now-motorMs>=100){
    piDtMs=now-motorMs;
    float dt=piDtMs/1000.0;
    motorMs=now;
    encUpdate(dt);
    movement();
    updateAuto();
    safetyCheck();
    nowUs=micros();
    if(havePi){
      piGapUs=nowUs-lastPiUs;
      maxPiUs=max(maxPiUs,piGapUs);
    }
    lastPiUs=nowUs;
    havePi=true;
    piControl(dt);
  }
  telemetry();
}
