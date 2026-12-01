#pragma once
#ifdef NEXUS_SIGNED_OTA
#include <Updater.h>
#include <BearSSLHelpers.h>
#include "ota_public_key.h"
static BearSSL::PublicKey otaKey(NEXUS_OTA_PUBLIC_KEY);
static BearSSL::HashSHA256 otaHash;
static BearSSL::SigningVerifier otaVerifier(&otaKey);
static bool otaAccepted=false,otaComplete=false;
static size_t otaLimit=0,otaReceived=0;
static void setupOTA(){
 Update.installSignature(&otaHash,&otaVerifier);
 server.on("/firmware",HTTP_POST,[](){
 bool ok=otaComplete;otaComplete=false;
 server.send(ok?200:400,"text/plain",ok?"Verified update; reboot locally":"Update rejected");
 },[](){
 auto &u=server.upload();
 if(u.status==UPLOAD_FILE_START){
 if(otaAccepted)Update.end(false);
 otaComplete=false;otaReceived=0;otaLimit=0;otaAccepted=authorized();
 if(otaAccepted){token="";const uint32_t space=ESP.getFreeSketchSpace();otaLimit=space>0x1000?(space-0x1000)&0xFFFFF000:0;otaAccepted=otaLimit&&Update.begin(otaLimit,U_FLASH);}
 }else if(u.status==UPLOAD_FILE_WRITE&&otaAccepted){
 if(WiFi.softAPgetStationNum()>1||u.currentSize>=otaLimit-otaReceived){Update.end(false);otaAccepted=false;}
 else if(Update.write(u.buf,u.currentSize)!=u.currentSize){Update.end(false);otaAccepted=false;}
 else otaReceived+=u.currentSize;
 }else if(u.status==UPLOAD_FILE_END&&otaAccepted){
 if(otaReceived&&u.totalSize==otaReceived&&WiFi.softAPgetStationNum()<=1)otaComplete=Update.end(true);else Update.end(false);
 otaAccepted=false;
 }else if(u.status==UPLOAD_FILE_ABORTED){if(otaAccepted)Update.end(false);otaAccepted=false;otaComplete=false;}
 });
}
#else
static void setupOTA(){}
#endif
