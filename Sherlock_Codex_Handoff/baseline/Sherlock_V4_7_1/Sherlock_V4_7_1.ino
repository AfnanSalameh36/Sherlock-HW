#include <Wire.h>
#include <VL53L0X.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Supervised continuous reactive avoidance test; NOT unattended navigation.
// Experimental thresholds for 35 x 30 cm chassis; verify actual clearance on floor.
// ARM is the existing provisional wheel-center geometry, not the outer body dimensions.
const bool ENABLE_MOTORS = false; // Enable only for supervised floor tests.
const byte IN1[]={4,6,8,10}, IN2[]={5,7,9,11};
const byte EA[]={2,3,18,19}, EB[]={22,23,24,25};
const int ES[]={1,-1,1,-1}, CAP[]={150,90,150,150};
const byte XS[]={26,27,28,29}, ADDR[]={0x30,0x31,0x32,0x33};
const char* NAME[]={"RIGHT","CENTER","LEFT","REAR"};
const float CPR=990.0, R=0.0325, ARM=0.30;
const float KP=1.5, KI=2.0, HKP=1.5, MAX_RPM=40.0;
const float SPEED=0.12, MAX_W=0.30;
const unsigned long APPROACH_PROGRESS_MS=3000UL;
const float APPROACH_MIN_PROGRESS_M=0.02;
unsigned long progressMs=0;
float progressX=0;
const float CAUTION_SPEED=0.06;
const bool SUPERVISED_NO_RETURN=true;
byte rawStatus[4]={0}; unsigned long samples[4]={0}, noReturn[4]={0}, invalid[4]={0}, errors[4]={0};
const uint16_t STOP_MM=150, WARN_MM=300, PLAN_MM=250, TURN_SIDE_MM=250;
const uint16_t REAR_START_MM=350, REAR_STOP_MM=200, TIE_MM=30;

const float REVERSE_CM=10.0, REVERSE_SPEED=0.04;
VL53L0X tof[4];
volatile long enc[4]={0}; long prev[4]={0};
float rpm[4]={0}, goal[4]={0}, integ[4]={0};
int pwm[4]={0}, lastDir[4]={0};
unsigned long stall[4]={0}, lastRange[4]={0};
uint16_t mm[4]={0}; byte rangeState[4]={0}; // 0 unknown, 1 valid, 2 out of range, 3 I2C error
bool imuOK=false,tofOK=false,imuConfigured=false;
float bias[3]={0}, yaw=0, yawRate=0, prevRate=0;
float targetYaw=0, startYaw=0, x=0,y=0, distanceGoal=0;
unsigned long imuUs=0,motorMs=0,tofMs=0,printMs=0,started=0,limitMs=0,settleMs=0;
enum Mode {IDLE,FORWARD,ROTATE,SETTLE,REVERSE}; Mode mode=IDLE;
enum AutoStage {OFF,APPROACH,PLAN,TURN,VERIFY,BACKOFF,BLOCKED,SENSOR_RECOVERY,PAUSED,FAULT}; AutoStage stage=OFF;
// Implementation defaults: bounded recovery episode, estimated pose and local action history.
const unsigned long RECOVERY_LIMIT=45000UL, RECHECK_MS=1000UL;
const float POSE_TOL=0.05, YAW_TOL=10.0, CLEAR_PROGRESS=0.20;
float gx=0,gy=0;
struct Visit {float x,y,yaw; int action; uint16_t ranges[4];};
const byte HISTORY_SIZE=16;
Visit history[HISTORY_SIZE]; byte histCount=0,histNext=0;
unsigned long recoverySince=0,goodSince=0,checkSince=0;
float recoveryX=0,recoveryY=0;
int lastFailed=0,activeAction=0,lastSpeed=0;
bool autoActive=false, pausedAuto=false, faultLatched=false, forceAlternative=false, preferReverse=false, sensorWasBlocked=false;
uint16_t blockedRanges[4];

