#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
struct Runtime {
 enum App : uint8_t { Home, Chat, Poll, Matrix };
 App active=Home;
 char inbox[97]={};
 uint16_t votes[2]={0,0};
 uint8_t color=0;
 void key(char k){if(k=='D')active=Home;else if(k>='1'&&k<='3')active=App(k-'0');else if(k=='A'&&active==Matrix)color=(color+1)%4;}
 bool message(const char* s){size_t n=strlen(s);if(active!=Chat||!n||n>96)return false;memcpy(inbox,s,n+1);return true;}
 bool vote(unsigned n){if(active!=Poll||n>1||votes[n]==65535)return false;++votes[n];return true;}
};
