// Das Wenige an C-Bibliothek, das der Monitor-Code braucht – fuer wasm32 ohne libc.
#include <stddef.h>
#include <stdarg.h>
#include <stdint.h>
#include "string.h"
#include "stdlib.h"
#include "stdio.h"
#include "math.h"
#include "time.h"

size_t strlen(const char*s){size_t n=0;while(s[n])n++;return n;}
int strcmp(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return (unsigned char)*a-(unsigned char)*b;}
int strncmp(const char*a,const char*b,size_t n){for(;n;n--,a++,b++){if(*a!=*b)return (unsigned char)*a-(unsigned char)*b;if(!*a)return 0;}return 0;}
char*strchr(const char*s,int c){for(;;s++){if(*s==(char)c)return (char*)s;if(!*s)return 0;}}
char*strstr(const char*h,const char*n){size_t l=strlen(n);if(!l)return (char*)h;for(;*h;h++)if(!strncmp(h,n,l))return (char*)h;return 0;}
char*strcpy(char*d,const char*s){char*r=d;while((*d++=*s++)) {}return r;}
char*strncpy(char*d,const char*s,size_t n){size_t i=0;for(;i<n&&s[i];i++)d[i]=s[i];for(;i<n;i++)d[i]=0;return d;}
void*memcpy(void*d,const void*s,size_t n){unsigned char*a=d;const unsigned char*b=s;while(n--)*a++=*b++;return d;}
void*memmove(void*d,const void*s,size_t n){unsigned char*a=d;const unsigned char*b=s;if(a<b){while(n--)*a++=*b++;}else{a+=n;b+=n;while(n--)*--a=*--b;}return d;}
void*memset(void*d,int c,size_t n){unsigned char*a=d;while(n--)*a++=(unsigned char)c;return d;}
int memcmp(const void*x,const void*y,size_t n){const unsigned char*a=x,*b=y;for(;n;n--,a++,b++)if(*a!=*b)return *a-*b;return 0;}
long strtol(const char*s,char**e,int base){(void)base;while(*s==' ')s++;int neg=0;if(*s=='-'||*s=='+'){neg=*s=='-';s++;}long v=0;while(*s>='0'&&*s<='9')v=v*10+(*s++-'0');if(e)*e=(char*)s;return neg?-v:v;}
int atoi(const char*s){return (int)strtol(s,0,10);} long atol(const char*s){return strtol(s,0,10);}
double strtod(const char*s,char**e){while(*s==' ')s++;int neg=0;if(*s=='-'||*s=='+'){neg=*s=='-';s++;}double v=0;while(*s>='0'&&*s<='9')v=v*10+(*s++-'0');
  if(*s=='.'){s++;double f=0.1;while(*s>='0'&&*s<='9'){v+=(*s++-'0')*f;f*=0.1;}}
  if(*s=='e'||*s=='E'){s++;int en=0;if(*s=='-'||*s=='+'){en=*s=='-';s++;}int x=0;while(*s>='0'&&*s<='9')x=x*10+(*s++-'0');while(x--)v=en?v/10:v*10;}
  if(e)*e=(char*)s;return neg?-v:v;}
double atof(const char*s){return strtod(s,0);}

// snprintf: %d %i %u %ld %s %c %x %%, mit Breite, '0' und '-'
int vsnprintf(char*out,size_t cap,const char*f,va_list ap){
  size_t n=0;
  #define PUT(ch) do{ if(n+1<cap) out[n]=(ch); n++; }while(0)
  for(;*f;f++){
    if(*f!='%'){PUT(*f);continue;}
    f++; int zero=0,left=0,w=0,lng=0;
    for(;;f++){ if(*f=='0')zero=1; else if(*f=='-')left=1; else break; }
    while(*f>='0'&&*f<='9') w=w*10+(*f++-'0');
    int prec=-1; if(*f=='.'){f++; prec=0; if(*f=='*'){prec=va_arg(ap,int); f++;} else while(*f>='0'&&*f<='9') prec=prec*10+(*f++-'0');}
    while(*f=='l'||*f=='h'||*f=='z'){ if(*f=='l')lng++; f++; }
    char buf[32]; const char*s=buf; int len=0;
    switch(*f){
      case 'd': case 'i': { long long v = lng>=2 ? va_arg(ap,long long) : lng ? va_arg(ap,long) : va_arg(ap,int);
        int neg=v<0; unsigned long long u=neg?-(unsigned long long)v:(unsigned long long)v; char t[24]; int k=0;
        do{t[k++]='0'+u%10;u/=10;}while(u); if(neg)t[k++]='-'; for(int i=0;i<k;i++)buf[i]=t[k-1-i]; len=k;
        if(neg&&zero&&w>len){ /* -0005 */ PUT('-'); w--; for(int i=1;i<len;i++)buf[i-1]=buf[i]; len--; }
        break; }
      case 'u': case 'x': { unsigned long long u = lng>=2 ? va_arg(ap,unsigned long long) : lng ? va_arg(ap,unsigned long) : va_arg(ap,unsigned);
        int b=*f=='x'?16:10; char t[24]; int k=0; do{int d=u%b;t[k++]=d<10?'0'+d:'a'+d-10;u/=b;}while(u);
        for(int i=0;i<k;i++)buf[i]=t[k-1-i]; len=k; break; }
      case 'f': { double v=va_arg(ap,double); if(prec<0)prec=6; if(prec>9)prec=9; int neg=v<0; if(neg)v=-v;
        double m=1; for(int i=0;i<prec;i++)m*=10; unsigned long long q=(unsigned long long)(v*m+0.5);
        unsigned long long ip=q/(unsigned long long)m, fp=q%(unsigned long long)m; char t[24]; int k=0;
        do{t[k++]='0'+ip%10;ip/=10;}while(ip); if(neg)t[k++]='-'; for(int i=0;i<k;i++)buf[i]=t[k-1-i]; len=k;
        if(prec){ buf[len++]='.'; for(int i=prec-1;i>=0;i--){ buf[len+i]='0'+fp%10; fp/=10; } len+=prec; }
        break; }
      case 's': s=va_arg(ap,const char*); if(!s)s="(null)"; len=0; while((prec<0||len<prec)&&s[len])len++; break;   // %.*s: höchstens prec Zeichen (Zeilenumbruch)
      case 'c': buf[0]=(char)va_arg(ap,int); len=1; break;
      case '%': buf[0]='%'; len=1; break;
      default: buf[0]='?'; len=1; break;
    }
    int pad=w>len?w-len:0;
    if(!left) while(pad--) PUT(zero&&*f!='s'?'0':' ');
    for(int i=0;i<len;i++) PUT(s[i]);
    if(left) while(pad-->0) PUT(' ');
  }
  if(cap) out[n<cap?n:cap-1]=0;
  #undef PUT
  return (int)n;
}
int snprintf(char*o,size_t c,const char*f,...){va_list ap;va_start(ap,f);int r=vsnprintf(o,c,f,ap);va_end(ap);return r;}
int sprintf(char*o,const char*f,...){va_list ap;va_start(ap,f);int r=vsnprintf(o,4096,f,ap);va_end(ap);return r;}