unsigned long stageMs=0, cautionSince=0;
const unsigned long NO_RETURN_LIMIT_MS=15000UL; // supervised, bounded motion per segment
char line[48]; byte len=0; bool discard=false;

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
void stopAll(){zeroDrive();mode=IDLE;stage=OFF;settleMs=0;cautionSince=0;autoActive=false;}
void abortRun(const char* why){stopAll();faultLatched=true;stage=FAULT;Serial.print(F("FAULT: "));Serial.println(why);}
bool ping(byte a){Wire.beginTransmission(a);return Wire.endTransmission()==0;}
bool wr(byte a,byte r,byte v){Wire.beginTransmission(a);Wire.write(r);Wire.write(v);return Wire.endTransmission()==0;}
bool rd(byte a,byte r,byte* b,byte n){Wire.beginTransmission(a);Wire.write(r);if(Wire.endTransmission(false)!=0)return false;if(Wire.requestFrom(a,n)!=n)return false;for(byte i=0;i<n;i++){if(!Wire.available())return false;b[i]=Wire.read();}return true;}
bool gyro(float* g){byte b[6];if(!rd(0x68,0x43,b,6))return false;for(byte i=0;i<3;i++)g[i]=(int16_t)(((uint16_t)b[2*i]<<8)|b[2*i+1])/131.0;return true;}
bool initIMU(){byte b=0;imuConfigured=rd(0x68,0x75,&b,1)&&b==0x68&&wr(0x68,0x6B,1)&&wr(0x68,0x1B,0)&&wr(0x68,0x1C,0)&&wr(0x68,0x1A,3)&&wr(0x68,0x19,4);return imuConfigured;}
bool calibrate(){stopAll();imuOK=false;float sum[3]={0},lo[3]={1000,1000,1000},hi[3]={-1000,-1000,-1000},g[3];Serial.println(F("CALIBRATING - KEEP STILL"));for(int j=0;j<1000;j++){if(!gyro(g))return false;for(byte i=0;i<3;i++){sum[i]+=g[i];lo[i]=min(lo[i],g[i]);hi[i]=max(hi[i],g[i]);}delay(5);}for(byte i=0;i<3;i++){if(hi[i]-lo[i]>2)return false;bias[i]=sum[i]/1000.0;}if(!gyro(g))return false;yaw=targetYaw=0;yawRate=prevRate=-(g[2]-bias[2]);imuUs=micros();imuOK=true;Serial.println(F("IMU READY"));return true;}
void updateIMU(){if(!imuOK)return;unsigned long now=micros();if(now-imuUs<10000)return;float g[3];if(!gyro(g)){imuOK=false;abortRun("IMU I2C ERROR");return;}now=micros();float dt=(now-imuUs)/1000000.0;imuUs=now;if(dt>0.05){imuOK=false;abortRun("IMU SAMPLE GAP");return;}yawRate=-(g[2]-bias[2]);yaw+=0.5*(yawRate+prevRate)*dt;prevRate=yawRate;}
void shut(byte i){digitalWrite(XS[i],LOW);pinMode(XS[i],OUTPUT);}
bool initToF(){for(byte i=0;i<4;i++)shut(i);delay(500);if(ping(0x29))return false;for(byte i=0;i<4;i++){tof[i]=VL53L0X();digitalWrite(XS[i],LOW);pinMode(XS[i],INPUT);delay(200);tof[i].setTimeout(200);if(!ping(0x29)||!tof[i].init())return false;tof[i].setAddress(ADDR[i]);if(!ping(ADDR[i])||ping(0x29)||!tof[i].setMeasurementTimingBudget(33000))return false;Serial.print(NAME[i]);Serial.println(F(" READY"));}for(byte i=0;i<4;i++){tof[i].startContinuous(60);delay(20);}return true;}
void updateToF(){if(!tofOK||millis()-tofMs<10)return;tofMs=millis();static byte i=0;byte status=0,b[12];if(!rd(ADDR[i],0x13,&status,1)){rangeState[i]=3;errors[i]++;}else if(status&7){if(!rd(ADDR[i],0x14,b,12)||!wr(ADDR[i],0x0B,1)){rangeState[i]=3;errors[i]++;}else{mm[i]=((uint16_t)b[10]<<8)|b[11];lastRange[i]=millis();byte raw=(b[0]>>3)&15;rawStatus[i]=raw; samples[i]++; rangeState[i]=(mm[i]==8190||mm[i]==8191||(raw==11&&mm[i]>2000&&mm[i]<=8190))?2:(raw==11&&mm[i]>0&&mm[i]<=2000?1:0); if(rangeState[i]==2)noReturn[i]++; if(rangeState[i]==0)invalid[i]++;}}i=(i+1)%4;}
bool fresh(byte i){return lastRange[i]!=0&&millis()-lastRange[i]<=250;}
bool healthy(){if(!tofOK)return false;for(byte i=0;i<4;i++)if(!fresh(i)||rangeState[i]==3)return false;return true;}
bool allFrontOOR(){for(byte i=0;i<3;i++)if(!fresh(i)||rangeState[i]!=2)return false;return true;}
bool validAll(){if(!healthy())return false;for(byte i=0;i<3;i++)if(rangeState[i]!=1)return false;return true;}
// Only supervised limited motion, never proof of free space.
bool permitted(){if(!healthy())return false;for(byte i=0;i<4;i++){if(rangeState[i]!=1 && !(rangeState[i]==2 && SUPERVISED_NO_RETURN))return false;}return true;}
void diagnostics(){for(byte i=0;i<4;i++){Serial.print(NAME[i]);Serial.print(F(" raw_mm="));Serial.print(mm[i]);Serial.print(F(" raw_status="));Serial.print(rawStatus[i]);Serial.print(F(" samples="));Serial.print(samples[i]);Serial.print(F(" no_return="));Serial.print(noReturn[i]);Serial.print(F(" invalid="));Serial.print(invalid[i]);Serial.print(F(" i2c_errors="));Serial.println(errors[i]);}}
uint16_t nearest(){uint16_t m=65535;for(byte i=0;i<3;i++)if(fresh(i)&&rangeState[i]==1)m=min(m,mm[i]);return m;}
const char* safety(){if(!healthy())return "SENSOR ERROR";if(allFrontOOR())return "ALL FRONT OOR - STOP";if(nearest()<=STOP_MM)return "DANGER";if(!validAll())return permitted()?"OOR - SUPERVISED":"UNKNOWN";return nearest()<=WARN_MM?"WARNING":"CLEAR";}
bool still(){for(byte i=0;i<4;i++)if(fabs(rpm[i])>2)return false;return fabs(yawRate)<=2;}
void ik(float v,float w){float f=60.0/(2*PI*R);goal[0]=goal[2]=(v+ARM*w)*f;goal[1]=goal[3]=(v-ARM*w)*f;float m=0;for(byte i=0;i<4;i++)m=max(m,(float)fabs(goal[i]));if(m>MAX_RPM)for(byte i=0;i<4;i++)goal[i]*=MAX_RPM/m;}
void encUpdate(float dt){long c[4];float d[4];noInterrupts();for(byte i=0;i<4;i++)c[i]=enc[i];interrupts();for(byte i=0;i<4;i++){long delta=(c[i]-prev[i])*ES[i];prev[i]=c[i];rpm[i]=delta*60.0/(CPR*dt);d[i]=delta*2*PI*R/CPR;}float dx=(d[0]+d[1]+d[2]+d[3])/4,dy=(d[0]-d[1]-d[2]+d[3])/4;float a=(yaw-startYaw)*PI/180;float h=yaw*PI/180;gx+=dx*cos(h)-dy*sin(h);gy+=dx*sin(h)+dy*cos(h);if(mode!=IDLE){x+=dx*cos(a)-dy*sin(a);y+=dx*sin(a)+dy*cos(a);}}

