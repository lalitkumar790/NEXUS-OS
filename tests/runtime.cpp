#include "../firmware/include/runtime.h"
#include <assert.h>
int main(){Runtime r;assert(!r.message("hello"));r.key('1');assert(r.message("hello"));assert(!strcmp(r.inbox,"hello"));r.key('2');assert(r.vote(0));assert(!r.vote(2));r.key('3');r.key('A');assert(r.color==1);r.key('D');assert(r.active==Runtime::Home);}
