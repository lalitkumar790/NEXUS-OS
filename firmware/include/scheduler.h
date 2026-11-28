#pragma once
#include <stdint.h>
class Scheduler {
 public: using Callback=void(*)();
 private:
 struct Task{Callback fn;uint32_t period,last;};
 Task tasks[8]={};uint8_t count=0;
 public:
 bool add(Callback fn,uint32_t period,uint32_t now){if(!fn||!period||count==8)return false;tasks[count++]={fn,period,now};return true;}
 void run(uint32_t now){const uint8_t n=count;for(uint8_t i=0;i<n;++i){auto &t=tasks[i];if(now-t.last>=t.period){t.last=now;t.fn();}}}
 uint8_t size()const{return count;}
};
