#include <Wire.h>
#include <Adafruit_VL53L0X.h>
const byte N=6;
Adafruit_VL53L0X tof[N];
const byte xshut[N]={26,27,28,29,30,31};
const byte addr[N]={0x30,0x31,0x32,0x33,0x34,0x35};
// Labels from successful diagnostic; side mapping still provisional.
const char* names[N]={"FRONT RIGHT","FRONT CENTER","FRONT LEFT","REAR","SIDE LEFT","SIDE RIGHT"};
bool ready[N]={false};
unsigned long roundNumber=0;
void setup(){
 Serial.begin(115200);
 for(byte i=0;i<N;i++){digitalWrite(xshut[i],LOW);pinMode(xshut[i],OUTPUT);}
 delay(500); Wire.begin(); Wire.setClock(50000); Wire.setWireTimeout(25000,true);
 Serial.println("=========================");Serial.println("SHERLOCK - 6 TOF TEST");Serial.println("=========================");
 byte readyCount=0;
 for(byte i=0;i<N;i++){
  pinMode(xshut[i],INPUT);delay(300);Serial.print(names[i]);Serial.print(": ");
  ready[i]=tof[i].begin(addr[i],false,&Wire,Adafruit_VL53L0X::VL53L0X_SENSE_HIGH_ACCURACY);
  if(ready[i]){Serial.println("READY");readyCount++;}
  else{Serial.println("FAILED");digitalWrite(xshut[i],LOW);pinMode(xshut[i],OUTPUT);}
  delay(200);
 }
 Serial.print("SENSORS READY: ");Serial.print(readyCount);Serial.println("/6");delay(1000);
}
void loop(){
 roundNumber++;Serial.println("-------------------------");Serial.print("ROUND: ");Serial.print(roundNumber);Serial.print(" | UPTIME: ");Serial.print(millis()/1000);Serial.println(" sec");
 for(byte i=0;i<N;i++){
  Serial.print(names[i]);Serial.print(" | ");
  if(!ready[i]){Serial.println("NOT READY");continue;}
  Wire.beginTransmission(addr[i]);byte error=Wire.endTransmission();
  if(error!=0){Serial.print("I2C ERROR: ");Serial.println(error);delay(1000);continue;}
  Wire.clearWireTimeoutFlag();VL53L0X_RangingMeasurementData_t m={};
  VL53L0X_Error result=tof[i].rangingTest(&m,false);
  if(Wire.getWireTimeoutFlag())Serial.println("I2C TIMEOUT");
  else if(result!=VL53L0X_ERROR_NONE){Serial.print("API ERROR: ");Serial.println((int)result);}
  else if(m.RangeStatus==0){Serial.print(m.RangeMilliMeter/10.0,1);Serial.println(" cm");}
  else{Serial.print("INVALID | Status: ");Serial.println(m.RangeStatus);}
  delay(1000);
 }
 delay(1000);
}
