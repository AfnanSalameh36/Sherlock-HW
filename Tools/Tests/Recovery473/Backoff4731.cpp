// MSVC host tests. Use the inert Wire and VL53L0X headers in this directory.
#include "../../../Arduino/Movement_Development/Sherlock_V4_7_3_1/Sherlock_V4_7_3_1.ino"

#define CHECK(expr) do{if(!(expr)){fprintf(stderr,"FAIL line %d: %s, at %lu stage %d mode %d\n",__LINE__,#expr,clockMs,stage,mode);exit(1);}}while(0)
void frame(){for(int i=0;i<6;i++)lastRange[i]=clockMs;}
void tick(float reverseMM=0){
  clockMs+=100;
  gx-=reverseMM/1000;
  x-=reverseMM/1000;
  frame();
  safetyCheck();movement();updateAuto();safetyCheck();
  for(int i=0;i<12;i++)telemetry();
}
void start(){
  stopAll();clearRecovery();faultLatched=false;
  imuOK=tofOK=autoActive=true;
  clockMs=27000;gx=gy=yaw=x=y=yawRate=0;
  for(int i=0;i<6;i++){mm[i]=500;seen[i]=true;rangeState[i]=1;}
  mm[0]=mm[2]=220;mm[1]=200;
  frame();startRecovery();plan();
  CHECK(stage==BACKOFF && mode==REVERSE && !selectedBranch && legs==1);
  tick();
}
void rearHold(){
  rangeState[3]=2;tick();
  CHECK(stage==SENSOR_RECOVERY && mode==IDLE && goal[0]==0);
  rangeState[3]=1;
  for(int i=0;i<14&&mode==IDLE&&stage!=BLOCKED;i++)tick();
}
int main(){
  if(!ENABLE_MOTORS){
    imuOK=true;
    for(int i=0;i<6;i++){seen[i]=true;rangeState[i]=1;mm[i]=500;}
    Serial.input="AUTO\n";serialUpdate();
    CHECK(mode==IDLE && stage==OFF && !autoActive);
    puts("PASS disabled startup");return 0;
  }
  start();
  for(int i=0;i<6;i++)tick(4);
  mm[0]=260;frame();safetyCheck();
  CHECK(mode==SETTLE && goal[0]==0);
  for(int i=0;i<6;i++)tick();
  CHECK(mode==IDLE && stage==BACKOFF);
  clockMs+=100;frame();lastRange[2]=stageMs;updateAuto();
  CHECK(mode==IDLE);
  tick();CHECK(mode==ROTATE && targetYaw==30 && legs==1);
  puts("PASS early clearance, settle, post-stop frame and immediate right turn");

  start();tick(20);rearHold();
  CHECK(mode==REVERSE && fabs(distanceGoal-0.08)<0.0001);
  tick(20);rearHold();
  CHECK(mode==REVERSE && fabs(distanceGoal-0.06)<0.0001 && legs==1 && adjusted==4);
  mm[0]=280;tick();CHECK(mode==SETTLE);
  for(int i=0;i<7;i++)tick();
  CHECK(mode==ROTATE && targetYaw==30 && recoverySince==27000);
  puts("PASS two REAR OOR holds, single adjustment and cumulative travel");

  // Synthetic reconstruction. OOR times and intermediate positions were not logged.
  start();
  for(int i=0;i<8;i++)tick(4);
  rearHold();
  for(int i=0;i<8;i++)tick(4);
  rearHold();
  while(clockMs<31500)tick(2);
  CHECK(clockMs==31500 && mode==REVERSE && backoffTravel<0.075f);
  for(int i=0;i<10;i++)tick(); // zero encoder movement
  CHECK(mode==SETTLE && goal[0]==0);
  mm[0]=300;
  for(int i=0;i<7;i++)tick();
  CHECK(mode==ROTATE && targetYaw==30 && clockMs==33200 && legs==1);
  puts("PASS synthetic 27 s onset, two holds, stopped at 31.5 s, right target at 33.2 s");

  start();
  float oldRPM=0.01575f*0.8f*60/(2*PI*R);
  CHECK(fabs(oldRPM-3.7)<0.05 && rpm[0]==0);
  tick(84.25f);CHECK(mode==SETTLE && goal[0]==0);
  start();tick(70);
  for(int i=0;i<4;i++)CHECK(goal[i]<-8.8 && rpm[i]==0);
  for(int i=0;i<9;i++)tick();
  CHECK(mode==REVERSE);tick();
  CHECK(mode==SETTLE && goal[0]==0 && !faultLatched);
  mm[0]=300;for(int i=0;i<7;i++)tick();
  CHECK(mode==ROTATE && targetYaw==30);
  puts("PASS old 3.7 rpm residual, minimum wheel demand, 1 s stall and replan");

  start();for(int i=0;i<19;i++)tick(4);
  CHECK(mode==SETTLE && backoffTravel<0.1);
  start();tick(40);rearHold();tick(61);
  CHECK(mode==SETTLE && goal[0]==0);
  puts("PASS tolerance and sampled cap after interruption");

  start();tick(5);
  rangeState[3]=2;tick();
  for(int i=0;i<65;i++){rangeState[3]=i%2?1:2;tick();CHECK(mode==IDLE);}
  CHECK(!backoffInterrupted && stage==SENSOR_RECOVERY);
  rangeState[3]=1;mm[0]=320;
  for(int i=0;i<14 && mode==IDLE;i++)tick();
  CHECK(mode==ROTATE && targetYaw==30 && legs==1);
  puts("PASS expiry in repeated holds, no further reverse");

  start();mm[3]=200;tick();CHECK(mode==SETTLE && goal[0]==0);
  start();rangeState[0]=3;tick();CHECK(stage==SENSOR_RECOVERY);
  imuUs=micros()-11000;updateIMU();CHECK(stage==FAULT && faultLatched && !autoActive);
  puts("PASS rear stop, FR I2C hold and IMU read fault");
}