// All distance readings are experimental. OOR is UNKNOWN, permitted only in supervised tests.
void resetSegment(){zeroDrive();x=y=0;startYaw=yaw;started=millis();settleMs=0;cautionSince=0;lastSpeed=0;}
void forward(float cm){resetSegment();distanceGoal=cm/100.0;targetYaw=yaw;limitMs=10000UL+(unsigned long)(cm*700);mode=FORWARD;}
void approach(){resetSegment();distanceGoal=0;targetYaw=yaw;limitMs=0;progressMs=millis();progressX=0;mode=FORWARD;stage=APPROACH;Serial.println(F("[AUTO] CONTINUOUS FORWARD"));}
void reverseMove(){resetSegment();distanceGoal=REVERSE_CM/100.0;targetYaw=yaw;limitMs=12000;mode=REVERSE;}
void rotate(float deg){resetSegment();targetYaw=yaw+deg;limitMs=8000UL+(unsigned long)(fabs(deg)*100);mode=ROTATE;}
void beginSettle(){zeroDrive();mode=SETTLE;started=millis();settleMs=0;}
void reportSegment(){Serial.print(F("[SEGMENT] X cm: "));Serial.print(x*100,2);Serial.print(F(" Y cm: "));Serial.print(y*100,2);Serial.print(F(" Yaw: "));Serial.println(yaw,2);}
bool rearValid(){return fresh(3)&&rangeState[3]==1;}
bool rearNoReturn(){return SUPERVISED_NO_RETURN&&fresh(3)&&rangeState[3]==2;}
bool rearCanStart(){return (rearValid()&&mm[3]>=REAR_START_MM)||rearNoReturn();}
uint16_t rangeKey(byte i){return rangeState[i]==2?65535:mm[i];}
bool changed(const uint16_t *old){for(byte i=0;i<4;i++){uint16_t n=rangeKey(i);if(n==old[i])continue;if(n==65535||old[i]==65535||abs((long)n-(long)old[i])>=50)return true; if(i==3){if((n>=REAR_START_MM)!=(old[i]>=REAR_START_MM)||(n<=REAR_STOP_MM)!=(old[i]<=REAR_STOP_MM)||(n<=STOP_MM)!=(old[i]<=STOP_MM))return true;}else if((n>PLAN_MM)!=(old[i]>PLAN_MM)||(n>=TURN_SIDE_MM)!=(old[i]>=TURN_SIDE_MM)||(n<=STOP_MM)!=(old[i]<=STOP_MM))return true;}return false;}
float angleDiff(float a,float b){float d=fmod(a-b,360.0);if(d>180)d-=360;if(d< -180)d+=360;return fabs(d);}
void clearRecovery(){recoverySince=0;histCount=histNext=0;lastFailed=activeAction=0;forceAlternative=preferReverse=false;}
void startRecovery(){if(!recoverySince){recoverySince=millis();recoveryX=gx;recoveryY=gy;}}
bool tried(int action){for(byte i=0;i<histCount;i++){Visit &v=history[i];if(v.action==action&&hypot(gx-v.x,gy-v.y)<=POSE_TOL&&angleDiff(yaw,v.yaw)<=YAW_TOL&&!changed(v.ranges))return true;}return false;}
void remember(int action){Visit &v=history[histNext];v.x=gx;v.y=gy;v.yaw=yaw;v.action=action;for(byte i=0;i<4;i++)v.ranges[i]=rangeKey(i);histNext=(histNext+1)%HISTORY_SIZE;if(histCount<HISTORY_SIZE)histCount++;activeAction=action;}
void planStop(const char *why,bool failed){zeroDrive();Serial.print(F("[RECOVERY] "));Serial.println(why);if(!autoActive){stopAll();return;}startRecovery();if(failed&&activeAction){if(activeAction==1||activeAction==-1||lastFailed==0)lastFailed=activeAction;forceAlternative=true;}stage=PLAN;beginSettle();}
void blocked(const char *why){zeroDrive();mode=IDLE;stage=BLOCKED;checkSince=millis();goodSince=0;for(byte i=0;i<4;i++)blockedRanges[i]=rangeKey(i);Serial.print(F("[BLOCKED] "));Serial.println(why);}
void sensorHold(){zeroDrive();if(!autoActive){stopAll();Serial.println(F("[STOP] SENSOR ERROR"));return;}sensorWasBlocked=(stage==BLOCKED);mode=IDLE;stage=SENSOR_RECOVERY;goodSince=0;Serial.println(F("[SENSOR_RECOVERY] WAITING FOR STABLE READINGS"));}
void finishSegment(){reportSegment();zeroDrive();mode=IDLE;settleMs=0;if(!autoActive){stopAll();Serial.println(F("[DONE] MANUAL MOVEMENT"));return;}if(stage==TURN){stage=VERIFY;stageMs=millis();Serial.println(F("[TURN] VERIFY PATH"));}else if(stage==BACKOFF){stage=PLAN;Serial.println(F("[REVERSE] RECHECK DIRECTIONS"));}else if(stage!=PLAN){stage=PLAN;}}
void safetyCheck(){
 if(faultLatched||stage==PAUSED||(stage==OFF&&mode==IDLE))return;
 if(!imuOK){abortRun("IMU NOT READY");return;}
 if(stage==SENSOR_RECOVERY)return;
 if(!permitted()){sensorHold();return;}
 // Three front OOR readings: latch a pause; no autonomous reverse or turn.
 if(allFrontOOR()){pausedAuto=autoActive;zeroDrive();mode=IDLE;stage=PAUSED;autoActive=false;Serial.println(F("[PAUSED] ALL FRONT OOR - VERIFY PATH THEN RESUME"));return;}
 if(mode==FORWARD&&nearest()<=PLAN_MM){planStop(nearest()<=STOP_MM?"CRITICAL FRONT":"FRONT OBSTACLE",autoActive&&recoverySince&&(activeAction==1||activeAction==-1));return;}
 if(mode==REVERSE&&rearValid()&&mm[3]<=REAR_STOP_MM){planStop("REAR OBSTACLE",true);return;}
 if(mode==ROTATE&&(nearest()<=STOP_MM||(rearValid()&&mm[3]<=STOP_MM))){preferReverse=nearest()<=STOP_MM;planStop("CRITICAL DURING TURN",true);return;}
 if((mode==ROTATE||mode==REVERSE)&&(!validAll()||!rearValid())){if(!cautionSince)cautionSince=millis();if(millis()-cautionSince>=NO_RETURN_LIMIT_MS){planStop("OOR MANEUVER TIME LIMIT",true);return;}}else cautionSince=0;
}
bool turnCandidate(byte i){return (rangeState[i]==1&&mm[i]>=TURN_SIDE_MM)||(SUPERVISED_NO_RETURN&&rangeState[i]==2);}
void updateAuto(){
 if(!autoActive||faultLatched||stage==PAUSED)return;
 if(stage==SENSOR_RECOVERY){if(!permitted()||!still()){goodSince=0;return;}if(!goodSince)goodSince=millis();if(millis()-goodSince>=1000){Serial.println(F("[SENSOR] STABLE - REPLAN"));if(sensorWasBlocked){stage=BLOCKED;goodSince=0;checkSince=millis();}else{stage=PLAN;beginSettle();}}return;}
 if(stage==BLOCKED){if(millis()-checkSince<RECHECK_MS)return;checkSince=millis();if(!permitted()||!still())return;if(!changed(blockedRanges)){goodSince=0;return;}if(!goodSince){goodSince=millis();return;}if(millis()-goodSince>=1000){int previousFailed=lastFailed;clearRecovery();lastFailed=previousFailed;stage=PLAN;beginSettle();Serial.println(F("[BLOCKED] ENVIRONMENT CHANGED - REPLAN"));}return;}
 if(stage==VERIFY){if(millis()-stageMs<500)return;if(!still()||!permitted())return;if(nearest()>PLAN_MM){forceAlternative=false;preferReverse=false;approach();}else{lastFailed=activeAction;forceAlternative=true;stage=PLAN;Serial.println(F("[VERIFY] PATH BLOCKED"));}return;}
 if(stage!=PLAN||mode!=IDLE||!still()||!permitted())return;
 if(recoverySince&&millis()-recoverySince>=RECOVERY_LIMIT){blocked("RECOVERY TIME LIMIT - WAIT FOR CHANGE");return;}
 if(nearest()>PLAN_MM&&!forceAlternative&&!preferReverse){approach();return;}
 startRecovery();
 bool turnSafe=nearest()>STOP_MM&&(!rearValid()||mm[3]>STOP_MM);
 bool right=turnSafe&&turnCandidate(0)&&!tried(1),left=turnSafe&&turnCandidate(2)&&!tried(-1),back=rearCanStart()&&!tried(2);

 if(forceAlternative){if(lastFailed==1&& (left||back))right=false;if(lastFailed==-1&&(right||back))left=false;if(lastFailed==2&&(right||left))back=false;}
 if(back&&(preferReverse||(!right&&!left))){remember(2);stage=BACKOFF;Serial.println(rearNoReturn()?F("[DECISION] REVERSE 10 CM - SUPERVISED OOR"):F("[DECISION] REVERSE 10 CM - REAR CLEARANCE"));preferReverse=false;forceAlternative=true;reverseMove();return;}
 if(!right&&!left){blocked("NO NEW PERMITTED MANEUVER");return;}
 int dir=right?1:-1;
 if(right&&left){
   // Prefer the opposite of the last failed turn BEFORE comparing clearance.
   if(lastFailed==1)dir=-1;else if(lastFailed==-1)dir=1;
   else{long r=rangeKey(0),l=rangeKey(2);if(l-r>TIE_MM)dir=-1;else dir=1;}
 }
 remember(dir);stage=TURN;Serial.println(dir>0?F("[DECISION] RIGHT 30 DEG - CLEARANCE/HISTORY"):F("[DECISION] LEFT 30 DEG - CLEARANCE/HISTORY"));rotate(dir*30.0);
}
void movement(){
 if(mode==IDLE)return;
 if(mode==SETTLE){zeroDrive();if(millis()-started>3000){abortRun("SETTLE TIMEOUT");return;}if(still()){if(!settleMs)settleMs=millis();if(millis()-settleMs>=500)finishSegment();}else settleMs=0;return;}
 if(!(autoActive&&stage==APPROACH&&mode==FORWARD)&&millis()-started>limitMs){abortRun("MOTION TIMEOUT");return;}
 float w=constrain(HKP*(targetYaw-yaw)*PI/180,-MAX_W,MAX_W);
 if(mode==ROTATE){if(fabs(targetYaw-yaw)<=2){beginSettle();return;}ik(0,w);return;}
 if(mode==REVERSE){float remaining=distanceGoal+x;if(remaining<=0.015){beginSettle();return;} // limit heading correction so neither side drives forward
 float v=min(REVERSE_SPEED,remaining*0.8);w=constrain(w,-v/ARM,v/ARM);ik(-v,w);return;}
 float v=SPEED;
 if(autoActive&&stage==APPROACH){if(millis()-progressMs>=APPROACH_PROGRESS_MS){if(x-progressX<APPROACH_MIN_PROGRESS_M){forceAlternative=true;preferReverse=true;planStop("NO FORWARD PROGRESS",recoverySince&&(activeAction==1||activeAction==-1));return;}progressMs=millis();progressX=x;}
 // 20 cm is only a recovery bookkeeping threshold, not a commanded travel segment.
 if(recoverySince&&x>=CLEAR_PROGRESS&&hypot(gx-recoveryX,gy-recoveryY)>=0.10){clearRecovery();Serial.println(F("[RECOVERY] ESTIMATED PROGRESS - HISTORY RESET"));}}
 else{float remaining=distanceGoal-x;if(remaining<=0.015){beginSettle();return;}v=min(SPEED,remaining*0.8);}
 if(nearest()<=WARN_MM)v=min(v,CAUTION_SPEED);
 int requested=nearest()<=WARN_MM?6:12;if(requested!=lastSpeed){lastSpeed=requested;Serial.print(F("[SPEED CAP] cm/s: "));Serial.println(requested);}
 w=constrain(w,-v/ARM,v/ARM);ik(v,w);
}
void piControl(float dt){for(byte i=0;i<4;i++){if(mode==IDLE||mode==SETTLE||fabs(goal[i])<0.1||!ENABLE_MOTORS){integ[i]=0;stall[i]=0;drive(i,0);continue;}int dir=goal[i]>0?1:-1;if(lastDir[i]&&lastDir[i]!=dir){integ[i]=0;stall[i]=0;drive(i,0);if(fabs(rpm[i])>2)continue;}lastDir[i]=dir;float target=fabs(goal[i]),measured=dir*rpm[i];if(measured<-3){abortRun("WRONG WHEEL DIRECTION");return;}float err=target-measured,ni=integ[i]+err*dt,c=KP*err+KI*ni;if((c>=0&&c<=CAP[i])||(c>CAP[i]&&err<0)||(c<0&&err>0))integ[i]=ni;if(target>=5&&millis()-started>1500&&measured<target*.25&&abs(pwm[i])>=CAP[i]*.9){if(!stall[i])stall[i]=millis();if(millis()-stall[i]>500){abortRun("MOTOR STALL");return;}}else stall[i]=0;drive(i,dir*(int)constrain(KP*err+KI*integ[i],0.0,(float)CAP[i]));}}
void sensors(){for(byte i=0;i<4;i++){Serial.print(NAME[i]);Serial.print(F(": "));if(!fresh(i))Serial.print(F("STALE"));else if(rangeState[i]==1){Serial.print(mm[i]/10.0,1);Serial.print(F(" cm"));}else if(rangeState[i]==2)Serial.print(F("OUT OF RANGE"));else if(rangeState[i]==3)Serial.print(F("I2C ERROR"));else Serial.print(F("INVALID"));Serial.print(F(" | "));}Serial.print(F("Safety: "));Serial.print(safety());Serial.print(F(" | Rear safety: "));Serial.println(rearNoReturn()?"OOR - SUPERVISED - SUPERVISED ONLY":!rearValid()?"UNKNOWN":mm[3]<=REAR_STOP_MM?"BLOCKED":mm[3]<REAR_START_MM?"LIMITED":"REVERSE CANDIDATE");}

