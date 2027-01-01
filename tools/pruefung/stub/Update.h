#pragma once
#define U_FLASH 0
struct UP{bool begin(int,int);size_t write(uint8_t*,size_t);bool end(bool);void abort();};extern UP Update;
