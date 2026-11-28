#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
struct Composer {
 char text[97]={}; size_t len=0; char previous=0; unsigned index=0; uint32_t last=0;
 void clear(){len=0;text[0]=0;previous=0;index=0;}
 void commit(){previous=0;}
 void erase(){if(len)text[--len]=0;commit();}
 void key(char k,uint32_t now){
 static const char* letters[]={" ",".,!?","ABC","DEF","GHI","JKL","MNO","PQRS","TUV","WXYZ"};
 if(k<'0'||k>'9')return;
 const char* group=letters[k-'0'];
 if(k!='0'&&previous==k&&len&&now-last<800){index=(index+1)%strlen(group);text[len-1]=group[index];}
 else {if(len>=96){commit();return;}index=0;text[len++]=group[0];text[len]=0;}
 previous=k;last=now;
 }
};