bool canStart(){if(!ENABLE_MOTORS||faultLatched||mode!=IDLE||stage!=OFF||!still()||!imuOK||!permitted()||allFrontOOR()){Serial.println(F("START BLOCKED - CHECK ENABLE/FAULT/SENSORS"));return false;}return true;}
void pauseRun(){if(faultLatched)return;if(stage==PAUSED)return;pausedAuto=autoActive;zeroDrive();mode=IDLE;stage=PAUSED;autoActive=false;Serial.println(F("[PAUSED] RESUME REQUIRED"));}
void command(char* s){
 if(!strcmp(s,"S")||!strcmp(s,"PAUSE")){pauseRun();return;}
 if(!strcmp(s,"RESUME")){if(stage!=PAUSED||faultLatched||!ENABLE_MOTORS||!imuOK||!permitted()||allFrontOOR()||!still()){Serial.println(F("RESUME BLOCKED"));return;}if(!pausedAuto){stopAll();Serial.println(F("[IDLE] MANUAL SEGMENT CANCELLED"));return;}autoActive=true;pausedAuto=false;stage=PLAN;beginSettle();Serial.println(F("[RESUME] REPLAN"));return;}
 if(!strcmp(s,"T")){sensors();return;}if(!strcmp(s,"D")){if(mode==IDLE)diagnostics();return;}
 if(!strcmp(s,"Z")){if(stage==OFF&&mode==IDLE&&imuOK&&still()){yaw=targetYaw=gx=gy=0;clearRecovery();Serial.println(F("YAW/POSE RESET"));}return;}
 if(!strcmp(s,"C")){if(stage==OFF&&mode==IDLE&&imuConfigured&&still()){if(!calibrate())abortRun("CALIBRATION FAILED");else {gx=gy=0;clearRecovery();}for(byte i=0;i<4;i++)lastRange[i]=0;}return;}
 if(!strcmp(s,"AUTO")){if(!canStart())return;clearRecovery();autoActive=true;stage=PLAN;beginSettle();Serial.println(F("[AUTO] START - EVALUATE"));return;}
 if(strlen(s)<3||s[1]!=' '){Serial.println(F("COMMAND: AUTO, PAUSE, S, RESUME, F cm, A deg, T, D, C, Z"));return;}
 char* end;float v=strtod(s+2,&end);if(end==s+2||*end||!isfinite(v)){Serial.println(F("INVALID NUMBER"));return;}
 if(s[0]=='F'&&v>=5&&v<=100){if(canStart()&&nearest()>PLAN_MM)forward(v);}else if(s[0]=='A'&&fabs(v)>=3&&fabs(v)<=180){if(canStart()&&nearest()>STOP_MM&&(!rearValid()||mm[3]>STOP_MM))rotate(v);}else Serial.println(F("INVALID COMMAND"));
}
// Parse whole commands: the old any-'S' parser would stop on RESUME or PAUSE.
void serialUpdate(){for(byte n=0;n<48&&Serial.available();n++){char c=Serial.read();if(c=='\n'){if(!discard&&len){line[len]=0;command(line);}len=0;discard=false;continue;}if(c=='\r'||discard)continue;if(len>=sizeof(line)-1){len=0;discard=true;continue;}if(c>='a'&&c<='z')c-=32;line[len++]=c;}}

