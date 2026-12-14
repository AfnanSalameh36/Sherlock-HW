// Compile with this directory on the include path. Both peripheral headers are stubs.
// Include the actual firmware so that state transitions and motion guards cannot drift.
#include "../../../Arduino/Movement_Development/Sherlock_V4_7_3/Sherlock_V4_7_3.ino"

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
void translateBy(float d){
  CHECK((mode==REVERSE && d<0)||(mode==FORWARD && d>0));
  x+=d;
  gx+=d*cos(yaw*PI/180);
  gy+=d*sin(yaw*PI/180);
  tick();
}
void exhaustFirst(bool reverseAllowed){
  start(-1);
  mm[3]=reverseAllowed?500:349;
  for(int offset=30;offset<=60;offset+=15){
    CHECK(targetYaw==-offset);
    arrive();
    if(offset<60)waitFor(TURN,ROTATE);
  }
  if(reverseAllowed)waitFor(BACKOFF,REVERSE);
  else waitFor(HOME,ROTATE);
}
int main(){
  resetInputs();
  if(!ENABLE_MOTORS){
    command("AUTO\n");tick();
    CHECK(!autoActive && stage==OFF && mode==IDLE);
    for(byte i=0;i<4;i++){drive(i,100);CHECK(pwm[i]==0);}
    puts("PASS stationary command lock and zero PWM");
    return 0;
  }
  command("AUTO\n");waitFor(APPROACH,FORWARD);
  mm[0]=301;mm[4]=50;tick();float speed=goal[0];
  CHECK(speed>0);
  mm[0]=300;tick();CHECK(fabs(goal[0]*2-speed)<0.001);
  rangeState[0]=2;tick();CHECK(fabs(goal[0]-speed)<0.001);
  rangeState[1]=rangeState[2]=2;tick();CHECK(stage==SENSOR_RECOVERY);
  puts("PASS forward speed, front-only minimum and OOR");

  for(int dir=-1;dir<=1;dir+=2){
    start(dir);
    arrive();
    mm[dir<0?2:0]=520;mm[1]=530;mm[dir<0?0:2]=170;
    waitFor(TURN,ROTATE);
    CHECK(targetYaw==45*dir && selectedBranch==dir && !failedBranches);
    CHECK(attempted[branchIndex()]==3 && failedAngles[branchIndex()]==1);
    if(dir<0)CHECK(Serial.output.find("VERIFY BLOCKED: FR 170 mm")!=std::string::npos);
    arrive();
    mm[0]=mm[2]=500;
    waitFor(APPROACH,FORWARD);
    CHECK(encounter);
    translateBy(0.19f);CHECK(encounter);
    gx=gy=0;translateBy(0.02f);CHECK(encounter);
    translateBy(0.11f);CHECK(!encounter && legs==0 && !failedBranches);
  }
  puts("PASS FR=170 after left 30, mirror, progressive turn and both progress gates");

  start(-1);
  arrive();
  mm[4]=235;
  waitFor(BACKOFF,REVERSE);
  CHECK(!failedBranches && angleIndex==1 && legs==1);
  translateBy(-0.04f);
  rangeState[3]=2;tick();
  CHECK(stage==SENSOR_RECOVERY && mode==IDLE && !failedBranches);
  rangeState[3]=1;
  waitFor(BACKOFF,REVERSE);
  CHECK(fabs(distanceGoal-0.06)<0.001);
  translateBy(-0.055f);
  mm[4]=500;waitFor(TURN,ROTATE);
  CHECK(targetYaw==-45 && adjusted==1 && !failedBranches && recoveryX==0);
  puts("PASS side clearance, reverse interruption, residual distance and same branch");

  exhaustFirst(false);
  CHECK(failedBranches==1 && failedAngles[0]==7 && !adjusted && targetYaw==0);
  arrive();waitFor(TURN,ROTATE);
  CHECK(selectedBranch==1 && initialBranch==-1 && targetYaw==30 && failedBranches==1);
  for(int i=0;i<3;i++){arrive();if(i<2)waitFor(TURN,ROTATE);}
  waitFor(BLOCKED,IDLE);
  CHECK(failedBranches==3 && encounter);
  command("PAUSE\n");command("RESUME\n");waitFor(BLOCKED,IDLE);
  CHECK(failedBranches==3);
  command("STOP\n");CHECK(stage==OFF && !encounter);
  puts("PASS 349 mm reverse rejection, H0 return, failed-side exclusion and termination");

  exhaustFirst(true);
  translateBy(-0.09f);
  waitFor(RETRACE,IDLE);
  CHECK(failedBranches==1 && adjusted==1 && legs==1);
  mm[0]=mm[1]=500;
  waitFor(RETRACE,FORWARD);
  CHECK(fabs(distanceGoal-0.09)<0.001);
  translateBy(0.08f);
  waitFor(HOME,ROTATE);
  CHECK(hypot(gx,gy)<POSE_TOL_M && targetYaw==0);
  arrive();mm[1]=220;
  waitFor(TURN,ROTATE);CHECK(targetYaw==30 && failedBranches==1);
  puts("PASS translated return to P0 then H0 and opposite branch");

  exhaustFirst(true);
  translateBy(-0.09f);
  waitFor(RETRACE,IDLE);
  waitFor(HOME,ROTATE);
  CHECK(returnSteps==0 && hypot(gx,gy)>POSE_TOL_M);
  arrive();waitFor(TURN,ROTATE);
  CHECK(failedBranches==1 && targetYaw==30 && recoveryX==0);
  puts("PASS obstructed return stops short and reassesses at offset");

  start(-1);arrive();
  mm[1]=500;waitFor(APPROACH,FORWARD);
  translateBy(0.08f);mm[1]=220;tick();
  waitFor(TURN,ROTATE);
  CHECK(targetYaw==-45 && encounterYaw==0 && legs==1);
  arrive();waitFor(TURN,ROTATE);arrive();
  mm[3]=300;waitFor(RETRACE,IDLE);mm[3]=500;
  waitFor(RETRACE,ROTATE);CHECK(targetYaw==-30);
  arrive();waitFor(RETRACE,REVERSE);
  mm[3]=200;tick();CHECK(mode==SETTLE && stage==HOME && failedBranches==1);
  puts("PASS short forward probe, recorded alignment and emergency rear stop during return");

  start(1,175);yaw=185;
  rangeState[4]=3;tick();CHECK(stage==SENSOR_RECOVERY && !failedBranches);
  rangeState[4]=1;waitFor(TURN,ROTATE);CHECK(targetYaw==205);
  rangeState[0]=0;tick();CHECK(stage==SENSOR_RECOVERY && !failedBranches);
  rangeState[0]=1;waitFor(TURN,ROTATE);
  lastRange[5]=clockMs-251;safetyCheck();CHECK(stage==SENSOR_RECOVERY);
  command("S\n");clockMs+=60000;readings();command("RESUME\n");
  waitFor(TURN,ROTATE);CHECK(targetYaw==205 && !failedBranches);
  clockMs=recoverySince+RECOVERY_LIMIT;readings();safetyCheck();
  CHECK(stage==BLOCKED && mode==IDLE && !failedBranches);
  puts("PASS I2C, invalid, stale, yaw wrap, pause and active time bound");

  start(-1);arrive();waitFor(VERIFY,IDLE);
  clockMs+=400;readings();updateAuto();CHECK(stage==VERIFY && mode==IDLE);
  tick();CHECK(stage==TURN);
  mm[5]=249;tick();CHECK(mode==SETTLE);
  mm[3]=350;waitFor(BACKOFF,REVERSE);
  CHECK(adjusted==1);
  mm[3]=200;tick();CHECK(mode==SETTLE);
  waitFor(BLOCKED,IDLE);
  CHECK(adjusted==1 && failedBranches==1);
  puts("PASS sweep stop, exact rear thresholds and no repeated adjustment");

  start(-1);arrive();
  mm[0]=170;rangeState[2]=2;
  waitFor(SENSOR_RECOVERY,IDLE);
  CHECK(angleIndex==1 && failedAngles[0]==1 && !failedBranches);
  rangeState[2]=1;
  waitFor(TURN,ROTATE);
  CHECK(targetYaw==-45 && attempted[0]==3 && failedAngles[0]==1);
  puts("PASS missing corner before refinement cannot skip an untried angle");

  resetInputs();mm[1]=240;mm[0]=470;mm[2]=500;
  command("AUTO\n");waitFor(PLAN,IDLE);
  if(!encounter)tick();
  CHECK(encounter && mode==IDLE);
  clockMs+=100;readings();lastRange[4]=stageMs;
  updateAuto();CHECK(stage==PLAN && mode==IDLE);
  tick();CHECK(selectedBranch==1 && targetYaw==30);
  puts("PASS post-stop six-channel frame and right tie-break at 30 mm");

  exhaustFirst(true);translateBy(-0.09f);waitFor(RETRACE,IDLE);
  mm[1]=500;mm[0]=380;
  waitFor(HOME,ROTATE);
  CHECK(returnSteps==0 && failedBranches==1 && legs==1);
  puts("PASS insufficient front reserve prevents forward retrace");
}
