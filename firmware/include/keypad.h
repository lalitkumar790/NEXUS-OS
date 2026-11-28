#pragma once
#include <Arduino.h>
#include <Wire.h>
class NexusKeypad {
 uint8_t addr; char candidate=0,stable=0; uint32_t changed=0,last=0;
 bool write(uint8_t v){Wire.beginTransmission(addr);Wire.write(v);return Wire.endTransmission()==0;}
 char scan(){
 static const char keys[]="123A456B789C*0#D";
 char found=0;unsigned count=0;
 for(uint8_t row=0;row<4;++row){
 if(!write(uint8_t(0xff & ~(1u<<row))))return 0;
 if(Wire.requestFrom(addr,uint8_t(1))!=1){write(0xff);return 0;}
 uint8_t v=Wire.read();
 for(uint8_t col=0;col<4;++col)if(!(v&(1u<<(col+4)))){found=keys[row*4+col];++count;}
 }
 write(0xff);return count==1?found:0;
 }
 public:
 explicit NexusKeypad(uint8_t address=0x20):addr(address){}
 bool begin(){return write(0xff);}
 char poll(uint32_t now){
 if(now-last<15)return 0;last=now;
 char raw=scan();if(raw!=candidate){candidate=raw;changed=now;}
 if(candidate!=stable&&now-changed>=35){stable=candidate;return stable;}
 return 0;
 }
};
