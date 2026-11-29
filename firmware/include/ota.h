#pragma once
#ifdef NEXUS_SIGNED_OTA
#include <Updater.h>
#include <BearSSLHelpers.h>
#include "ota_public_key.h"
static BearSSL::PublicKey otaKey(NEXUS_OTA_PUBLIC_KEY);
static BearSSL::HashSHA256 otaHash;
static BearSSL::SigningVerifier otaVerifier(&otaKey);
static bool otaAccepted=false,otaComplete=false;
static void setupOTA(){
 Update.installSignature(&otaHash,&otaVerifier);
 server.on("/firmware",HTTP_POST,[](){
 bool ok=otaComplete;otaComplete=false;
 server.send(ok?200:400,"text/plain",ok?"Verified update; reboot locally":"Update rejected");
 },[](){
 auto &u=server.upload();
 if(u.status==UPLOAD_FILE_START){
 otaComplete=false;otaAccepted=authorized();
 if(otaAccepted){token="";const uint32_t space=ESP.getFreeSketchSpace();otaAccepted=space>0x1000&&Update.begin((space-0x1000)&0xFFFFF000,U_FLASH);}
 }else if(u.status==UPLOAD_FILE_WRITE&&otaAccepted){
 if(Update.write(u.buf,u.currentSize)!=u.currentSize){Update.end(false);otaAccepted=false;}
 }else if(u.status==UPLOAD_FILE_END&&otaAccepted){
 otaComplete=Update.end(true);otaAccepted=false;
 }else if(u.status==UPLOAD_FILE_ABORTED){if(otaAccepted)Update.end(false);otaAccepted=false;otaComplete=false;}
 });
}
#else
static void setupOTA(){}
#endif
