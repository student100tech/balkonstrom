#pragma once
#include "Arduino.h"
enum{WL_CONNECTED=3,WIFI_AUTH_OPEN=0,WIFI_STA=1};
struct WF{int status();void setAutoReconnect(bool);void disconnect(bool,bool);int scanNetworks(bool,bool);void scanDelete();String SSID(int);int RSSI(int);int RSSI();int encryptionType(int);void begin(const char*,const char*);IPAddress localIP();uint8_t*macAddress(uint8_t*);void mode(int);void persistent(bool);void setHostname(const char*);};extern WF WiFi;
struct WiFiClient:Stream{size_t write(uint8_t)override;size_t write(const uint8_t*,size_t)override;int available()override;int read()override;int read(uint8_t*,size_t);int peek()override;void flush()override;int connect(IPAddress,uint16_t,int);bool connected();void stop();void setNoDelay(bool);operator bool();};
struct WiFiServer{WiFiServer(int);void begin();void end();void setNoDelay(bool);WiFiClient available();};
