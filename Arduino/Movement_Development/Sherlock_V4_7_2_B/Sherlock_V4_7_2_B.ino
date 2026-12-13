#include <Wire.h>
#include <VL53L0X.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// V4.7.2-B: supervised development of autonomous movement and local recovery.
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
enum AutoStage {OFF,APPROACH,PLAN,TURN,VERIFY,BACKOFF,BLOCKED,SENSOR_RECOVERY,PAUSED,FAULT}; AutoStage stage=OFF;
const unsigned long RECOVERY_LIMIT=45000UL;
const float CLEAR_PROGRESS=0.20;
float gx=0,gy=0,recoveryX=0,recoveryY=0,encounterYaw=0;
unsigned long recoverySince=0,stableSince=0,stageMs=0,pausedSince=0;
int selectedBranch=0;
byte failedBranches=0;
bool encounter=false,reversePending=false,reverseUsed=false;
bool autoActive=false,faultLatched=false;
AutoStage interruptedStage=OFF,pausedStage=OFF;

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
  failedBranches=0;
  selectedBranch=0;
  reversePending=false;
  reverseUsed=false;
}
void startRecovery(){
  if(encounter)return;
  encounter=true;
  encounterYaw=yaw;
  recoveryX=gx;
  recoveryY=gy;
  recoverySince=millis();
}
void replan(){stage=PLAN;beginSettle();}
void failBranch(bool preferBackoff){
  startRecovery();
  reversePending=preferBackoff||selectedBranch!=0;
  if(selectedBranch){
    failedBranches|=branchBit(selectedBranch);
    reverseUsed=false;
    selectedBranch=0;
  }
  replan();
}
void holdSensors(){
  interruptedStage=stage;
  zeroDrive();
  mode=IDLE;
  stage=SENSOR_RECOVERY;
  stableSince=0;
}
bool rotationReadings(){
  return frontUsable()&&measured(REAR_SENSOR)&&measured(LEFT_SENSOR)&&measured(RIGHT_SENSOR);
}
bool rotationClear(){
  return nearest()>STOP_MM&&mm[REAR_SENSOR]>STOP_MM&&
         mm[LEFT_SENSOR]>=SIDE_TURN_MIN_MM&&mm[RIGHT_SENSOR]>=SIDE_TURN_MIN_MM;
}
void safetyCheck(){
  if(!autoActive||mode==IDLE||mode==SETTLE)return;
  if(!imuOK){abortRun("IMU NOT READY");return;}

  if(mode==REVERSE){
    if(!measured(REAR_SENSOR)){holdSensors();return;}
    if(mm[REAR_SENSOR]<=REAR_STOP_MM){replan();return;}
    return;
  }

  if(!frontUsable()){holdSensors();return;}
  if(mode==FORWARD&&nearest()<=PLAN_MM){failBranch(false);return;}
  if(mode==ROTATE){
    if(!rotationReadings()){holdSensors();return;}
    if(!rotationClear())failBranch(true);
  }
}
uint16_t turnScore(int branch){
  if(failedBranches&branchBit(branch))return 0;
  byte corner=branch<0?2:0, side=branch<0?LEFT_SENSOR:RIGHT_SENSOR;
  if(!measured(corner)||mm[corner]<TURN_SIDE_MM)return 0;
  return min(mm[corner],mm[side]);
}
void finishSegment(){
  zeroDrive();
  mode=IDLE;
  if(stage==TURN){stage=VERIFY;stageMs=millis();}
  else if(stage==BACKOFF)stage=PLAN;
}
void updateAuto(){
  if(!autoActive||faultLatched||mode!=IDLE)return;
  unsigned long now=millis();
  if(encounter&&now-recoverySince>=RECOVERY_LIMIT){
    stage=BLOCKED;
    return;
  }
  if(stage==SENSOR_RECOVERY){
    bool ready=frontUsable();
    if(interruptedStage==TURN)ready=rotationReadings();
    if(interruptedStage==BACKOFF)ready=ready&&measured(REAR_SENSOR);
    if(!ready||!still()){stableSince=0;return;}
    if(!stableSince)stableSince=now;
    if(now-stableSince<1000UL)return;
    stage=interruptedStage==APPROACH&&selectedBranch?VERIFY:PLAN;
    stageMs=now;
  }
  if(stage==VERIFY){
    if(!still()||now-stageMs<500UL)return;
    if(!frontUsable()){holdSensors();return;}
    if(nearest()<=PLAN_MM)failBranch(true);
    else approach();
    return;
  }
  if(stage!=PLAN||!still()||!frontUsable())return;
  if(!encounter&&nearest()>PLAN_MM){approach();return;}
  startRecovery();

  bool canTurn=rotationReadings()&&rotationClear();
  uint16_t left=canTurn?turnScore(-1):0, right=canTurn?turnScore(1):0;
  bool canReverse=!reverseUsed&&measured(REAR_SENSOR)&&mm[REAR_SENSOR]>=REAR_START_MM;
  if(canReverse&&(reversePending||(!left&&!right))){
    reverseUsed=true;
    reversePending=false;
    stage=BACKOFF;
    reverseMove();
    return;
  }
  if(!rotationReadings()&&failedBranches!=3){
    holdSensors();
    interruptedStage=TURN;
    return;
  }
  if(!left&&!right){stage=BLOCKED;return;}

  reversePending=false;
  // Reacquire an interrupted turn against the same absolute target.
  if(!(selectedBranch<0?left:selectedBranch>0?right:0)){
    selectedBranch=left&&(!right||left>right+TIE_MM)?-1:1;
  }
  stage=TURN;
  rotate(signedAngle(encounterYaw+selectedBranch*30.0,yaw));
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
        pausedStage=stage==SENSOR_RECOVERY?interruptedStage:stage;
        pausedSince=millis();
        autoActive=false;
        zeroDrive();
        mode=IDLE;
        stage=PAUSED;
      }
    }else if(!strcmp(line,"AUTO")&&stage==OFF&&ENABLE_MOTORS&&imuOK&&frontUsable()&&still()){
      clearRecovery();
      autoActive=true;
      replan();
    }else if(!strcmp(line,"RESUME")&&stage==PAUSED&&ENABLE_MOTORS&&imuOK&&frontUsable()&&still()){
      if(encounter)recoverySince+=millis()-pausedSince;
      autoActive=true;
      if(selectedBranch&&(pausedStage==VERIFY||pausedStage==APPROACH)){
        stage=VERIFY;
        stageMs=millis();
      }else replan();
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
 if(mode==ROTATE){if(fabs(targetYaw-yaw)<=2){beginSettle();return;}ik(0,w);return;}
 if(mode==REVERSE){float remaining=distanceGoal+x;if(remaining<=0.015){beginSettle();return;} // limit heading correction so neither side drives forward
 float v=min(REVERSE_SPEED,remaining*0.8);w=constrain(w,-v/ARM,v/ARM);ik(-v,w);return;}
  if(millis()-progressMs>=APPROACH_PROGRESS_MS){
    if(x-progressX<APPROACH_MIN_PROGRESS_M){failBranch(true);return;}
    progressMs=millis();
    progressX=x;
  }
  if(encounter&&x>=CLEAR_PROGRESS&&hypot(gx-recoveryX,gy-recoveryY)>=0.10)clearRecovery();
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
    unsigned long now=millis();
    if(row==frameEnd){
      if(now-printMs<1000UL)return;
      printMs=now;
      row=0;
    }
    int n;
    if(row==0){
      n=snprintf_P(buf,sizeof(buf),PSTR("B ms=%lu Hz=%lu imu=%u tof=%u to=%lu en=%u stage=%u fail=%u branch=%d\r\n"),
                   now,I2C_HZ,imuOK,tofOK,timeouts,ENABLE_MOTORS,stage,failedBranches,selectedBranch);
    }else if(row==1){
      n=snprintf_P(buf,sizeof(buf),PSTR("us imu_max=%lu loop_max=%lu pi=%lu pi_max=%lu dt_ms=%lu\r\n"),
                   maxImuUs,maxLoopUs,piGapUs,maxPiUs,piDtMs);
    }else if(row==2){
      n=snprintf_P(buf,sizeof(buf),PSTR("heading_0.1deg yaw=%d H0=%d target=%d encounter=%u\r\n"),
                   (int)lroundf(10*signedAngle(yaw,0)),(int)lroundf(10*signedAngle(encounterYaw,0)),
                   (int)lroundf(10*signedAngle(targetYaw,0)),(unsigned)encounter);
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
  Serial.println(F("SHERLOCK V4.7.2-B / AUTO, PAUSE, RESUME, STOP"));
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
