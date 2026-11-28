#pragma once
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
 installStart=millis();token=String(ESP.random(),HEX)+String(ESP.random(),HEX);
 Serial.print(F("Install token (60 seconds): "));Serial.println(token);
}
static bool authorized(){return token.length()&&millis()-installStart<60000&&server.header("X-Nexus-Token")==token;}
static void setupPackages(){
 static const char* headers[]={"X-Nexus-Token"};server.collectHeaders(headers,1);
 server.on("/apps",HTTP_GET,[](){
 if(!fsReady){server.send(503,"text/plain","Filesystem unavailable");return;}
 String html=F("<!doctype html><meta name=viewport content='width=device-width'><h1>NEXUS apps</h1>");
 Dir d=LittleFS.openDir("/apps");unsigned count=0;
 while(d.next()&&count<32){String n=d.fileName();if(n.endsWith(".nex")){n=n.substring(n.lastIndexOf('/')+1,n.length()-4);if(validId(n)){html+="<p><a href='/app?id="+n+"'>"+n+"</a></p>";++count;}}}
 server.send(200,"text/html",html);
 });
 server.on("/app",HTTP_GET,[](){
 String id=server.arg("id");if(!fsReady||!validId(id)){server.send(400,"text/plain","Invalid app");return;}
 File f=LittleFS.open("/apps/"+id+".nex","r");if(!f){server.send(404,"text/plain","Not installed");return;}
 server.sendHeader("Content-Security-Policy","sandbox allow-scripts; default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data:");
 server.sendHeader("X-Content-Type-Options","nosniff");server.streamFile(f,"text/html");f.close();
 });
 server.on("/install",HTTP_POST,[](){
 if(complete){server.send(201,"text/plain","Installed");token="";}else server.send(400,"text/plain","Install rejected");complete=false;
 },[](){
 HTTPUpload& u=server.upload();
 if(u.status==UPLOAD_FILE_START){
 if(incoming)incoming.close();accepted=false;complete=false;received=0;
 String id=server.arg("id");if(!fsReady||!authorized()||!validId(id))return;
 target="/apps/"+id+".nex";LittleFS.mkdir("/apps");LittleFS.remove("/incoming.tmp");
 incoming=LittleFS.open("/incoming.tmp","w");accepted=bool(incoming);
 }else if(u.status==UPLOAD_FILE_WRITE&&accepted){
 if(received+u.currentSize>32768||incoming.write(u.buf,u.currentSize)!=u.currentSize){accepted=false;incoming.close();LittleFS.remove("/incoming.tmp");}else received+=u.currentSize;
 }else if(u.status==UPLOAD_FILE_END){
 if(incoming)incoming.close();
 if(accepted&&received&&authorized()&&!LittleFS.exists(target))complete=LittleFS.rename("/incoming.tmp",target);
 if(!complete&&accepted)LittleFS.remove("/incoming.tmp");accepted=false;
 }else if(u.status==UPLOAD_FILE_ABORTED){if(incoming)incoming.close();if(accepted)LittleFS.remove("/incoming.tmp");accepted=false;complete=false;}
 });
}
