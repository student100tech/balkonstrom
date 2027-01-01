#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <ctime>
#include <string>
#include <algorithm>
#include <functional>
using std::max; using std::min;
typedef int portMUX_TYPE; typedef void* SemaphoreHandle_t; typedef void* TaskHandle_t;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) (void)(x)
#define portEXIT_CRITICAL(x) (void)(x)
#define portMAX_DELAY 0xffffffffu
#define pdPASS 1
#define pdMS_TO_TICKS(x) (x)
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_8BIT 2
#define MALLOC_CAP_SPIRAM 4
int xSemaphoreTake(void*,uint32_t);int xSemaphoreGive(void*);void* xSemaphoreCreateMutex();int xTaskCreatePinnedToCore(void(*)(void*),const char*,int,void*,int,void**,int);void vTaskDelete(void*);void vTaskDelay(uint32_t);
void* ps_malloc(size_t);void* heap_caps_malloc(size_t,int);uint32_t millis();uint32_t micros();void delay(uint32_t);void delayMicroseconds(uint32_t);
void ledcSetup(int,int,int);void ledcAttachPin(int,int);void ledcWrite(int,uint32_t);void configTzTime(const char*,const char*,const char*,const char*);extern "C" int Cache_WriteBack_Addr(uint32_t,uint32_t);
struct String{std::string s;String(){}String(const char*c):s(c){}String&operator+=(char c){s+=c;return*this;}String&operator+=(const String&o){s+=o.s;return*this;}const char*c_str()const{return s.c_str();}unsigned length()const{return s.size();}bool reserve(unsigned){return true;}int indexOf(const char*c,int f=0)const{auto p=s.find(c,f);return p==s.npos?-1:(int)p;}int indexOf(char c,int f=0)const{auto p=s.find(c,f);return p==s.npos?-1:(int)p;}String substring(int a,int b)const{return s.substr(a,b-a).c_str();}void trim(){}long toInt()const{return atol(s.c_str());}char operator[](int i)const{return s[i];}};
struct Stream{virtual size_t write(uint8_t)=0;virtual size_t write(const uint8_t*b,size_t n){return n;}virtual int available()=0;virtual int read()=0;virtual int peek()=0;virtual void flush()=0;size_t readBytes(uint8_t*,size_t);};
struct Ser{void setRxBufferSize(int);void begin(int);int available();int read();void println(const char*);int printf(const char*,...)__attribute__((format(printf,2,3)));};extern Ser Serial;
struct Esp{void restart();};extern Esp ESP;
struct IPAddress{uint8_t a[4];IPAddress(){}IPAddress(int,int,int,int){}bool fromString(const char*);uint8_t operator[](int i)const{return a[i];}operator uint32_t()const{return 0;}String toString()const;bool operator!=(const IPAddress&)const;};
