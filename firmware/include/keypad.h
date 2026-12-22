#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "keypad_debounce.h"
#include "keypad_io_status.h"

class NexusKeypad {
 uint8_t addr;
 uint32_t last=0;
 KeypadDebouncer debouncer;
 KeypadIoStatus ioStatus;

 bool write(uint8_t value) {
  Wire.beginTransmission(addr);
  Wire.write(value);
  return Wire.endTransmission()==0;
 }

 bool failedScan() {
  ioStatus.failure();
  write(0xff); // Best-effort: leave every PCF8574 row inactive.
  return false;
 }

 bool scan(char& result) {
  static const char keys[]="123A456B789C*0#D";
  char found=0;
  unsigned count=0;
  result=0;
  for(uint8_t row=0;row<4;++row) {
   if(!write(uint8_t(0xff & ~(1u<<row)))) return failedScan();
   if(Wire.requestFrom(addr,uint8_t(1))!=1) return failedScan();
   uint8_t value=Wire.read();
   for(uint8_t col=0;col<4;++col) {
    if(!(value&(1u<<(col+4)))) {
     found=keys[row*4+col];
     ++count;
    }
   }
  }
  if(!write(0xff)) return failedScan();
  ioStatus.success();
  result=count==1?found:0;
  return true;
 }

 public:
 explicit NexusKeypad(uint8_t address=0x20):addr(address){}
 bool begin() {
  if(!write(0xff)) {
   ioStatus.failure();
   return false;
  }
  ioStatus.success();
  return true;
 }
 char poll(uint32_t now) {
  if(static_cast<uint32_t>(now-last)<15) return 0;
  last=now;
  char raw=0,transition=0;
  // A failed bus transaction is unknown input, not a key release.
  if(!scan(raw)) return 0;
  return debouncer.update(raw,now,transition)?transition:0;
 }
 bool online() const { return ioStatus.online(); }
 uint32_t scanErrors() const { return ioStatus.failures(); }
};