// Mathe – genau genug fuer Kreise, Boegen und die Sonnenbahn
static float redu(float x){ const float TP=6.28318530718f; x=fmodf(x,TP); if(x>3.14159265f)x-=TP; if(x<-3.14159265f)x+=TP; return x; }
float sinf(float x){ x=redu(x); float s=1; if(x>1.5707963f){x=3.14159265f-x;} else if(x<-1.5707963f){x=-3.14159265f-x;}
  float x2=x*x; return x*(1-x2/6*(1-x2/20*(1-x2/42*(1-x2/72*(1-x2/110)))))*s; }
float cosf(float x){ return sinf(x+1.5707963268f); }
static float atanf_(float x){ int inv=0,neg=x<0; if(neg)x=-x; if(x>1){x=1/x;inv=1;}
  float r; if(x>0.2679491924f){ r=0.5235987756f+atanf_((x*1.7320508f-1)/(x+1.7320508f)); } else { float x2=x*x; r=x*(1-x2/3*(1-x2*3/5*(1-x2*5/7*(1-x2*7/9)))); }
  if(inv)r=1.5707963268f-r; return neg?-r:r; }
float atan2f(float y,float x){ if(x>0)return atanf_(y/x); if(x<0)return atanf_(y/x)+(y>=0?3.14159265f:-3.14159265f); return y>0?1.5707963f:y<0?-1.5707963f:0; }
float expf(float x){ int k=(int)floorf(x/0.69314718f); float r=x-k*0.69314718f; float s=1,t=1; for(int i=1;i<12;i++){t*=r/i;s+=t;} while(k>0){s*=2;k--;} while(k<0){s/=2;k++;} return s; }
float logf(float x){ if(x<=0)return -INFINITY; int k=0; while(x>2){x/=2;k++;} while(x<1){x*=2;k--;} float y=(x-1)/(x+1),y2=y*y,s=0,t=y; for(int i=1;i<30;i+=2){s+=t/i;t*=y2;} return 2*s+k*0.69314718f; }
float powf(float a,float b){ if(a==0)return b==0?1:0; if(b==(int)b&&b>=0&&b<64){float r=1;for(int i=0;i<(int)b;i++)r*=a;return r;} return expf(b*logf(a)); }
double sin(double x){return sinf((float)x);} double cos(double x){return cosf((float)x);} double atan2(double y,double x){return atan2f((float)y,(float)x);} double pow(double a,double b){return powf((float)a,(float)b);}

int wasm_tz_min = 60;
struct tm *gmtime_r(const time_t*t, struct tm*r){ long long s=*t; long long days=s/86400; int rem=(int)(s%86400); if(rem<0){rem+=86400;days--;}
  r->tm_hour=rem/3600; r->tm_min=rem/60%60; r->tm_sec=rem%60; r->tm_wday=(int)((days+4)%7); if(r->tm_wday<0)r->tm_wday+=7;
  long long z=days+719468, era=(z>=0?z:z-146096)/146097; long long doe=z-era*146097, yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
  long long y=yoe+era*400, doy=doe-(365*yoe+yoe/4-yoe/100), mp=(5*doy+2)/153; int d=(int)(doy-(153*mp+2)/5+1), m=(int)(mp<10?mp+3:mp-9);
  r->tm_year=(int)(y+(m<=2))-1900; r->tm_mon=m-1; r->tm_mday=d; r->tm_yday=0; r->tm_isdst=0; return r; }
struct tm *localtime_r(const time_t*t, struct tm*r){ time_t l=*t+wasm_tz_min*60LL; return gmtime_r(&l,r); }

// C++-Laufzeit: keine Ausnahmen, kein new noetig – nur die Pflichtsymbole
void __cxa_pure_virtual(void){ __builtin_trap(); }
int __cxa_atexit(void(*f)(void*),void*a,void*d){(void)f;(void)a;(void)d;return 0;}
void *__dso_handle = 0;
float strtof(const char*s,char**e){return (float)strtod(s,e);}
char*strcat(char*d,const char*s){strcpy(d+strlen(d),s);return d;}
