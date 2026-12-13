#include <Wire.h>
#include <VL53L0X.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Supervised continuous reactive avoidance test; NOT unattended navigation.
// Experimental thresholds for 35 x 30 cm chassis; verify actual clearance on floor.
// ARM is the existing provisional wheel-center geometry, not the outer body dimensions.
const bool ENABLE_MOTORS = true;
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
const float CAUTION_SPEED=0.04, CAUTION_W=0.15;
const bool SUPERVISED_NO_RETURN=true;
byte rawStatus[4]={0}; unsigned long samples[4]={0}, noReturn[4]={0}, invalid[4]={0}, errors[4]={0};
const uint16_t STOP_MM=150, WARN_MM=300, PLAN_MM=250, TURN_SIDE_MM=250;
const uint16_t REAR_START_MM=350, REAR_STOP_MM=200, TIE_MM=30;
const byte MAX_ATTEMPTS=3;
byte attempts=0;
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
enum AutoStage {OFF,APPROACH,PLAN,TURN,VERIFY,DEPART,BACKOFF}; AutoStage stage=OFF;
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
void stopAll(){zeroDrive();mode=IDLE;stage=OFF;settleMs=0;cautionSince=0;attempts=0;}
void abortRun(const char* why){stopAll();Serial.print(F("STOP: "));Serial.println(why);}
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
bool validAll(){if(!healthy())return false;for(byte i=0;i<3;i++)if(rangeState[i]!=1)return false;return true;}
// Only supervised limited motion, never proof of free space.
bool permitted(){if(!healthy())return false;for(byte i=0;i<4;i++){if(rangeState[i]!=1 && !(rangeState[i]==2 && SUPERVISED_NO_RETURN))return false;}return true;}
void diagnostics(){for(byte i=0;i<4;i++){Serial.print(NAME[i]);Serial.print(F(" raw_mm="));Serial.print(mm[i]);Serial.print(F(" raw_status="));Serial.print(rawStatus[i]);Serial.print(F(" samples="));Serial.print(samples[i]);Serial.print(F(" no_return="));Serial.print(noReturn[i]);Serial.print(F(" invalid="));Serial.print(invalid[i]);Serial.print(F(" i2c_errors="));Serial.println(errors[i]);}}
uint16_t nearest(){uint16_t m=65535;for(byte i=0;i<3;i++)if(fresh(i)&&rangeState[i]==1)m=min(m,mm[i]);return m;}
const char* safety(){if(!healthy())return "SENSOR ERROR";if(nearest()<=STOP_MM)return "DANGER";if(!validAll())return permitted()?"CAUTION NO RETURN":"UNKNOWN";return nearest()<=WARN_MM?"WARNING":"CLEAR";}
bool still(){for(byte i=0;i<4;i++)if(fabs(rpm[i])>2)return false;return fabs(yawRate)<=2;}
void ik(float v,float w){float f=60.0/(2*PI*R);goal[0]=goal[2]=(v+ARM*w)*f;goal[1]=goal[3]=(v-ARM*w)*f;float m=0;for(byte i=0;i<4;i++)m=max(m,(float)fabs(goal[i]));if(m>MAX_RPM)for(byte i=0;i<4;i++)goal[i]*=MAX_RPM/m;}
void encUpdate(float dt){long c[4];float d[4];noInterrupts();for(byte i=0;i<4;i++)c[i]=enc[i];interrupts();for(byte i=0;i<4;i++){long delta=(c[i]-prev[i])*ES[i];prev[i]=c[i];rpm[i]=delta*60.0/(CPR*dt);d[i]=delta*2*PI*R/CPR;}float dx=(d[0]+d[1]+d[2]+d[3])/4,dy=(d[0]-d[1]-d[2]+d[3])/4;float a=(yaw-startYaw)*PI/180;if(mode!=IDLE){x+=dx*cos(a)-dy*sin(a);y+=dx*sin(a)+dy*cos(a);}}
void resetSegment(){zeroDrive();x=y=0;startYaw=yaw;started=millis();settleMs=0;cautionSince=0;}
void forward(float cm){resetSegment();distanceGoal=cm/100.0;targetYaw=yaw;limitMs=10000UL+(unsigned long)(cm*700);mode=FORWARD;}
void approach(){resetSegment();distanceGoal=0;targetYaw=yaw;limitMs=0;progressMs=millis();progressX=0;mode=FORWARD;}
void reverseMove(){resetSegment();distanceGoal=REVERSE_CM/100.0;targetYaw=yaw;limitMs=12000;mode=REVERSE;}
void rotate(float deg){resetSegment();targetYaw=yaw+deg;limitMs=8000UL+(unsigned long)(fabs(deg)*100);mode=ROTATE;}
void beginSettle(){zeroDrive();mode=SETTLE;started=millis();settleMs=0;}
void reportSegment(){Serial.print(F("SEGMENT X cm: "));Serial.print(x*100,2);Serial.print(F(" Y cm: "));Serial.print(y*100,2);Serial.print(F(" Yaw: "));Serial.println(yaw,2);}
void finishSegment(){reportSegment();zeroDrive();mode=IDLE;settleMs=0;if(stage==BACKOFF){stage=PLAN;stageMs=millis();Serial.println(F("REVERSE DONE - RECHECKING DIRECTIONS"));}else if(stage==TURN){stage=VERIFY;stageMs=millis();Serial.println(F("TURN DONE - CHECKING PATH"));}else if(stage==DEPART){attempts=0;stage=APPROACH;Serial.println(F("AVOIDANCE COMPLETE - RESUMING AUTO"));approach();}else{stopAll();Serial.println(F("MOVEMENT COMPLETED"));}}
bool rearValid(){return fresh(3)&&rangeState[3]==1;}
bool rearNoReturn(){return SUPERVISED_NO_RETURN&&fresh(3)&&rangeState[3]==2;}
bool rearCanStart(){return (rearValid()&&mm[3]>=REAR_START_MM)||rearNoReturn();}
void safetyCheck(){
  if(mode==IDLE&&stage==OFF)return;
  if(!imuOK||!healthy()||!permitted()){abortRun("SENSOR FAULT OR INVALID RANGE");return;}
  if(nearest()<=STOP_MM){abortRun("FRONT OBSTACLE STOP");return;}
  if((mode==REVERSE||(mode==SETTLE&&stage==BACKOFF))&&(!(rearValid()||rearNoReturn())||(rearValid()&&mm[3]<=REAR_STOP_MM))){abortRun("REAR CLEARANCE LOST - STOP");return;}
  if(mode==ROTATE&&rearValid()&&mm[3]<=STOP_MM){abortRun("REAR OBSTACLE DURING TURN");return;}
  if((mode==FORWARD||mode==ROTATE||mode==REVERSE)&&(!validAll()||((mode==ROTATE||mode==REVERSE)&&!rearValid()))){
    if(!cautionSince)cautionSince=millis();
    if(millis()-cautionSince>NO_RETURN_LIMIT_MS){abortRun("NO RETURN TIME LIMIT");return;}
  }else cautionSince=0;
  if((stage==APPROACH||stage==DEPART)&&mode==FORWARD&&nearest()<=PLAN_MM){
    zeroDrive();mode=SETTLE;started=millis();settleMs=0;stage=PLAN;stageMs=millis();
    Serial.println(F("AUTO EARLY STOP - SELECTING DIRECTION"));
  }
}
void updateAuto(){
  if(stage==PLAN){
    if(millis()-stageMs>4000){abortRun("PLAN TIMEOUT");return;}
    if(mode!=IDLE||!still())return;
    if(attempts>=MAX_ATTEMPTS){abortRun("MAX AVOIDANCE ATTEMPTS");return;}
    bool right=(rangeState[0]==1&&mm[0]>=TURN_SIDE_MM)||(SUPERVISED_NO_RETURN&&rangeState[0]==2);
    bool left=(rangeState[2]==1&&mm[2]>=TURN_SIDE_MM)||(SUPERVISED_NO_RETURN&&rangeState[2]==2);
    // If both sides are too close, reverse with valid rear clearance or supervised no-return.
    if(!right&&!left){
      if(!rearCanStart()){abortRun("NO TURN CANDIDATE - REAR NOT CLEAR");return;}
      attempts++;stage=BACKOFF;Serial.println(rearNoReturn()?F("REVERSE 10 CM - SUPERVISED REAR NO RETURN"):F("REVERSE 10 CM - REAR VERIFIED"));reverseMove();return;
    }
    if(rearValid()&&mm[3]<=STOP_MM){abortRun("REAR TOO CLOSE TO TURN");return;}
    int direction=1;
    if(!right)direction=-1;
    else if(left){
      if(rangeState[0]==2&&rangeState[2]==2)direction=1;
      else if(rangeState[2]==2)direction=-1;
      else if(rangeState[0]==2)direction=1;
      else if((int)mm[2]-(int)mm[0]>TIE_MM)direction=-1;
    }
    attempts++;Serial.println(direction>0?F("TURN RIGHT 30 DEG"):F("TURN LEFT 30 DEG"));stage=TURN;rotate(direction*30.0);
  }else if(stage==VERIFY){
    if(millis()-stageMs<500)return;
    if(!still()||!permitted()){abortRun("PATH CHECK FAILED");return;}
    if(nearest()<=WARN_MM){stage=PLAN;stageMs=millis();Serial.println(F("PATH BLOCKED - REPLAN"));return;}
    stage=DEPART;Serial.println(F("NEW PATH CHECK PASSED - FORWARD 20 CM"));forward(20);
  }
}
void movement(){if(mode==IDLE)return;if(mode==SETTLE){zeroDrive();if(millis()-started>3000){abortRun("SETTLE TIMEOUT");return;}if(still()){if(!settleMs)settleMs=millis();if(millis()-settleMs>=500){if(stage==PLAN){mode=IDLE;reportSegment();}else finishSegment();}}else settleMs=0;return;}if(!(stage==APPROACH&&mode==FORWARD)&&millis()-started>limitMs){abortRun("MOTION TIMEOUT");return;}float w=constrain(HKP*(targetYaw-yaw)*PI/180,-MAX_W,MAX_W);if(!validAll()||((mode==ROTATE||mode==REVERSE)&&!rearValid()))w=constrain(w,-CAUTION_W,CAUTION_W);if(mode==ROTATE){if(fabs(targetYaw-yaw)<=2){beginSettle();return;}ik(0,w);}else if(mode==REVERSE){float remaining=distanceGoal+x;if(remaining<=0.015){beginSettle();return;}ik(-min(REVERSE_SPEED,remaining*0.8),w);}else{float v=SPEED;if(stage==APPROACH){if(millis()-progressMs>=APPROACH_PROGRESS_MS){if(x-progressX<APPROACH_MIN_PROGRESS_M){abortRun("AUTO NO FORWARD PROGRESS");return;}progressMs=millis();progressX=x;}}else{float remaining=distanceGoal-x;if(remaining<=0.015){beginSettle();return;}v=min(SPEED,remaining*0.8);}if(nearest()<=WARN_MM||!validAll())v=min(v,CAUTION_SPEED);ik(v,w);}}
void piControl(float dt){for(byte i=0;i<4;i++){if(mode==IDLE||mode==SETTLE||fabs(goal[i])<0.1||!ENABLE_MOTORS){integ[i]=0;stall[i]=0;drive(i,0);continue;}int dir=goal[i]>0?1:-1;if(lastDir[i]&&lastDir[i]!=dir){integ[i]=0;stall[i]=0;drive(i,0);if(fabs(rpm[i])>2)continue;}lastDir[i]=dir;float target=fabs(goal[i]),measured=dir*rpm[i];if(measured<-3){abortRun("WRONG WHEEL DIRECTION");return;}float err=target-measured,ni=integ[i]+err*dt,c=KP*err+KI*ni;if((c>=0&&c<=CAP[i])||(c>CAP[i]&&err<0)||(c<0&&err>0))integ[i]=ni;if(target>=5&&millis()-started>1500&&measured<target*.25&&abs(pwm[i])>=CAP[i]*.9){if(!stall[i])stall[i]=millis();if(millis()-stall[i]>500){abortRun("MOTOR STALL");return;}}else stall[i]=0;drive(i,dir*(int)constrain(KP*err+KI*integ[i],0.0,(float)CAP[i]));}}
void sensors(){for(byte i=0;i<4;i++){Serial.print(NAME[i]);Serial.print(F(": "));if(!fresh(i))Serial.print(F("STALE"));else if(rangeState[i]==1){Serial.print(mm[i]/10.0,1);Serial.print(F(" cm"));}else if(rangeState[i]==2)Serial.print(F("OUT OF RANGE"));else if(rangeState[i]==3)Serial.print(F("I2C ERROR"));else Serial.print(F("INVALID"));Serial.print(F(" | "));}Serial.print(F("Safety: "));Serial.print(safety());Serial.print(F(" | Rear safety: "));Serial.println(rearNoReturn()?"CAUTION NO RETURN - SUPERVISED ONLY":!rearValid()?"UNKNOWN":mm[3]<=REAR_STOP_MM?"BLOCKED":mm[3]<REAR_START_MM?"LIMITED":"REVERSE CANDIDATE");}
bool canStart(){if(!ENABLE_MOTORS){Serial.println(F("MOTORS DISABLED"));return false;}if(mode!=IDLE||stage!=OFF||!still()||!imuOK||!permitted()||nearest()<=STOP_MM){Serial.println(F("START BLOCKED - CHECK SENSORS AND CLEARANCE"));return false;}return true;}
void command(char* s){if(!strcmp(s,"T")){sensors();return;}if(!strcmp(s,"D")){if(mode==IDLE&&stage==OFF)diagnostics();return;}if(!strcmp(s,"Z")){if(mode==IDLE&&stage==OFF&&imuOK&&still()){yaw=targetYaw=0;Serial.println(F("YAW RESET"));}return;}if(!strcmp(s,"C")){if(mode==IDLE&&stage==OFF&&imuConfigured&&still()){if(!calibrate())Serial.println(F("CALIBRATION FAILED"));for(byte i=0;i<4;i++)lastRange[i]=0;}return;}if(!strcmp(s,"AUTO")){if(!canStart())return;if(nearest()<=WARN_MM){Serial.println(F("AUTO NEEDS KNOWN RANGES ABOVE 30 CM"));return;}stage=APPROACH;Serial.println(F("AUTO CONTINUOUS APPROACH"));approach();return;}if(strlen(s)<3||s[1]!=' '){Serial.println(F("COMMAND: AUTO, F cm, A deg, T, D, C, Z, S"));return;}char* end;float v=strtod(s+2,&end);if(end==s+2||*end||!isfinite(v)){Serial.println(F("INVALID NUMBER"));return;}if(s[0]=='F'&&v>=5&&v<=100){if(canStart())forward(v);}else if(s[0]=='A'&&fabs(v)>=3&&fabs(v)<=180){if(canStart())rotate(v);}else Serial.println(F("INVALID COMMAND"));}
void serialUpdate(){for(byte n=0;n<48&&Serial.available();n++){char c=Serial.read();if(c=='S'||c=='s'){abortRun("MANUAL STOP");len=0;discard=true;continue;}if(c=='\n'){if(!discard&&len){line[len]=0;command(line);}len=0;discard=false;continue;}if(c=='\r'||discard)continue;if(len>=sizeof(line)-1){len=0;discard=true;continue;}if(c>='a'&&c<='z')c-=32;line[len++]=c;}}
void setup(){Serial.begin(115200);for(byte i=0;i<4;i++){digitalWrite(IN1[i],LOW);digitalWrite(IN2[i],LOW);pinMode(IN1[i],OUTPUT);pinMode(IN2[i],OUTPUT);pinMode(EA[i],INPUT_PULLUP);pinMode(EB[i],INPUT_PULLUP);}stopAll();attachInterrupt(digitalPinToInterrupt(EA[0]),e0,RISING);attachInterrupt(digitalPinToInterrupt(EA[1]),e1,RISING);attachInterrupt(digitalPinToInterrupt(EA[2]),e2,RISING);attachInterrupt(digitalPinToInterrupt(EA[3]),e3,RISING);for(byte i=0;i<4;i++)shut(i);Wire.begin();Wire.setClock(100000);
#if defined(WIRE_HAS_TIMEOUT)
Wire.setWireTimeout(10000,true);
#endif
 delay(500);Serial.println(F("SHERLOCK V4.6 - SUPERVISED CONTINUOUS AUTO"));Serial.println(ENABLE_MOTORS?F("MOTORS ENABLED"):F("MOTORS DISABLED"));if(!initIMU()){abortRun("IMU INIT FAILED");return;}tofOK=initToF();if(!tofOK){for(byte i=0;i<4;i++)shut(i);abortRun("TOF INIT FAILED");return;}delay(3000);if(!calibrate()){abortRun("CALIBRATION FAILED");return;}motorMs=millis();Serial.println(F("READY: AUTO, F cm, A deg, T, D, C, Z, S"));}
void loop(){serialUpdate();updateIMU();updateToF();updateIMU();safetyCheck();unsigned long now=millis();if(now-motorMs>=100){float dt=(now-motorMs)/1000.0;motorMs=now;encUpdate(dt);movement();updateAuto();safetyCheck();piControl(dt);}if(now-printMs>=500&&Serial.availableForWrite()>=48){printMs=now;Serial.print(F("Mode: "));Serial.print((int)mode);Serial.print(F(" | Auto: "));Serial.print((int)stage);Serial.print(F(" | Yaw: "));Serial.print(yaw,2);Serial.print(F(" | X cm: "));Serial.print(x*100,2);Serial.print(F(" | PWM: "));for(byte i=0;i<4;i++){Serial.print(pwm[i]);Serial.print(',');}Serial.print(F(" | "));sensors();}}
