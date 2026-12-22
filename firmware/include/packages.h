#pragma once
#include "package_recovery.h"
#include "package_removal_recovery.h"
#include "package_storage_policy.h"
static uint32_t installStart=0;
static String token;
static File incoming;
static String target;
static size_t received=0;
static bool accepted=false, complete=false;
static bool validId(const String& s){
 if(!s.length()||s.length()>20)return false;
 for(unsigned i=0;i<s.length();i++){char c=s[i];if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'))return false;}return true;
}
static void openInstall(){
 if(WiFi.softAPgetStationNum()>1){Serial.println(F("Admin window requires at most one connected station"));return;}
 installStart=millis();token=String(ESP.random(),HEX)+String(ESP.random(),HEX)+String(ESP.random(),HEX)+String(ESP.random(),HEX);
 Serial.print(F("Install token (60 seconds): "));Serial.println(token);
}
static bool authorized(){return WiFi.softAPgetStationNum()<=1&&token.length()&&millis()-installStart<60000&&server.header("X-Nexus-Token")==token;}
static unsigned packageCount(){
 unsigned count=0;Dir d=LittleFS.openDir("/apps");while(d.next()){String n=d.fileName();if(n.endsWith(".nex"))++count;else if(n.endsWith(".nex.bak")){String p="/apps/"+n.substring(n.lastIndexOf('/')+1,n.length()-4);if(!LittleFS.exists(p))++count;}}return count;
}
static void setupPackages(){
 if(fsReady){
  LittleFS.remove("/incoming.tmp");
  // Recover staged uninstalls using the same state machine exercised on host.
  struct RemovalRecoveryFs {
   bool exists(const char* path){return LittleFS.exists(path);}
   bool rename(const char* from,const char* to){return LittleFS.rename(from,to);}
  } removalFs;
  Dir removals=LittleFS.openDir("/apps");
  while(removals.next()){
   String n=removals.fileName();n="/apps/"+n.substring(n.lastIndexOf('/')+1);
   if(!n.endsWith(".nex.del"))continue;
   String p=n.substring(0,n.length()-4);
   PackageRemovalRecoveryResult result=recoverPackageRemoval(removalFs,p.c_str(),n.c_str());
   if(result==PackageRemovalRecoveryFailed)Serial.println(F("Package removal recovery failed; preserving .del"));
   else if(result==PackageRemovalRecoveryAmbiguous)Serial.println(F("Package removal recovery ambiguous; preserving .del"));
  }
  // Complete interrupted rollback using the same state machine as host tests.
  struct RecoveryFs {
   bool exists(const char* path){return LittleFS.exists(path);}
   bool rename(const char* from,const char* to){return LittleFS.rename(from,to);}
  } recoveryFs;
  Dir swaps=LittleFS.openDir("/apps");
  while(swaps.next()){
   String n=swaps.fileName();n="/apps/"+n.substring(n.lastIndexOf('/')+1);
   if(!n.endsWith(".nex.swap"))continue;
   String p=n.substring(0,n.length()-5),b=p+".bak";
   PackageRecoveryResult result=recoverPackageRollback(recoveryFs,p.c_str(),b.c_str(),n.c_str());
   if(result==PackageRecoveryAmbiguous)
    Serial.println(F("Package rollback recovery ambiguous; preserving .swap"));
   else if(result==PackageRecoveryFailed)
    Serial.println(F("Package rollback recovery failed; retry after filesystem check"));
  }
  Dir d=LittleFS.openDir("/apps");
  while(d.next()){
   String n=d.fileName();n="/apps/"+n.substring(n.lastIndexOf('/')+1);
   if(n.endsWith(".nex.bak")){
    String p=n.substring(0,n.length()-4);
    if(!LittleFS.exists(p))LittleFS.rename(n,p);
   }
  }
 }
 server.on("/remove",HTTP_POST,[](){
 String id=server.arg("id");if(!fsReady||!authorized()||!validId(id)){server.send(403,"text/plain","Rejected");return;}
 String p="/apps/"+id+".nex",b=p+".bak",s=p+".swap",d=p+".del";
 if(LittleFS.exists(s)||LittleFS.exists(d)){server.send(409,"text/plain","Package recovery pending; reboot and inspect before removal");return;}
 bool staged=false;
 if(LittleFS.exists(p)){staged=LittleFS.rename(p,d);}
 else if(LittleFS.exists(b)){staged=LittleFS.rename(b,d);}
 else {server.send(404,"text/plain","Not installed");return;}
 if(!staged){server.send(500,"text/plain","Removal staging failed; package retained");return;}
 if(LittleFS.exists(b)&&!LittleFS.remove(b)){
  bool restored=LittleFS.rename(d,p);
  server.send(500,"text/plain",restored?"Removal failed; package restored":"Removal recovery pending; reboot");return;
 }
 if(!LittleFS.remove(d)){server.send(500,"text/plain","Removal staged; recovery pending");return;}
 token="";server.send(200,"text/plain","Removed");
 });
 server.on("/rollback",HTTP_POST,[](){
 String id=server.arg("id");if(!fsReady||!authorized()||!validId(id)){server.send(403,"text/plain","Rejected");return;}
 String p="/apps/"+id+".nex",b=p+".bak",s=p+".swap";
 if(!LittleFS.exists(b)){server.send(404,"text/plain","No backup");return;}
 // A leftover marker means startup recovery could not finish. Never erase it:
 // it may be the only copy of the package being rotated after a power loss.
 if(LittleFS.exists(s)){server.send(409,"text/plain","Rollback recovery pending; reboot and retry");return;}
 bool movedCurrent=!LittleFS.exists(p)||LittleFS.rename(p,s);
 if(!movedCurrent){server.send(500,"text/plain","Rollback staging failed");return;}
 if(!LittleFS.rename(b,p)){
  if(LittleFS.exists(s))LittleFS.rename(s,p);
  server.send(500,"text/plain","Rollback failed; previous package retained");return;
 }
 bool keptCurrent=!LittleFS.exists(s)||LittleFS.rename(s,b);
 if(!keptCurrent){server.send(500,"text/plain","Rollback restored; recovery will finish backup rotation");return;}
 token="";server.send(200,"text/plain","Restored; previous version retained as backup");
 });
 server.collectHeaders("X-Nexus-Token");
 server.on("/apps",HTTP_GET,[](){
 if(!fsReady){server.send(503,"text/plain","Filesystem unavailable");return;}
 String html=F("<!doctype html><meta name=viewport content='width=device-width'><h1>NEXUS apps</h1>");
 Dir d=LittleFS.openDir("/apps");unsigned count=0;
 while(d.next()&&count<32){String n=d.fileName();if(n.endsWith(".nex")){n=n.substring(n.lastIndexOf('/')+1,n.length()-4);if(validId(n)){html+="<p><a href='/app?id="+n+"'>"+n+"</a></p>";++count;}}}
 html+=F(R"HTML(<hr><h2>Install or update</h2><p>Request a token from the host serial console.</p><form id="form"><input id="appId" required pattern="[a-z0-9-]{1,20}" placeholder="App ID"><input id="secret" type="password" required placeholder="Token"><input id="pkg" type="file" accept=".nex" required><button>Install / update</button></form><p id="result"></p><script>document.getElementById('form').onsubmit=async e=>{e.preventDefault();const f=document.getElementById('pkg').files[0],out=document.getElementById('result');if(!f||f.size>32768){out.textContent='Maximum 32 KiB';return}const d=new FormData();d.append('file',f);try{const r=await fetch('/install?id='+encodeURIComponent(document.getElementById('appId').value),{method:'POST',headers:{'X-Nexus-Token':document.getElementById('secret').value},body:d});out.textContent=await r.text();if(r.ok)location.reload()}catch(e){out.textContent='Connection failed'}}</script>)HTML");
 server.sendHeader("Cache-Control","no-store");server.send(200,"text/html",html);
 });
 server.on("/app",HTTP_GET,[](){
 String id=server.arg("id");if(!fsReady||!validId(id)){server.send(400,"text/plain","Invalid app");return;}
 String path="/apps/"+id+".nex";if(!LittleFS.exists(path)&&LittleFS.exists(path+".bak"))path+=".bak";File f=LittleFS.open(path,"r");if(!f){server.send(404,"text/plain","Not installed");return;}
 server.sendHeader("Content-Security-Policy","sandbox allow-scripts; default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data:; form-action 'none'; base-uri 'none'; object-src 'none'");
 server.sendHeader("Cache-Control","no-store");server.sendHeader("X-Content-Type-Options","nosniff");server.streamFile(f,"text/html");f.close();
 });
 server.on("/install",HTTP_POST,[](){
 if(complete){server.send(201,"text/plain","Installed");token="";}else server.send(400,"text/plain","Install rejected");complete=false;
 },[](){
 HTTPUpload& u=server.upload();
 if(u.status==UPLOAD_FILE_START){
 if(incoming)incoming.close();if(accepted&&fsReady)LittleFS.remove("/incoming.tmp");accepted=false;complete=false;received=0;
 String id=server.arg("id");if(!fsReady||!authorized()||!validId(id))return;
 FSInfo info;if(!LittleFS.info(info)||info.usedBytes>info.totalBytes||!nexusPackageUploadAllowed(info.totalBytes,info.usedBytes,NEXUS_MAX_PACKAGE_BYTES))return;
 target="/apps/"+id+".nex";if(!LittleFS.exists(target)&&packageCount()>=32)return;LittleFS.mkdir("/apps");LittleFS.remove("/incoming.tmp");
 incoming=LittleFS.open("/incoming.tmp","w");accepted=bool(incoming);
 }else if(u.status==UPLOAD_FILE_WRITE&&accepted){
 if(!authorized()||!nexusPackageChunkAllowed(received,u.currentSize)||incoming.write(u.buf,u.currentSize)!=u.currentSize){accepted=false;incoming.close();LittleFS.remove("/incoming.tmp");}else received+=u.currentSize;
 }else if(u.status==UPLOAD_FILE_END){
 if(incoming)incoming.close();
 if(accepted&&received&&u.totalSize==received&&authorized()){
 String backup=target+".bak";
 if(LittleFS.exists(target)){
 if(LittleFS.exists(backup)&&!LittleFS.remove(backup)){complete=false;}
 else if(LittleFS.rename(target,backup)){
 complete=LittleFS.rename("/incoming.tmp",target);
 if(!complete)LittleFS.rename(backup,target);
 }
 }else complete=LittleFS.rename("/incoming.tmp",target);
 }
 if(!complete)LittleFS.remove("/incoming.tmp");else token="";accepted=false;
 }else if(u.status==UPLOAD_FILE_ABORTED){if(incoming)incoming.close();if(accepted)LittleFS.remove("/incoming.tmp");accepted=false;complete=false;}
 });
}
