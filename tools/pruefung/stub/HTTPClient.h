#pragma once
#include "WiFi.h"
enum{HTTPC_STRICT_FOLLOW_REDIRECTS};
struct HTTPClient{int getSize();int writeToStream(Stream*);void setConnectTimeout(int);void setTimeout(int);bool begin(String);bool begin(WiFiClient&,String);int POST(uint8_t*,size_t){return 200;} int GET();void end();void setUserAgent(const char*);void addHeader(const char*,const char*);String getString();void setFollowRedirects(int);WiFiClient*getStreamPtr();};
