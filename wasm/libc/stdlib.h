#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
int atoi(const char*); long atol(const char*); double atof(const char*); double strtod(const char*,char**); long strtol(const char*,char**,int); float strtof(const char*,char**);
static inline int abs(int x){return x<0?-x:x;} static inline long labs(long x){return x<0?-x:x;}
#ifdef __cplusplus
}
#endif
