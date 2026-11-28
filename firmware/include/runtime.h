#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
struct Runtime {
 enum App : uint8_t { Home, Chat, Poll, Matrix };
 struct Descriptor { App id; char shortcut; const char* name; };
 static const Descriptor* registry(size_t& count){
 static const Descriptor entries[]={{Home,'D',"Home"},{Chat,'1',"Ghost Chat"},{Poll,'2',"Live Poll"},{Matrix,'3',"Matrix Display"}};
 count=sizeof(entries)/sizeof(entries[0]);return entries;
 }
 App active=Home;
 uint32_t transitions=0;
 using Lifecycle=void(*)(App,App);
 Lifecycle onExit=nullptr,onEnter=nullptr;
 void setLifecycle(Lifecycle exitFn,Lifecycle enterFn){onExit=exitFn;onEnter=enterFn;}
 bool launch(App target){
 size_t n;const auto* entries=registry(n);
 for(size_t i=0;i<n;++i)if(entries[i].id==target){if(active!=target){App old=active;if(onExit)onExit(old,target);active=target;++transitions;if(onEnter)onEnter(old,target);}return true;}
 return false;
 }
 const char* appName() const {size_t n;const auto* entries=registry(n);for(size_t i=0;i<n;++i)if(entries[i].id==active)return entries[i].name;return "Unknown";}

 char inbox[97]={};
 uint16_t votes[2]={0,0};
 uint8_t color=0;
 void key(char k){size_t n;const auto* entries=registry(n);for(size_t i=0;i<n;++i)if(entries[i].shortcut==k){launch(entries[i].id);return;}if(k=='A'&&active==Matrix)color=(color+1)%4;}
 bool message(const char* s){if(!s)return false;size_t n=strlen(s);if(active!=Chat||!n||n>96)return false;memcpy(inbox,s,n+1);return true;}
 bool vote(unsigned n){if(active!=Poll||n>1||votes[n]==65535)return false;++votes[n];return true;}
};
