#pragma once
#include "WiFi.h"
struct MD{bool begin(const char*);bool addService(const char*,const char*,uint16_t);bool addServiceTxt(char*,char*,char*,char*);bool addServiceTxt(const char*,const char*,const char*,const char*);int queryService(const char*,const char*);String hostname(int);IPAddress IP(int);IPAddress queryHost(const char*,int);};extern MD MDNS;
