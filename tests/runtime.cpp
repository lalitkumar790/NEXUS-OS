#include "../firmware/include/runtime.h"
#include "../firmware/include/compose.h"
#include "../firmware/include/keypad_debounce.h"
#include "../firmware/include/keypad_io_status.h"
#include "../firmware/include/settings.h"
#include <assert.h>
#include "../firmware/include/events.h"
#include "../firmware/include/scheduler.h"
#include "../firmware/include/package_removal_recovery.h"
#include <string>
#include "../firmware/include/package_recovery.h"
#include <string>

static void testKeypadDebouncer() {
 KeypadDebouncer debounce;
 char transition='?';
 assert(!debounce.update('1',100,transition));
 assert(transition==0);
 // A short contact bounce must restart the settling interval.
 assert(!debounce.update(0,120,transition));
 assert(!debounce.update('1',130,transition));
 assert(!debounce.update('1',164,transition));
 assert(debounce.update('1',165,transition));
 assert(transition=='1'&&debounce.stableKey()=='1');
 assert(!debounce.update('1',300,transition));
 // Release is also debounced and reported as a transition to zero.
 assert(!debounce.update(0,310,transition));
 assert(!debounce.update(0,344,transition));
 assert(debounce.update(0,345,transition));
 assert(transition==0&&debounce.stableKey()==0);
 // Unsigned elapsed-time arithmetic remains correct across millis() wrap.
 KeypadDebouncer wrapping;
 assert(!wrapping.update('2',0xfffffff0u,transition));
 assert(!wrapping.update('2',0x12u,transition));
 assert(wrapping.update('2',0x13u,transition));
 assert(transition=='2');
}

static void testKeypadIoStatus() {
 KeypadIoStatus status;
 assert(!status.online() && status.failures()==0);
 status.success();
 assert(status.online() && status.failures()==0);
 status.failure();
 assert(!status.online() && status.failures()==1);
 // Recovery restores online state without erasing diagnostic history.
 status.success();
 assert(status.online() && status.failures()==1);
 status.failure();
 status.failure();
 assert(!status.online() && status.failures()==3);
}

struct FakePackageFs {
 bool active,backup,swap;
 int renameCalls,failAt;
 FakePackageFs(bool a,bool b,bool s,int fail=0):active(a),backup(b),swap(s),renameCalls(0),failAt(fail){}
 bool exists(const char* path) const {
  if(std::string(path)=="active")return active;
  if(std::string(path)=="backup")return backup;
  if(std::string(path)=="swap")return swap;
  return false;
 }
 bool rename(const char* from,const char* to) {
  ++renameCalls;if(failAt&&renameCalls==failAt)return false;
  bool* source=std::string(from)=="active"?&active:std::string(from)=="backup"?&backup:&swap;
  bool* target=std::string(to)=="active"?&active:std::string(to)=="backup"?&backup:&swap;
  if(!*source||*target)return false;
  *source=false;*target=true;return true;
 }
};
static void testPackageRecovery(){
 FakePackageFs clean(true,true,false);
 assert(recoverPackageRollback(clean,"active","backup","swap")==PackageRecoveryClean);
 FakePackageFs failFirst(false,true,true,1);
 assert(recoverPackageRollback(failFirst,"active","backup","swap")==PackageRecoveryFailed);
 assert(!failFirst.active&&failFirst.backup&&failFirst.swap);
 FakePackageFs failSecond(false,true,true,2);
 assert(recoverPackageRollback(failSecond,"active","backup","swap")==PackageRecoveryFailed);
 assert(failSecond.active&&!failSecond.backup&&failSecond.swap);
 failSecond.failAt=0;
 assert(recoverPackageRollback(failSecond,"active","backup","swap")==PackageRecoveryCompleted);
 assert(failSecond.active&&failSecond.backup&&!failSecond.swap);
 FakePackageFs displaced(true,false,true);
 assert(recoverPackageRollback(displaced,"active","backup","swap")==PackageRecoveryCompleted);
 assert(displaced.active&&displaced.backup&&!displaced.swap);
 FakePackageFs ambiguous(true,true,true);
 assert(recoverPackageRollback(ambiguous,"active","backup","swap")==PackageRecoveryAmbiguous);
 assert(ambiguous.active&&ambiguous.backup&&ambiguous.swap);
 FakePackageFs orphan(false,false,true);
 assert(recoverPackageRollback(orphan,"active","backup","swap")==PackageRecoveryAmbiguous);
 assert(!orphan.active&&!orphan.backup&&orphan.swap);
}

