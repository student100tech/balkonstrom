#pragma once
#include <stddef.h>
#include <stdarg.h>
#ifdef __cplusplus
extern "C" {
#endif
int snprintf(char*,size_t,const char*,...); int vsnprintf(char*,size_t,const char*,va_list); int sprintf(char*,const char*,...);
#ifdef __cplusplus
}
#endif
