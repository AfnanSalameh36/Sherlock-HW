// Compile with this directory on the include path. Both peripheral headers are stubs.
// Include the actual firmware so that state transitions and motion guards cannot drift.
#include "../../../Arduino/Movement_Development/Sherlock_V4_7_3_2/Sherlock_V4_7_3_2.ino"

#define CHECK(expr) do { if(!(expr)){fprintf(stderr,"line %d: %s (time=%lu stage=%d mode=%d yaw=%.1f target=%.1f)\n",__LINE__,#expr,clockMs,stage,mode,yaw,targetYaw);exit(1);} }while(0)
void command(const char* s){Serial.input=s;serialUpdate();}
void readings(){
  for(byte i=0;i<6;i++)lastRange[i]=clockMs;
}
void tick(){
  clockMs+=100;
  readings();
  safetyCheck();
  movement();
  updateAuto();
  safetyCheck();
  for(int i=0;i<12;i++)telemetry();
}
void waitFor(AutoStage next,Mode m){
  for(int i=0;i<30&&(stage!=next||mode!=m);i++)tick();
  CHECK(stage==next && mode==m);
}
void resetInputs(){
  stopAll();clearRecovery();faultLatched=false;
  imuOK=tofOK=true;
  clockMs+=1000;
  gx=gy=yaw=x=y=yawRate=0;
  for(byte i=0;i<6;i++){mm[i]=500;seen[i]=true;rangeState[i]=1;}
  eventHead=eventCount=0;
  Serial.output.clear();
  readings();
}
void start(int side,float heading=0){
  resetInputs();
  yaw=heading;
  command("AUTO\n");
  waitFor(APPROACH,FORWARD);
  mm[1]=250;
  mm[side<0?0:2]=380;
  tick();
  CHECK(encounter && encounterYaw==heading && mode==SETTLE);
  waitFor(TURN,ROTATE);
  CHECK(selectedBranch==side && initialBranch==side && targetYaw==heading+30*side);
}
void arrive(){
  CHECK(mode==ROTATE);
  yaw=targetYaw;
  tick();
  CHECK(mode==SETTLE);
}
void rear(byte status,uint16_t raw){
  rangeState[3]=status;mm[3]=raw;lastRange[3]=clockMs;
}
void backoff(){
  resetInputs();autoActive=true;safetyCheck();
  mm[0]=mm[1]=mm[2]=220;
  startRecovery();rear(2,8191);plan();safetyCheck();
  CHECK(stage==BACKOFF && mode==REVERSE && legs==1);
}
int main(){
  resetInputs();
  if(!ENABLE_MOTORS){
    command("AUTO\n");tick();CHECK(!autoActive && stage==OFF);
    puts("PASS disabled startup");return 0;
  }
  for(int dir=-1;dir<=1;dir+=2){
    start(dir);
    for(int angle=30;angle<=60;angle+=15){
      CHECK(targetYaw==dir*angle);
      rear(1,600);tick();rear(2,8190);tick();tick();
      CHECK(mode==ROTATE && stage==TURN && !failedBranches);
      rear(1,680);tick();arrive();
      if(angle<60)waitFor(TURN,ROTATE);
    }
    rear(1,349);waitFor(HOME,ROTATE);
    rear(2,8191);tick();CHECK(stage==HOME && mode==ROTATE && targetYaw==0);
    rear(1,600);tick();arrive();waitFor(TURN,ROTATE);
    CHECK(targetYaw==-dir*30 && failedBranches==branchBit(dir));
    CHECK(Serial.output.find("HOLD REAR")==std::string::npos);
  }
  puts("PASS initial, progressive, HOME and opposite turns with gaps");
  backoff();
  for(int i=0;i<4;i++){
    rear(1,640);tick();rear(2,8191);tick();
    CHECK(mode==REVERSE && stage==BACKOFF && !backoffInterrupted && legs==1);
  }
  rear(1,200);safetyCheck();CHECK(mode==SETTLE && goal[0]==0);
  puts("PASS provisional reverse start, intermittent OOR and 200 mm stop");
  start(1);rear(2,8190);tick();rear(1,150);safetyCheck();
  CHECK(mode==SETTLE && goal[0]==0 && !failedBranches);
  puts("PASS immediate 150 mm sweep stop");
  backoff();for(int i=0;i<4;i++)tick();
  CHECK(mode==REVERSE);tick();
  CHECK(stage==SENSOR_RECOVERY && mode==IDLE && rearOorExpired && goal[0]==0);
  for(int i=0;i<15;i++)tick();
  CHECK(stage==SENSOR_RECOVERY && !rearCanStart());
  rear(1,600);waitFor(BACKOFF,REVERSE);
  CHECK(!rearOorExpired && legs==1);
  puts("PASS persistent OOR stops at 500 ms and requires a valid return");
  for(int s=0;s<3;s++){
    start(-1);
    if(s==0)rear(0,8191);
    if(s==1){rear(2,8190);lastRange[3]-=251;}
    if(s==2)rear(3,650);
    safetyCheck();CHECK(mode==IDLE && stage==SENSOR_RECOVERY && !failedBranches);
    CHECK(!rearCanStart());
  }
  puts("PASS invalid, stale and I2C fail closed despite raw values");
  resetInputs();autoActive=true;safetyCheck();startRecovery();
  CHECK(rememberLeg(1));gx=0.08f;cursor=1;enter(RETRACE);
  rear(2,8190);tick();CHECK(stage==RETRACE && mode==REVERSE);
  rear(1,200);safetyCheck();CHECK(stage==HOME && mode==SETTLE);
  puts("PASS retrace start and stop");
  resetInputs();command("AUTO\n");waitFor(APPROACH,FORWARD);
  rear(2,8191);tick();CHECK(mode==FORWARD);
  rear(3,8191);safetyCheck();CHECK(mode==IDLE && stage==SENSOR_RECOVERY);
  start(-1);rear(2,8190);rangeState[4]=2;tick();
  CHECK(stage==SENSOR_RECOVERY && Serial.output.find("HOLD SIDE_LEFT OOR")!=std::string::npos);
  puts("PASS forward rear monitoring and unchanged side OOR hold");
}