struct FakeRemovalFs {
 bool active,marker;
 int renameCalls,failAt;
 FakeRemovalFs(bool a,bool m,int fail=0):active(a),marker(m),renameCalls(0),failAt(fail){}
 bool exists(const char* path) const {
  if(std::string(path)=="active")return active;
  if(std::string(path)=="marker")return marker;
  return false;
 }
 bool rename(const char* from,const char* to) {
  ++renameCalls;
  if(failAt&&renameCalls==failAt)return false;
  if(std::string(from)!="marker"||std::string(to)!="active"||!marker||active)return false;
  marker=false;active=true;return true;
 }
};
static void testPackageRemovalRecovery(){
 FakeRemovalFs clean(true,false);
 assert(recoverPackageRemoval(clean,"active","marker")==PackageRemovalRecoveryClean);
 FakeRemovalFs interrupted(false,true,1);
 assert(recoverPackageRemoval(interrupted,"active","marker")==PackageRemovalRecoveryFailed);
 assert(!interrupted.active&&interrupted.marker);
 interrupted.failAt=0;
 assert(recoverPackageRemoval(interrupted,"active","marker")==PackageRemovalRecoveryRestored);
 assert(interrupted.active&&!interrupted.marker);
 FakeRemovalFs ambiguous(true,true);
 assert(recoverPackageRemoval(ambiguous,"active","marker")==PackageRemovalRecoveryAmbiguous);
 assert(ambiguous.active&&ambiguous.marker);
 FakeRemovalFs markerOnly(false,true);
 assert(recoverPackageRemoval(markerOnly,"active","marker")==PackageRemovalRecoveryRestored);
 assert(markerOnly.active&&!markerOnly.marker);
}

static void testSettingsPolicy() {
 NexusSettings defaults=nexusDefaultSettings();
 assert(nexusSettingsValid(defaults));
 assert(defaults.schemaVersion==1 && defaults.screenIdleMs==60000u);
 bool fallback=false;
 NexusSettings accepted=defaults;
 accepted.screenIdleMs=10000u;
 assert(nexusSettingsValid(accepted));
 NexusSettings result=nexusValidatedSettings(accepted,fallback);
 assert(!fallback && result.screenIdleMs==10000u);
 accepted.screenIdleMs=600000u;
 assert(nexusSettingsValid(accepted));
 accepted.screenIdleMs=9999u;
 assert(!nexusSettingsValid(accepted));
 result=nexusValidatedSettings(accepted,fallback);
 assert(fallback && result.screenIdleMs==60000u);
 accepted=defaults;accepted.messageCooldownMs=249u;
 assert(!nexusSettingsValid(accepted));
 accepted=defaults;accepted.messageCooldownMs=5001u;
 assert(!nexusSettingsValid(accepted));
 accepted=defaults;accepted.maxGuests=0;
 assert(!nexusSettingsValid(accepted));
 accepted=defaults;accepted.maxGuests=6;
 assert(!nexusSettingsValid(accepted));
 accepted=defaults;accepted.schemaVersion=2;
 assert(!nexusSettingsValid(accepted));
}

