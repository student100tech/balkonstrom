#pragma once
#include "Arduino.h"
struct Preferences{bool begin(const char*,bool);void end();size_t getString(const char*,char*,size_t);bool isKey(const char*);size_t getBytesLength(const char*);size_t getBytes(const char*,void*,size_t);int getInt(const char*,int);uint8_t getUChar(const char*,uint8_t);bool getBool(const char*,bool);void putString(const char*,const char*);void putBytes(const char*,const void*,size_t);void putInt(const char*,int);void putUChar(const char*,uint8_t);void putBool(const char*,bool);void remove(const char*);void clear();};
