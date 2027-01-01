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
 snprintf(e.ip,16,"192.168.1.20");snprintf(e.produkt,sizeof e.produkt,"solarFlow800Plus");g.spDa=1;for(auto&x:g.shW)x=NAN;g.uhr=true;g.hh=g.okHH=13;g.mm=g.okMM=5;g.monat=1;g.tag=1;g.datum=20270101;g.alterS=1;g.sonneF=.6;
 char b[900];snprintf(b,900,"{\"sn\":\"X\",\"product\":\"solarFlow800Plus\",\"properties\":{\"solarInputPower\":43,\"solarPower1\":20,\"solarPower2\":23,\"electricLevel\":35,\"outputHomePower\":0,\"outputPackPower\":32,\"packInputPower\":0,\"gridInputPower\":0,\"minSoc\":300,\"socSet\":%d,\"packNum\":1,\"rssi\":-60,\"outputLimit\":800,\"inverseMaxPower\":800,\"hyperTmp\":2951},\"packData\":[{\"sn\":\"CO4H\",\"socLevel\":35,\"maxVol\":331,\"minVol\":330,\"maxTemp\":2841}]}");leseBericht(b,g.w);g.einzel[0]=g.w;


 g.neuAnz=1;g.neuNr[0]=2027010101;g.updBuild=2027010101;g.build=2026123101;g.updGeprueft=true;
 strcpy(g.neuText[0][0],"Neue Speicher (Test): Marstek Venus, Solakon ONE, FoxESS, Anker Power Dock;Huawei als Solarquelle (Test, Modbus TCP);Bild in alle vier Richtungen drehbar;Punktiert unterstrichene Wörter lassen sich antippen;Schalter und Farben einheitlich");
 strcpy(g.neuText[0][1],"Накопители (тест): Marstek Venus, Solakon ONE, FoxESS, Anker Power Dock;Инвертор Huawei (тест);Поворот экрана: 4 стороны;Слова, подчёркнутые пунктиром: нажмите");
 strcpy(g.neuText[0][2],"New batteries (test): Marstek Venus, Solakon ONE, FoxESS, Anker Power Dock;Huawei as solar source (test, Modbus TCP);Picture rotates in all four directions;Words with a dotted underline: tap to explain;Consistent switches and colours");
 strcpy(g.neuText[0][3],"Nouvelles batteries (test) : Marstek Venus, Solakon ONE, FoxESS, Anker Power Dock;Huawei comme source solaire (test, Modbus TCP);Image orientable dans les quatre sens;Mots soulignés en pointillé : touchez pour une explication");
 strcpy(g.neuText[0][4],"Nuevas baterías (prueba): Marstek Venus, Solakon ONE, FoxESS, Anker Power Dock;Huawei como fuente solar (prueba, Modbus TCP);Imagen girable en los cuatro sentidos;Palabras con subrayado de puntos: toca para ver la explicación");
 for(int l=0;l<5;l++){sprache=e.sprache=l;o.tabs=false;o.gehe(S_NEU);L.volleFlaeche();o.zeichne(L,g);char n[40];snprintf(n,40,"/tmp/yo/nn%d.ppm",l);sich(n);}}
