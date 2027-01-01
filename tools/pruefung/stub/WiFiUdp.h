#pragma once
#include "WiFi.h"
struct WiFiUDP{uint8_t begin(uint16_t);int parsePacket();int read(uint8_t*,size_t);IPAddress remoteIP();void stop();};
