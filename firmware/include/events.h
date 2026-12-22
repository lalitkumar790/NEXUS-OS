#pragma once
#include <stdint.h>
struct Event { enum Kind:uint8_t { Key, Tick, GuestChanged }; Kind kind; uint8_t value; };
class EventQueue {
 static constexpr uint8_t Capacity=16;
 Event data[Capacity]={};uint8_t head=0,tail=0,count=0;
 uint32_t dropped=0;
 public:
 bool push(Event e){if(count==Capacity){++dropped;return false;}data[tail]=e;tail=(tail+1)%Capacity;++count;return true;}
 bool pop(Event& e){if(!count)return false;e=data[head];head=(head+1)%Capacity;--count;return true;}
 // Discard pending work during an explicit lifecycle reset without erasing
 // the cumulative overflow diagnostic counter.
 void clear(){head=0;tail=0;count=0;}
 uint8_t size() const{return count;}
 uint32_t lost() const{return dropped;}
};
