s=open('/tmp/yo/nn01.cpp').read(); a=s.index('int main()'); k=s[:a]; 
k+='''int main(){ static Einst e;static Lage g;static Verlauf vl;static Oberflaeche o;Leinwand L;L.init(buf,0,0,480,480);o.e=&e;g.verlauf=&vl;
 auto sich=[&](const char*n){FILE*f=fopen(n,"wb");fprintf(f,"P6\\n480 480\\n255\\n");for(int y=0;y<480;y++)for(int x=0;x<480;x++){uint16_t c=buf[(479-x)*480+y];fputc((c>>11)<<3,f);fputc(((c>>5)&63)<<2,f);fputc((c&31)<<3,f);}fclose(f);};
 snprintf(e.ip,16,"ha");snprintf(e.produkt,sizeof e.produkt,"Home Assistant");for(auto&x:g.shW)x=NAN;g.uhr=true;g.hh=13;g.monat=1;g.tag=9;g.datum=20270109;g.sonneF=.6;
 for(int l=0;l<5;l++)for(int s=0;s<2;s++){sprache=e.sprache=l;g.haStand=s;o.tabs=false;o.gehe(S_FLUSS);L.volleFlaeche();o.zeichne(L,g);char n[40];snprintf(n,40,"/tmp/ha/d%d%d.ppm",s,l);sich(n);}
 sprache=e.sprache=0; g.haStand=2;g.alterS=1;g.okHH=13;g.w.da=true;strcpy(g.w.produkt,"Home Assistant");g.w.f[F_SOLAR]=800;g.w.f[F_SOC]=66;g.w.f[F_LADEN]=400;g.w.f[F_ENTLADEN]=0;g.w.f[F_HOME]=400;g.w.f[F_GRID]=0;g.w.wh=7680;g.zaehler=-35;g.einzel[0]=g.w;
 Seite S[]={S_FLUSS,S_ZUSTAND,S_EINST,S_SPEICHER};for(int i=0;i<4;i++){ if(i==3){e.ip[0]=0;g.fundAnz=1;strcpy(g.funde[0].ip,"ha");strcpy(g.funde[0].produkt,"Home Assistant");g.sucheLaeuft=false;g.sucheMdns=0;} o.gehe(S[i]);L.volleFlaeche();o.zeichne(L,g);char n[40];snprintf(n,40,"/tmp/ha/e%d.ppm",i);sich(n);} }'''
open('hilfe.cpp','w').write(k)