const char* stageNames[]={"OFF","APPROACH","PLAN","TURN","VERIFY","BACKOFF","BLOCKED","SENSOR_RECOVERY","PAUSED","FAULT"};
void setup(){Serial.begin(115200);for(byte i=0;i<4;i++){digitalWrite(IN1[i],LOW);digitalWrite(IN2[i],LOW);pinMode(IN1[i],OUTPUT);pinMode(IN2[i],OUTPUT);pinMode(EA[i],INPUT_PULLUP);pinMode(EB[i],INPUT_PULLUP);}stopAll();attachInterrupt(digitalPinToInterrupt(EA[0]),e0,RISING);attachInterrupt(digitalPinToInterrupt(EA[1]),e1,RISING);attachInterrupt(digitalPinToInterrupt(EA[2]),e2,RISING);attachInterrupt(digitalPinToInterrupt(EA[3]),e3,RISING);for(byte i=0;i<4;i++)shut(i);Wire.begin();Wire.setClock(100000);
#if defined(WIRE_HAS_TIMEOUT)
Wire.setWireTimeout(10000,true);
#endif
 delay(500);Serial.println(F("SHERLOCK V4.7.1 - SUPERVISED CONTINUOUS AUTO"));Serial.println(ENABLE_MOTORS?F("MOTORS ENABLED"):F("MOTORS DISABLED"));if(!initIMU()){abortRun("IMU INIT FAILED");return;}tofOK=initToF();if(!tofOK){for(byte i=0;i<4;i++)shut(i);abortRun("TOF INIT FAILED");return;}delay(3000);if(!calibrate()){abortRun("CALIBRATION FAILED");return;}motorMs=millis();Serial.println(F("READY: AUTO, PAUSE, S, RESUME, F cm, A deg, T, D, C, Z"));}
void loop(){serialUpdate();updateIMU();updateToF();updateIMU();safetyCheck();unsigned long now=millis();if(now-motorMs>=100){float dt=(now-motorMs)/1000.0;motorMs=now;encUpdate(dt);movement();updateAuto();safetyCheck();piControl(dt);}if(now-printMs>=500&&Serial.availableForWrite()>=48){printMs=now;Serial.print(F("Mode: "));Serial.print((int)mode);Serial.print(F(" | Auto: "));Serial.print(stageNames[(byte)stage]);Serial.print(F(" | Yaw: "));Serial.print(yaw,2);Serial.print(F(" | X cm: "));Serial.print(x*100,2);Serial.print(F(" | Global cm: "));Serial.print(gx*100,1);Serial.print(',');Serial.print(gy*100,1);Serial.print(F(" | PWM: "));for(byte i=0;i<4;i++){Serial.print(pwm[i]);Serial.print(',');}Serial.print(F(" | "));sensors();}}
