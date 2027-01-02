# Nimmt die Leser für EcoFlow, AECC, Indevolt und SunEnergyXT aus pvmonitor.ino und lässt sie am PC gegen fremd_srv.py laufen
R='/home/claude/balkonstrom/firmware/pvmonitor/'; s=open(R+'pvmonitor.ino',encoding='utf8').read()
def teil(a,b): i=s.index(a); return s[i:s.index(b,i)]
k=r'''#include "fremd.h"
#include <string>
#include <chrono>
#include <thread>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <poll.h>
#include <algorithm>
using namespace std; static uint32_t millis(){static auto t=chrono::steady_clock::now();return 1000+chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now()-t).count();}
static void delay(int m){this_thread::sleep_for(chrono::milliseconds(m));}
static const uint16_t ANKER_PORT_=502; static int P502,P8080,P80; static int port(int p){return p==502?P502:p==8080?P8080:p==80?P80:p;}
struct IPAddress{string a;bool fromString(const char*c){a=c;return true;}};
struct String{string s;String(){}String(const char*c):s(c){}String&operator+=(char c){s+=c;return*this;}const char*c_str()const{return s.c_str();}unsigned length()const{return s.size();}bool reserve(unsigned){return true;}};
struct WiFiClient{shared_ptr<int> f;static void zu(int*p){if(*p>=0)close(*p);delete p;}
 int connect(IPAddress a,uint16_t p,int t){int fd=socket(AF_INET,SOCK_STREAM,0);sockaddr_in x{};x.sin_family=AF_INET;x.sin_port=htons(port(p));inet_pton(AF_INET,a.a.c_str(),&x.sin_addr);if(::connect(fd,(sockaddr*)&x,sizeof x)){close(fd);return 0;}f=shared_ptr<int>(new int(fd),zu);return 1;}
 int available(){int n=0;if(!f)return 0;ioctl(*f,FIONREAD,&n);return n;}int read(){uint8_t c;return f&&recv(*f,&c,1,0)==1?c:-1;}int read(uint8_t*b,size_t n){return recv(*f,b,n,0);}
 size_t write(const uint8_t*b,size_t n){return f?send(*f,b,n,MSG_NOSIGNAL):0;}bool connected(){if(!f)return false;char c;int n=recv(*f,&c,1,MSG_PEEK|MSG_DONTWAIT);return n!=0&&!(n<0&&errno!=EAGAIN);}void stop(){f.reset();}};
struct HTTPClient{string u;int t;string body;void setConnectTimeout(int){}void setTimeout(int x){t=x;}bool begin(const char*x){u=x;return true;}
 int frage(const char*art){string r=u.substr(7);size_t g=r.find('/');string h=r.substr(0,g),pf=r.substr(g);int p=80;size_t d=h.find(':');if(d!=string::npos){p=atoi(h.c_str()+d+1);h=h.substr(0,d);}WiFiClient c;IPAddress a;a.a=h;if(!c.connect(a,p,t))return -1;
  string q=string(art)+" "+pf+" HTTP/1.1\r\nHost: x\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";c.write((const uint8_t*)q.data(),q.size());string b;uint32_t t0=millis();while(millis()-t0<(uint32_t)t){int n=c.available();if(n>0){char z[2048];n=c.read((uint8_t*)z,min(n,2048));b.append(z,n);size_t k=b.find("\r\n\r\n"),l=b.find("Content-Length: ");if(k!=string::npos&&l!=string::npos&&b.size()>=k+4+atoi(b.c_str()+l+16)){body=b.substr(k+4);return atoi(b.c_str()+9);}}else if(!c.connected())break;else delay(2);}return -11;}
 int GET(){return frage("GET");}int POST(uint8_t*,size_t){return frage("POST");}void end(){}};
static bool holeText(HTTPClient&h,String&b){b.s=h.body;return !b.s.empty();}
struct{void printf(const char*,...){}}Serial; static const int SP_MAX=4;
'''.replace('static const int SP_MAX=4;','')
k+='#include <memory>\n' if 0 else ''
k+=teil('static int modbusFrage(','// Fremd-PV der Solarbank')+teil('static bool modbusOffen','// Bericht einer Anker')+teil('static bool holeEco(','// Speicher ohne Zendures Webserver: 0 Anker')
k+=r'''
static void z(const char*n,bool ok,const Werte&w,uint32_t t){printf("%-5s %s %s solar %g soc %g lädt %g entlädt %g Haus %g Netzladen %g Netz %g %d Wh, %u ms\n",n,ok?"ok  ":"NEIN",w.produkt,w.f[F_SOLAR],w.f[F_SOC],w.f[F_LADEN],w.f[F_ENTLADEN],w.f[F_HOME],w.f[F_GRID],w.netzEigen,w.wh,t);fflush(stdout);}
int main(int c,char**v){P502=atoi(v[2]);P8080=atoi(v[3]);P80=atoi(v[4]);int n=atoi(v[5]);static Werte w;for(int i=0;i<n;i++){uint32_t t=millis();w.leeren();string a=v[1];bool o=a=="eco"?holeEco("127.0.0.1",w,2500):a=="aecc"?holeAecc("127.0.0.1",w,2500):a=="ind"?holeInd("127.0.0.1",w,2500):holeSun("127.0.0.1",w,2500);z(v[1],o,w,millis()-t);delay(300);}}'''
open('/tmp/fd/disp.cpp','w',encoding='utf8').write(k.replace('#include <string>','#include <string>\n#include <memory>',1))
