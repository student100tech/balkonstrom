#pragma once
#include "Arduino.h"
struct File{File openNextFile();const char*name();size_t size();void close();size_t read(uint8_t*,size_t);size_t write(const uint8_t*,size_t);bool isDirectory();operator bool()const;};
struct LF{File open(const char*,const char* ="r");bool remove(const char*);bool rmdir(const char*);bool rename(const char*,const char*);size_t usedBytes();size_t totalBytes();bool format();bool begin(bool,const char*,int,const char*);};extern LF LittleFS;
