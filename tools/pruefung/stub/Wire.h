#pragma once
#include "Arduino.h"
struct TW{void begin(int,int,int);void beginTransmission(int);int endTransmission();int requestFrom(int,int);int read();void write(int);};extern TW Wire;
