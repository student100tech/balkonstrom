// Display-Teil am PC: wartet auf Port argv[1]; Steuerung über Zeilen auf stdin: w = Werte zeigen, f = Felder
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>
#include <unistd.h>
#include <time.h>
#include "hass.h"
static int c=-1; static Hass h; static uint32_t ms(){timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000+t.tv_nsec/1000000;}
int main(int,char**a){ int s=socket(AF_INET,SOCK_STREAM,0),e=1; setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&e,sizeof e); sockaddr_in d{}; d.sin_family=AF_INET; d.sin_port=htons(atoi(a[1])); bind(s,(sockaddr*)&d,sizeof d); listen(s,2);
 strcpy(h.mac,"AA:BB:CC:00:11:22"); h.sende=[](const uint8_t*b,size_t n){ (void)!write(c,b,n); }; puts("bereit"); fflush(stdout);
 while(1){ pollfd p[2]={{0,POLLIN,0},{c<0?s:c,POLLIN,0}}; poll(p,2,1000);
  if(p[1].revents){ if(c<0){ c=accept(s,0,0); h.neu(ms()); } else { uint8_t b[90]; int n=read(c,b,1+rand()%sizeof b); if(n<=0||(h.empfangen(b,n,ms()),h.schluss)){ close(c); c=-1; h.getrennt(); } } }
  if(p[0].revents){ char z[64]; int n=read(0,z,1); if(n<=0) return 0; if(z[0]=='w'){ static Werte w; bool ok=h.werte(w,ms()); printf("{\"ok\":%d,\"verb\":%d,\"abo\":%d,\"n\":%d,\"sol\":%g,\"soc\":%g,\"lad\":%g,\"ent\":%g,\"home\":%g,\"grid\":%g,\"netz\":%g,\"wh\":%d}\n",ok,h.verbunden,h.abo,h.n,(double)w.f[F_SOLAR],(double)w.f[F_SOC],(double)w.f[F_LADEN],(double)w.f[F_ENTLADEN],(double)w.f[F_HOME],(double)w.f[F_GRID],(double)w.netzEigen,w.wh); fflush(stdout);} if(z[0]=='f'){ for(auto&f:h.feld)puts(f); fflush(stdout);} } } }
