# EcoFlow, AECC, Indevolt, SunEnergyXT: rechnen App (fremdRechnen) und Display (fremd.h) gleich? 40.000 Zufallsantworten, dazu echte Beispiele
import json,random,struct,subprocess,sys
random.seed(7); R='/home/claude/balkonstrom/'; s=open(R+'www/index.html').read()
def teil(a,b): i=s.index(a); return s[i:s.index(b,i)]
js=teil("  const fremdOk = ","  async function fremdRoh")+r'''
const g=v=>v==null?'x':String(v);for(const z of require('fs').readFileSync(0,'utf8').trim().split('\n')){const [art,name,roh]=z.split('\t');const x={name};
if(art==='eco'){x.r={};for(const b of roh.split(';')){const [k,l]=b.split('=');if(l)x.r[k]=l.split(',').map(Number)}}else x.t=roh;
const d=fremdRechnen(art,x),p=d&&d.properties;console.log(!d?'nein':[d.product,p.solarInputPower,p.solarPower1,p.solarPower2,p.solarPower3,p.solarPower4,p.electricLevel,p.outputPackPower,p.packInputPower,p.outputHomePower,p.gridInputPower,p.gridOffPower,p.gridOffMode,p.minSoc,p.socSet,p.hyperTmp,d.netzEigen,d.wh||0].map(g).join('|'))}'''
open('/tmp/ha/vgl2.cpp','w').write(r'''#include "fremd.h"
#include <string>
#include <iostream>
#include <sstream>
int main(){std::string z;static Werte w;while(std::getline(std::cin,z)){size_t a=z.find('\t'),b=z.find('\t',a+1);std::string art=z.substr(0,a),name=z.substr(a+1,b-a-1),roh=z.substr(b+1);bool ok=false;
 if(art=="eco"){EcoRoh x;std::stringstream s(roh);std::string t;while(std::getline(s,t,';')){size_t g=t.find('=');int k=atoi(t.c_str());std::stringstream l(t.substr(g+1));std::string v;int i=0;uint16_t*ziel=nullptr;
   for(int j=0;j<EF_BLOECKE;j++)if(EF_BLOCK[j][0]==k){ziel=x.r[j];x.da|=1<<j;}for(int j=0;j<EL_BLOECKE;j++)if(EF_LANGSAM[j][0]==k){ziel=x.l[j];x.lda|=1<<j;}while(std::getline(l,v,','))ziel[i++]=atoi(v.c_str());}ok=ecoWerte(x,name.c_str(),w);}
 else if(art=="aecc")ok=aeccWerte(roh.c_str(),w);else if(art=="ind")ok=indWerte(roh.c_str(),name.c_str(),w);else ok=sunWerte(roh.c_str(),w);
 if(!ok){puts("nein");continue;}printf("%s",w.produkt);int F[]={F_SOLAR,F_PV1,F_PV2,F_PV3,F_PV4,F_SOC,F_LADEN,F_ENTLADEN,F_HOME,F_GRID,F_OFFPOWER,F_OFFMODE,F_MINSOC,F_SOCSET,F_TEMP};
 for(int f:F)if(isnan(w.f[f]))printf("|x");else printf("|%d",(int)w.f[f]);if(isnan(w.netzEigen))printf("|x");else printf("|%d",(int)w.netzEigen);printf("|%d\n",w.wh);}}''')
subprocess.check_call('g++ -std=gnu++11 -w -O1 -g -fsanitize=address,undefined -fno-sanitize=float-cast-overflow -I%sfirmware/pvmonitor /tmp/ha/vgl2.cpp -o /tmp/ha/vgl2'%R,shell=True)
fl=lambda v:list(struct.unpack('>HH',struct.pack('>f',v))); r=random.random; W=lambda m=3000:random.choice([0,random.randint(-m,m),random.randint(0,m),random.randint(-m*4,m*4)/4,1e6 if r()<.05 else 7])
Z=[]
def json_(d): # Felder weglassen, null, als Text
    return {k:(None if r()<.02 else str(v) if r()<.1 and v is not None else v) for k,v in d.items() if r()>.03}
