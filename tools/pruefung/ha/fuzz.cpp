#include "hass.h"
#include <vector>
#include <string>
static size_t ges=0; int main(){ static Hass h; h.sende=[](const uint8_t*,size_t n){ges+=n;}; static Werte w; srand(7);
 for(int r=0;r<400000;r++){ h.neu(r); std::vector<uint8_t> b; int k=rand()%6; for(int i=0;i<k;i++){ static const int A[]={1,3,7,9,11,20,38,40,40,40,99,99,99,5,77,2}; int art=A[rand()%16]; std::vector<uint8_t> m; int fn=rand()%5; for(int f=0;f<fn;f++){ int nr=1+rand()%3; if(nr==1&&art==99){ m.push_back(13); uint32_t v=0x50560001u+rand()%5; for(int q=0;q<4;q++)m.push_back(v>>(8*q)); } else { std::string t; static const char*T[]={"sensor.a","-sensor.b*1000;sensor.c@3.8","below_horizon","12.5","unavailable","sun.sun",";;;","sensor.a@;-;*;@","-","x.y*-3"}; t=T[rand()%10]; if(rand()%9==0) t=std::string(rand()%900,'a'+rand()%3); m.push_back(nr<<3|2); int l=t.size(); while(l>127){m.push_back(l|128);l>>=7;} m.push_back(l); m.insert(m.end(),t.begin(),t.end()); } }
   b.push_back(0); int l=m.size(); while(l>127){b.push_back(l|128);l>>=7;} b.push_back(l); b.push_back(art); b.insert(b.end(),m.begin(),m.end()); }
  if(rand()%3==0) for(int i=0;i<3&&b.size();i++) b[rand()%b.size()]=rand(); 
  for(size_t p=0;p<b.size();){ size_t s=1+rand()%200; if(s>b.size()-p)s=b.size()-p; uint8_t*x=(uint8_t*)malloc(s); memcpy(x,&b[p],s); h.empfangen(x,s,r); free(x); p+=s; } h.werte(w,r+5000); if(h.n>Hass::WERTE) return 1; }
 printf("Zufall ok, %zu Byte gesendet\n",ges); }
