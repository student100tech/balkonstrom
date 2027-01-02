#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <time.h>
#include "demo.h"
static uint16_t buf[480*480];
#include <vector>
#include <map>
struct Kz{float x,y,b,h;std::string s;};static std::vector<Kz> ks;
[[maybe_unused]] void merkText(float x,float y,float b,const Schrift*f,const char*s){if(b>0)ks.push_back({x,y,b,(float)f->gross,s});}
static std::map<std::string,int> fehl;

static uint32_t rnd=1; static int R(int n){rnd=rnd*1103515245u+12345u;return (rnd>>16)%n;}
int main(){ static Einst e;static Lage g;static Verlauf vl;static Oberflaeche o;Leinwand L;L.init(buf,0,0,480,480);o.e=&e;g.verlauf=&vl;

 auto sich=[&](const char*n){FILE*f=fopen(n,"wb");fprintf(f,"P6\n480 480\n255\n");for(int y=0;y<480;y++)for(int x=0;x<480;x++){uint16_t c=buf[(479-x)*480+y];fputc((c>>11)<<3,f);fputc(((c>>5)&63)<<2,f);fputc((c&31)<<3,f);}fclose(f);};
 snprintf(e.ip,16,"192.168.1.20");snprintf(e.produkt,sizeof e.produkt,"solarFlow800Plus");g.spDa=1;for(auto&x:g.shW)x=NAN;g.uhr=true;g.hh=g.okHH=13;g.mm=g.okMM=5;g.monat=1;g.tag=2;g.datum=20270102;g.alterS=1;g.sonneF=.6;
 char b[900];snprintf(b,900,"{\"sn\":\"X\",\"product\":\"solarFlow800Plus\",\"properties\":{\"solarInputPower\":43,\"solarPower1\":20,\"solarPower2\":23,\"electricLevel\":35,\"outputHomePower\":0,\"outputPackPower\":32,\"packInputPower\":0,\"gridInputPower\":0,\"minSoc\":300,\"socSet\":%d,\"packNum\":1,\"rssi\":-60,\"outputLimit\":800,\"inverseMaxPower\":800,\"hyperTmp\":2951},\"packData\":[{\"sn\":\"CO4H\",\"socLevel\":35,\"maxVol\":331,\"minVol\":330,\"maxTemp\":2841}]}");leseBericht(b,g.w);g.einzel[0]=g.w;


 g.neuAnz=1;g.neuNr[0]=2027010201;g.updBuild=2027010201;g.build=2027010101;g.updGeprueft=true;
 strcpy(g.neuText[0][0],"Speicher über Home Assistant (neu, bitte melden);FoxESS H3 Smart und H3 Pro ohne Akku als Solarquelle (Test);Anker Smart Meter Gen 2 und P1 Meter (Test);SolarFlow 800 ohne Akku richtig angezeigt;Ladestand mehrerer Speicher korrigiert");
 strcpy(g.neuText[0][1],"Накопитель через Home Assistant (новое);FoxESS H3 Smart/Pro без батареи (тест);Счётчики Anker (тест);Заряд нескольких накопителей исправлен");
 strcpy(g.neuText[0][2],"Battery via Home Assistant (new, feedback welcome);FoxESS H3 Smart and H3 Pro without battery as solar source (test);Anker Smart Meter Gen 2 and P1 Meter (test);SolarFlow 800 without battery shown correctly;Joint charge level corrected");
 strcpy(g.neuText[0][3],"Batterie via Home Assistant (nouveau, vos retours ?);FoxESS H3 Smart et H3 Pro sans batterie comme source (test);Anker Smart Meter Gen 2 et P1 Meter (test);SolarFlow 800 sans batterie bien affiché;Charge commune corrigée");
 strcpy(g.neuText[0][4],"Batería por Home Assistant (nuevo, cuéntanos);FoxESS H3 Smart y H3 Pro sin batería como fuente (prueba);Anker Smart Meter Gen 2 y P1 Meter (prueba);SolarFlow 800 sin batería bien mostrado;Carga conjunta corregida");
 for(int l=0;l<5;l++){sprache=e.sprache=l;o.tabs=false;o.gehe(S_NEU);L.volleFlaeche();o.zeichne(L,g);char n[40];snprintf(n,40,"/tmp/yo/nn%d.ppm",l);sich(n);}}
