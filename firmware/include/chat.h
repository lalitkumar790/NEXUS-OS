#pragma once
struct ChatLine { char name[17]; char text[97]; };
static ChatLine chatLines[12];
static unsigned chatCount=0,chatNext=0;
static void addChat(const char* name,const char* msg){
 snprintf(chatLines[chatNext].name,17,"%s",name);
 snprintf(chatLines[chatNext].text,97,"%s",msg);
 chatNext=(chatNext+1)%12;if(chatCount<12)++chatCount;
}
static const char chatPage[] PROGMEM=R"HTML(<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1"><title>Ghost Chat</title><style>body{background:#101525;color:white;font:16px system-ui;padding:16px}input,button{font:inherit;padding:12px;max-width:90%}pre{white-space:pre-wrap;overflow-wrap:anywhere;background:#202a3a;padding:12px}</style><h1>Ghost Chat</h1><a href="/">Home</a><p>Shared public room. Nicknames are not verified.</p><pre id="log"></pre><form id="form"><input id="nick" maxlength="16" placeholder="Nickname" required><input id="msg" maxlength="96" placeholder="Message" required><button>Send</button></form><p id="status"></p><script>const log=document.getElementById('log'),statusEl=document.getElementById('status');async function refresh(){try{let r=await fetch('/chat/history',{cache:'no-store'});log.textContent=await r.text()}catch(e){statusEl.textContent='Disconnected'}}document.getElementById('form').onsubmit=async e=>{e.preventDefault();try{let r=await fetch('/message',{method:'POST',body:new URLSearchParams({name:document.getElementById('nick').value,text:document.getElementById('msg').value})});statusEl.textContent=await r.text();if(r.ok)document.getElementById('msg').value='';await refresh()}catch(e){statusEl.textContent='Disconnected'}};refresh();setInterval(refresh,2000)</script>)HTML";
static void setupChat(){
 server.on("/chat",HTTP_GET,[](){server.send_P(200,"text/html",chatPage);});
 server.on("/chat/history",HTTP_GET,[](){
 if(runtime.active!=Runtime::Chat){server.send(409,"text/plain","Chat not active");return;}
 String out;out.reserve(1400);
 for(unsigned i=0;i<chatCount;i++){auto &l=chatLines[(chatNext+12-chatCount+i)%12];out+=l.name;out+=": ";out+=l.text;out+='\n';}
 server.sendHeader("Cache-Control","no-store");server.send(200,"text/plain",out);
 });
}