for _ in range(10000):
    pv=[abs(W(700)) for _ in range(4)]; sol=sum(pv) if r()<.7 else abs(W())
    b={40519:sum([fl(x) for x in(abs(W()),W(),sol,W())],[])+[random.randint(0,102)]}
    if r()<.8:b[48453]=sum(map(fl,pv),[])
    if r()<.8:b[40552]=[0,random.choice([5024,10048,0])]
    if r()<.8:b[48705]=[random.randint(0,30),random.randint(40,100)]
    if r()<.8:b[44097]=[random.randint(0,4)]
    Z.append(('eco',random.choice(['EcoFlow STREAM 5000','EcoFlow STREAM AC 5000','EcoFlow']),';'.join('%d=%s'%(k,','.join(map(str,v))) for k,v in b.items())))
    Z.append(('aecc','Speicher (AECC)',json.dumps({"Response":"EnergyParameter","SerialNumber":3,"Storage_list":[{"StorageSN":"A\"{b","BatterySoc":3}],"SSumInfoList":json_({"MeterTotalActivePower":W(),"TotalPVPower":abs(W()),"AverageBatteryAverageSOC":random.randint(0,101),"TotalGridOutputPower":W(),"TotalBackUpPower":random.choice([0,0,18.5,183.2])})})))
    Z.append(('ind','Indevolt 2000',json.dumps(json_({"0":"SolidFlex2000-1","6001":random.choice([1000,1001,1002]),"6000":W(),"6002":random.randint(0,100),"1501":abs(W()),"1664":abs(W(700)),"1665":abs(W(700)),"1666":abs(W(700)),"1667":abs(W(700)),"2101":abs(W()),"2108":abs(W()),"667":random.choice([0,120]),"6105":random.randint(0,40),"142":random.choice([1.79,5.4,0]),"11005":35.5,"7600":28.1}))))
    Z.append(('sun',None,json.dumps({"state":{"reported":{**json_({"SN":"TB","PV":abs(W()),"PV1":abs(W(700)),"PV2":1,"PV3":2,"PV4":3,"GP":W(),"LP":random.choice([0,80]),"BP":W(),"SC":random.randint(0,100),"SC0":54,"ON":random.randint(0,7),"SI":10,"SA":random.choice([90,100])}),"PK":random.choice([1,2])}}})))
Z=[(a,n or('SunEnergyXT 500 Pro' if '"PK": 2' in t else 'SunEnergyXT 500'),t) for a,n,t in Z]
for f in sys.argv[1:]: Z.append(('ind' if 'gen_' in f else 'aecc','Indevolt' if 'gen_' in f else 'Speicher (AECC)',json.dumps((lambda d:d.get('last_poll',d))(json.load(open(f))))))
ein='\n'.join('\t'.join(z) for z in Z); a=subprocess.run(['node','-e',js],input=ein,text=True,capture_output=True); b=subprocess.run(['/tmp/ha/vgl2'],input=ein,text=True,capture_output=True); print(a.stderr[:600],b.stderr[:600])
A,B=a.stdout.split('\n'),b.stdout.split('\n'); num=lambda t:[t.split('|')[0]]+[x if x=='x' else int(float(x)) for x in t.split('|')[1:]]
anders=[i for i in range(len(Z)) if A[i]!=B[i]]; echt=[i for i in anders if A[i]=='nein' or B[i]=='nein' or any(x!=y and ('x' in(x,y) or isinstance(x,str) or abs(x-y)>1) for x,y in zip(num(A[i]),num(B[i])))]
print('Antworten',len(Z),'mit Werten',sum(x!='nein' for x in A[:len(Z)]),'gleich',len(Z)-len(anders),'um 1 gerundet',len(anders)-len(echt),'echt verschieden',len(echt))
for i in echt[:4]: print(Z[i],'\n  App',A[i],'\n  Display',B[i])
for i in range(40000,len(Z)): print(A[i])
