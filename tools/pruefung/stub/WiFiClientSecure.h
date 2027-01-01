#pragma once
#include "WiFi.h"
struct WiFiClientSecure:WiFiClient{void setCACert(const char*);void setInsecure();void setHandshakeTimeout(unsigned long);};
