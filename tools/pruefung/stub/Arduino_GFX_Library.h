#pragma once
#include "Arduino.h"
#define GFX_NOT_DEFINED -1
enum{BEGIN_WRITE,WRITE_COMMAND_8,WRITE_BYTES,WRITE_C8_D16,WRITE_C8_D8,DELAY,END_WRITE};
struct Arduino_ESP32RGBPanel{template<class...A>Arduino_ESP32RGBPanel(A...){}};
struct Arduino_ST7701_RGBPanel{template<class...A>Arduino_ST7701_RGBPanel(A...){}void begin(int);void invertDisplay(bool);uint16_t*getFramebuffer();};
