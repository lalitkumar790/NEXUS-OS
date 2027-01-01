#include <Arduino.h>
#include "runtime.h"
#include "settings.h"
#include "ap_credential.h"
#include "events.h"
#include "scheduler.h"
Scheduler scheduler;
EventQueue events;
#include "keypad.h"
NexusKeypad keypad;
bool keypadReady=false;
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include "settings_littlefs.h"
NexusLittleFsSettingsBackend settingsBackend(LittleFS);
NexusSettingsStore<NexusLittleFsSettingsBackend> settingsStore(settingsBackend);
#include <Wire.h>
#include <Adafruit_SSD1306.h>
ESP8266WebServer server(80);
DNSServer dns;
Adafruit_SSD1306 oled(128,64,&Wire,-1);
bool screen=false;
Runtime runtime;
NexusSettings settings = nexusDefaultSettings();
bool settingsFallback = false;
bool fsReady=false;
String apPassword;
unsigned long lastMessage=0;
#include "packages.h"
#include "ota.h"
#include "chat.h"
#include "compose.h"
Composer composer;
bool composing=false;
unsigned historyOffset=0;
uint32_t lastActivity=0;
bool displayAwake=true;
void activity(){lastActivity=millis();if(screen&&!displayAwake){oled.ssd1306_command(SSD1306_DISPLAYON);displayAwake=true;}}
void powerTick(){if(screen&&displayAwake&&millis()-lastActivity>=settings.screenIdleMs){oled.ssd1306_command(SSD1306_DISPLAYOFF);displayAwake=false;}}
const char portal[] PROGMEM = R"HTML(<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1"><title>NEXUS</title><style>body{background:#101525;color:#eee;font:18px system-ui;padding:24px}input,button{padding:12px;max-width:90%}</style><h1>NEXUS</h1><a href='/chat'>Ghost Chat</a> | <a href='/apps'>Installed apps</a><p>Host selects app using serial keys 1/2/3/D during development.</p><a href="/api/status">Device status</a> | <a href="/api/diagnostics">Diagnostics</a><form action="/api/vote" method="post"><button name="choice" value="0">Chai</button><button name="choice" value="1">Coffee</button></form><p>Offline local room. Messages are not private.</p><form action="/message" method="post"><input name="text" maxlength="96" required placeholder="Say something"><button>Send to host</button></form>)HTML";
void render(){
 if(!screen||!displayAwake)return;
 oled.clearDisplay();oled.setCursor(0,0);oled.println(F("NEXUS OS 0.7"));
 oled.print(F("Guests: "));oled.println(WiFi.softAPgetStationNum());
 switch(runtime.active){case Runtime::Home:oled.println(F("1 Chat  2 Poll"));oled.println(F("3 Matrix"));break;case Runtime::Chat:if(composing){oled.println(F("Compose #send *exit"));oled.println(composer.text+(composer.len>63?composer.len-63:0));}
 else {oled.println(F("Chat A/B C:reply"));if(chatCount){unsigned offset=historyOffset<chatCount?historyOffset:chatCount-1;auto &line=chatLines[(chatNext+11-offset)%12];oled.println(line.name);oled.println(line.text);}else oled.println(F("No messages"));}break;case Runtime::Poll:oled.printf("Chai %u Coffee %u\n",runtime.votes[0],runtime.votes[1]);break;case Runtime::Matrix:oled.printf("Matrix color %u\n",runtime.color);break;}oled.display();
}
void handleKey(char k){
 activity();
 if(runtime.active==Runtime::Chat){
 if(composing){
 if(k=='#'){if(composer.len){addChat("Host",composer.text);composer.clear();composing=false;historyOffset=0;}}
 else if(k=='*'){composer.clear();composing=false;}
 else if(k=='D')composer.erase();
 else if(k=='C')composer.commit();
 else composer.key(k,millis());
 }else if(k=='C'){composer.clear();composing=true;}
 else if(k=='A'){if(historyOffset+1<chatCount)++historyOffset;}
 else if(k=='B'){if(historyOffset)--historyOffset;}
 else {runtime.key(k);historyOffset=0;}
 }else runtime.key(k);
 render();
}
void appExit(Runtime::App old,Runtime::App){if(old==Runtime::Chat){composer.clear();composing=false;historyOffset=0;}}
void setup(){
 settings=nexusValidatedSettings(settings,settingsFallback);
 runtime.setLifecycle(appExit,nullptr);
 Serial.begin(115200);Wire.begin(4,5);keypadReady=keypad.begin();
 screen=oled.begin(SSD1306_SWITCHCAPVCC,0x3C);
 if(screen){oled.setTextSize(1);oled.setTextColor(SSD1306_WHITE);}
 LittleFSConfig cfg;cfg.setAutoFormat(false);LittleFS.setConfig(cfg);fsReady=LittleFS.begin();
 if(fsReady){NexusSettingsRecord stored={};if(settingsStore.load(stored)){settings=stored.settings;settingsFallback=false;}else{settings=nexusDefaultSettings();settingsFallback=true;}}
 WiFi.mode(WIFI_AP);
 if(fsReady){File p=LittleFS.open("/wifi.key","r");if(p){if(p.size()==NEXUS_AP_CREDENTIAL_LENGTH)apPassword=p.readString();p.close();}}
 if(!nexusApCredentialValid(apPassword.c_str(),apPassword.length())){apPassword="";const char* hex="0123456789abcdef";for(unsigned i=0;i<NEXUS_AP_CREDENTIAL_LENGTH;++i)apPassword+=hex[ESP.random()&15];if(fsReady){File p=LittleFS.open("/wifi.key","w");if(p){p.print(apPassword);p.close();}}}
 // Never disclose the AP credential through serial logs. Provisioning must use a separate trusted channel.
 if(!WiFi.softAP("NEXUS",apPassword.c_str(),1,false,settings.maxGuests)){Serial.println(F("Protected AP startup failed"));return;}
 dns.start(53,"*",WiFi.softAPIP());
 auto home=[](){server.send_P(200,"text/html",portal);};
 server.on("/",HTTP_GET,home);
 server.on("/message",HTTP_POST,[]{
  String msg=server.arg("text");msg.trim();
  if(!msg.length()||msg.length()>96){server.send(400,"text/plain","Invalid message");return;}
  if(lastMessage && millis()-lastMessage<settings.messageCooldownMs){server.send(429,"text/plain","Try again shortly");return;}
  if(!runtime.message(msg.c_str())){server.send(409,"text/plain","Chat not active");return;}String name=server.arg("name");name.trim();if(!name.length())name="Guest";name=name.substring(0,16);name.replace("\n"," ");name.replace("\r"," ");msg.replace("\n"," ");msg.replace("\r"," ");addChat(name.c_str(),msg.c_str());lastMessage=millis();render();server.send(200,"text/plain","Delivered to room");
 });
 server.on("/api/sdk",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");server.send(200,"application/json","{\"version\":1,\"package_format\":\"html-nex\",\"execution\":\"sandboxed-browser\",\"hardware_access\":false,\"network_access\":false,\"max_package_bytes\":32768}");});
 server.on("/api/diagnostics",HTTP_GET,[]{
  char out[480];snprintf(out,sizeof(out),"{\"uptime_ms\":%lu,\"heap_bytes\":%u,\"flash_bytes\":%u,\"sketch_bytes\":%u,\"free_sketch_bytes\":%u,\"oled\":%s,\"keypad\":%s,\"keypad_online\":%s,\"keypad_scan_errors\":%lu,\"filesystem\":%s,\"guests\":%u,\"queued_events\":%u,\"dropped_events\":%lu,\"tasks\":%u,\"settings_fallback\":%s}",(unsigned long)millis(),unsigned(ESP.getFreeHeap()),unsigned(ESP.getFlashChipRealSize()),unsigned(ESP.getSketchSize()),unsigned(ESP.getFreeSketchSpace()),screen?"true":"false",keypadReady?"true":"false",keypad.online()?"true":"false",(unsigned long)keypad.scanErrors(),fsReady?"true":"false",unsigned(WiFi.softAPgetStationNum()),unsigned(events.size()),(unsigned long)events.lost(),unsigned(scheduler.size()),settingsFallback?"true":"false");
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",out);
 });
 server.on("/api/status",HTTP_GET,[]{
  char out[180];snprintf(out,sizeof(out),"{\"version\":\"0.7\",\"active\":%u,\"guests\":%u,\"heap\":%u,\"fs\":%s,\"votes\":[%u,%u],\"color\":%u}",unsigned(runtime.active),unsigned(WiFi.softAPgetStationNum()),unsigned(ESP.getFreeHeap()),fsReady?"true":"false",unsigned(runtime.votes[0]),unsigned(runtime.votes[1]),unsigned(runtime.color));
  server.send(200,"application/json",out);
 });
 server.on("/api/vote",HTTP_POST,[]{String v=server.arg("choice");if((v!="0"&&v!="1")||!runtime.vote(v=="1"?1:0)){server.send(400,"text/plain","Invalid vote or poll inactive");return;}server.send(200,"text/plain","OK");});
 server.onNotFound([](){if(server.method()==HTTP_GET){server.sendHeader("Location","http://192.168.4.1/");server.send(302);}else server.send(404,"text/plain","Not found");});
 setupChat();setupPackages();setupOTA();server.begin();scheduler.add(render,1000,millis());scheduler.add(powerTick,1000,millis());activity();render();
}
void loop(){char k=keypad.poll(millis());if(k)events.push({Event::Key,uint8_t(k)});if(Serial.available()){char k=char(Serial.read());if(k=='I')openInstall();else if(k=='X'){token="";Serial.println(F("Admin window closed"));}else if(k=='P'){if(nexusApCredentialValid(apPassword.c_str(),apPassword.length())){Serial.println(F("NEXUS AP credential (explicit local USB request):"));Serial.println(apPassword);}else Serial.println(F("AP credential unavailable or invalid"));}else events.push({Event::Key,uint8_t(k)});}Event e;for(unsigned i=0;i<4&&events.pop(e);++i){if(e.kind==Event::Key)handleKey(char(e.value));}dns.processNextRequest();server.handleClient();scheduler.run(millis());yield();}