static unsigned calls=0;static void tick(){++calls;}
static Scheduler *mutatingScheduler=nullptr;
static Scheduler::TaskId selfTask=Scheduler::InvalidTask, removedTask=Scheduler::InvalidTask, addedTask=Scheduler::InvalidTask;
static unsigned mutationCalls=0, addedCalls=0;
static void addedTick(){++addedCalls;}
static void removeOther(){++mutationCalls;assert(mutatingScheduler->remove(removedTask));}
static void removeSelf(){++mutationCalls;assert(mutatingScheduler->remove(selfTask));}
static void addDuringRun(){++mutationCalls;addedTask=mutatingScheduler->addTask(addedTick,1,10);assert(addedTask!=Scheduler::InvalidTask);}
static unsigned exits=0,enters=0;static void exitApp(Runtime::App,Runtime::App){++exits;}static void enterApp(Runtime::App,Runtime::App){++enters;}
int main(){
 testKeypadDebouncer();
 testKeypadIoStatus();
 testSettingsPolicy();
 testPackageRemovalRecovery();
 testPackageRecovery();
 Runtime life;life.setLifecycle(exitApp,enterApp);assert(life.launch(Runtime::Chat));assert(life.launch(Runtime::Chat));assert(!life.launch(static_cast<Runtime::App>(99)));assert(exits==1&&enters==1);assert(!life.message(nullptr));
 Scheduler s;assert(!s.add(nullptr,10,0));assert(!s.add(tick,0,0));assert(s.add(tick,10,0xfffffffau));s.run(3);assert(calls==0);s.run(4);assert(calls==1);s.run(100);assert(calls==2);s.run(100);assert(calls==2);for(int i=0;i<7;++i)assert(s.add(tick,10,100));assert(!s.add(tick,10,100));
 Scheduler managed;mutatingScheduler=&managed;
 removedTask=managed.addTask(tick,1,0);assert(removedTask!=Scheduler::InvalidTask);
 Scheduler::TaskId remover=managed.addTask(removeOther,1,0);assert(remover!=Scheduler::InvalidTask);
 managed.run(1);assert(mutationCalls==1);assert(managed.size()==1);
 assert(!managed.remove(removedTask));assert(managed.remove(remover));assert(managed.size()==0);
 selfTask=managed.addTask(removeSelf,1,1);assert(selfTask!=Scheduler::InvalidTask);
 managed.run(2);assert(mutationCalls==2&&managed.size()==0);assert(!managed.remove(selfTask));
 Scheduler::TaskId adder=managed.addTask(addDuringRun,1,2);assert(adder!=Scheduler::InvalidTask);
 managed.run(3);assert(mutationCalls==3&&addedCalls==0&&managed.size()==2);
 managed.run(4);assert(addedCalls==1&&mutationCalls==4);
 managed.clear();assert(managed.size()==0);assert(!managed.remove(addedTask));
 for(unsigned i=0;i<8;++i)assert(managed.addTask(tick,1,0)!=Scheduler::InvalidTask);
 assert(managed.size()==8);assert(managed.addTask(tick,1,0)==Scheduler::InvalidTask);
 managed.clear();assert(managed.size()==0);
 EventQueue q;Event e;assert(!q.pop(e));for(unsigned i=0;i<16;++i)assert(q.push({Event::Key,uint8_t(i)}));assert(!q.push({Event::Tick,0}));assert(q.lost()==1);
 q.clear();assert(q.size()==0);assert(q.lost()==1);assert(!q.pop(e));assert(q.push({Event::Key,42}));assert(q.pop(e)&&e.value==42);
 assert(q.push({Event::Key,43}));q.clear();assert(q.size()==0&&q.lost()==1);assert(!q.pop(e));
 Runtime r;size_t n=0;auto entries=Runtime::registry(n);assert(n==4);assert(entries[0].id==Runtime::Home);
 assert(!r.message("hello"));assert(!r.launch(static_cast<Runtime::App>(99)));assert(r.transitions==0);
 r.key('1');assert(r.transitions==1);r.key('1');assert(r.transitions==1);assert(r.message("hello"));assert(!strcmp(r.inbox,"hello"));
 r.key('2');assert(r.vote(0));assert(!r.vote(2));r.votes[0]=65535;assert(!r.vote(0));
 r.key('3');r.key('A');assert(r.color==1);r.key('D');assert(r.active==Runtime::Home);assert(r.transitions==4);
 Composer c;c.key('2',100);c.key('2',200);assert(!strcmp(c.text,"B"));c.key('2',1100);assert(!strcmp(c.text,"BA"));c.commit();c.key('2',1200);assert(!strcmp(c.text,"BAA"));c.erase();assert(!strcmp(c.text,"BA"));c.clear();
 for(unsigned i=0;i<110;++i)c.key('0',i*1000);assert(c.len==96);assert(c.text[96]==0);c.clear();assert(c.len==0);
}
