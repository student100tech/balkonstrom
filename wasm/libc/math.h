// Kleine math.h fuer den Monitor-Code im Browser (wasm32, ohne libc).
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
#define NAN __builtin_nanf("")
#define INFINITY __builtin_inff()
#define M_PI 3.14159265358979323846
#define isnan(x) __builtin_isnan(x)
#define isfinite(x) __builtin_isfinite(x)
static inline float fabsf(float x){return __builtin_fabsf(x);}
static inline double fabs(double x){return __builtin_fabs(x);}
static inline float sqrtf(float x){return __builtin_sqrtf(x);}
static inline double sqrt(double x){return __builtin_sqrt(x);}
static inline float floorf(float x){return __builtin_floorf(x);}
static inline float ceilf(float x){return __builtin_ceilf(x);}
static inline double floor(double x){return __builtin_floor(x);}
static inline double ceil(double x){return __builtin_ceil(x);}
static inline float fminf(float a,float b){return a!=a?b:(b!=b?a:(a<b?a:b));}
static inline float fmaxf(float a,float b){return a!=a?b:(b!=b?a:(a>b?a:b));}
static inline float truncf(float x){return __builtin_truncf(x);}
static inline float roundf(float x){return x<0?-__builtin_floorf(-x+0.5f):__builtin_floorf(x+0.5f);}
static inline long lroundf(float x){return (long)roundf(x);}
static inline double round(double x){return x<0?-__builtin_floor(-x+0.5):__builtin_floor(x+0.5);}
static inline long lround(double x){return (long)round(x);}
static inline float hypotf(float a,float b){return __builtin_sqrtf(a*a+b*b);}
static inline float fmodf(float a,float b){return a-b*__builtin_truncf(a/b);}
float sinf(float); float cosf(float); float atan2f(float,float); float powf(float,float);
float expf(float); float logf(float);
double sin(double); double cos(double); double atan2(double,double); double pow(double,double);
#ifdef __cplusplus
}
#endif
