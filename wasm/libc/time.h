#pragma once
#ifdef __cplusplus
extern "C" {
#endif
typedef long long time_t;
struct tm { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; };
struct tm *localtime_r(const time_t*, struct tm*);
struct tm *gmtime_r(const time_t*, struct tm*);
extern int wasm_tz_min;   // Abstand zu UTC in Minuten, setzt die App
#ifdef __cplusplus
}
#endif
