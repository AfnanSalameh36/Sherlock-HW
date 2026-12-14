// The planner receives synthetic ranging results. Never initialize a real sensor.
#pragma once
struct VL53L0X {
  unsigned char last_status=0;
  void setTimeout(int){}
  bool init(){return false;}
  void setAddress(unsigned char){}
  bool setMeasurementTimingBudget(unsigned long){return false;}
  void startContinuous(unsigned long){}
};
