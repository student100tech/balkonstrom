#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <time.h>
#include "demo.h"
static uint16_t buf[480*480];
static int R(int n){return rand()%n;}
int main(){ srand(7);static Einst e;static Lage g;static Verlauf vl;static Oberflaeche o;Leinwand L;L.init(buf,0,0,480,480);o.e=&e;g.verlauf=&vl;
 const char*N[]={"SMA Modbus","OpenDTU","AhoyDTU","Fronius","Anker Smart Plug","Shelly","Balkon","WWWWWWWWWWWWWWWWWWWWWWW","K\xC3\xBC\xC3\xBC\xC3\xBC\xC3\xBC\xC3\xBC\xC3\xBC\xC3\xBC\xC3\xBC\xC3\xBC\xC3\xBC\xC3\xBC","Shelly Plus Plug S","",""};
 int seiten=0,preis=0;
 for(int r=0;r<4000;r++){ e=Einst();e.sprache=sprache=R(5);e.zone=R(7); if(R(8))snprintf(e.ip,16,"192.168.1.20"); if(R(4))snprintf(e.zaehler,16,"192.168.1.40"); snprintf(e.produkt,sizeof e.produkt,"%s",R(2)?"solarFlow2400AC":"solarFlow800Pro"); e.mehrAnz=0;
  e.shAnz=0;int m=R(5);for(int i=0;i<m;i++){char ip[16];snprintf(ip,16,"192.168.1.%d",50+i);e.shTippe(ip,N[R(11)]);}
  g=Lage();g.verlauf=&vl;g.uhr=R(9);g.hh=R(24);g.mm=R(60);g.monat=1+R(12);g.tag=1+R(28);g.datum=20261231;g.alterS=R(5)?R(5):-1;g.sonneF=R(2)?-1:R(100)/100.f;g.zaehler=R(4)?R(9000)-4000:NAN;g.spDa=1;
  for(int i=0;i<4;i++)g.shW[i]=R(3)?R(12000):NAN; g.preisGeht=e.zone<6;g.preisAn=R(3);g.preis=R(4)?(R(200000)-60000)/100.f:NAN;
  g.shfundAnz=R(13);for(int i=0;i<g.shfundAnz;i++){auto&f=g.shfunde[i];snprintf(f.ip,16,"192.168.1.%d",50+i);snprintf(f.modell,32,"%s",N[R(11)]);snprintf(f.name,32,"%s",R(3)?"":N[R(11)]);f.w=R(5000);}
  g.sperrAnz=R(SPERR_MAX+1);for(int i=0;i<g.sperrAnz;i++){snprintf(g.sperr[i].ip,16,"192.168.1.%d",100+i);snprintf(g.sperr[i].modell,32,"Shelly Plug S Gen3");}
  char b[900];snprintf(b,900,"{\"sn\":\"X\",\"product\":\"%s\",\"properties\":{%s\"electricLevel\":%d,\"outputHomePower\":%d,\"outputPackPower\":%d,\"packInputPower\":%d,\"gridInputPower\":%d,\"gridOffMode\":%d,\"gridOffPower\":%d,\"minSoc\":%d,\"socSet\":1000,\"packNum\":1,\"rssi\":-70,\"hyperTmp\":2951},\"packData\":[{\"sn\":\"CO4H\",\"socLevel\":48}]}",e.produkt,R(2)?"\"solarInputPower\":900,\"solarPower1\":500,\"solarPower2\":400,":"",R(101),R(2400),R(2400),R(2400),R(2400),R(3),R(1200)-600,R(500));
  if(R(10))leseBericht(b,g.w);g.einzel[0]=g.w; o.preisInfo=R(2);o.weihnacht=0;o.einrichtung=R(2);
  if(!R(3))o.gehe((Seite)R(17));else o.gehe(S_FLUSS);
  for(int k=0;k<4;k++){ bool pi=o.preisInfo&&o.seite==S_FLUSS; o.zeichne(L,g);seiten++;preis+=pi; if(o.knAnz){auto&kn=o.kn[R(o.knAnz)];int x=kn.x+kn.w/2,y=kn.y+kn.h/2;bool vor=g.preisAn;o.tippe(x,y,g);if(o.wuensche&W_PREIS){g.preisAn=!vor;if(o.preisInfo!=g.preisAn){puts("Blase falsch");return 1;}}o.wuensche=0;} }
 }
 // Nachtregel SMA
 e=Einst();e.shTippe("192.168.1.30","SMA Modbus");g=Lage();g.verlauf=&vl;g.shW[0]=NAN;g.uhr=true;g.sonneF=-1;g.hh=22;printf("SMA nachts still: %.0f",o.shWert(g,0));g.hh=12;printf(" | mittags still: %.0f\n",o.shWert(g,0));
 printf("Seiten %d, davon mit Sprechblase %d, Knopf-Tipps ohne Fehler\n",seiten,preis);}
