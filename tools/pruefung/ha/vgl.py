import json,random,subprocess,re
random.seed(3); s=open('/home/claude/balkonstrom/www/index.html').read()
def teil(a,b): i=s.index(a); return s[i:s.index(b,i)]
js='const store={get:()=>"{}",set(){}};let isApp=false;\n'+teil("  const HA_NAME = ","  async function haBericht")
js+="const r=require('fs').readFileSync(0,'utf8').trim().split('\\n').map(JSON.parse);for(const x of r){haZ={wh:0};const d=haRechnen(x.z,x.w),p=d.properties,g=v=>v==null?'x':String(v);const da=!(p.electricLevel==null&&p.outputPackPower==null);console.log(da?[p.solarInputPower,p.electricLevel,p.outputPackPower,p.packInputPower,p.outputHomePower,p.gridInputPower,d.netzEigen].map(g).join(' '):'nein')}"
F=[];C_=[]
for _ in range(20000):
    z={k:[] for k in ['solar','akku','soc','netz']}; w={}; n=0
    for k,m in [('solar',3),('akku',3),('soc',3),('netz',2)]:
        gk=random.random()<.5
        for _ in range(random.randint(1 if k=='akku' else 0,m)):
            n+=1; i=f'sensor.x{n}'; e={'id':i}; u='W'
            if k=='soc':
                if gk: e['g']=random.choice([1.92,3.84,2.4])
                u='%'; v=str(random.randint(0,100))
            else:
                if random.random()<.3: e['f']=-1
                v=str(random.randint(-3000,3000))
                if random.random()<.3: u='kW'; v=str(random.randint(-300,300)/64)
                elif random.random()<.2: v+='.25'
            if random.random()<.1: v=random.choice(['unavailable','unknown',''])
            z[k].append(e); w[i]={'s':v,'u':u}
    x=random.choice(['above_horizon','below_horizon',None])
    if x: w['sun.sun']={'s':x,'u':''}
    F.append(json.dumps({'z':z,'w':w}))
    fe=[';'.join(('-' if e.get('f')==-1 else '')+e['id']+('*1000' if w[e['id']]['u']=='kW' else '')+('@%g'%e['g'] if 'g' in e else '') for e in z[k]) for k in ['solar','akku','soc','netz']]
    C_.append('\t'.join([a or '_' for a in fe]+[str(len(w))]+[i+'='+(v['s'] or '_') for i,v in w.items()]))
a=subprocess.run(['node','-e',js],input='\n'.join(F),text=True,capture_output=True); print(a.stderr[:500])
open('/tmp/ha/vgl.cpp','w').write(r'''#include "hass.h"
#include <string>
#include <iostream>
#include <sstream>
int main(){std::string z;static Hass h;static Werte w;while(std::getline(std::cin,z)){std::stringstream s(z);std::string t;h=Hass();for(int i=0;i<4;i++){std::getline(s,t,'\t');if(t!="_")strcpy(h.feld[i],t.c_str());}h.lesen();h.neu(1);h.nachricht(38,0,0);std::getline(s,t,'\t');while(std::getline(s,t,'\t')){size_t g=t.find('=');std::string v=t.substr(g+1);if(v=="_")v="";Hass::Aus a;a.text(1,t.substr(0,g).c_str());a.text(2,v.c_str());h.nachricht(40,a.b,a.n);}
 if(!h.werte(w,9000)){puts("nein");continue;}float f[]={w.f[F_SOLAR],w.f[F_SOC],w.f[F_LADEN],w.f[F_ENTLADEN],w.f[F_HOME],w.f[F_GRID],w.netzEigen};for(int i=0;i<7;i++){if(i)putchar(' ');if(isnan(f[i]))putchar('x');else printf("%d",(int)f[i]);}puts("");}}''')
subprocess.check_call('g++ -std=gnu++11 -w -O1 -I/home/claude/balkonstrom/firmware/pvmonitor /tmp/ha/vgl.cpp -o /tmp/ha/vgl',shell=True)
b=subprocess.run(['/tmp/ha/vgl'],input='\n'.join(C_),text=True,capture_output=True)
A,B=a.stdout.split('\n'),b.stdout.split('\n'); d=[i for i in range(20000) if A[i]!=B[i]]; num=lambda l:[int(x) if x not in('x','nein') else x for x in l.split()]
gross=[i for i in d if len(num(A[i]))!=len(num(B[i])) or any((isinstance(x,str)or isinstance(y,str)) and x!=y or not isinstance(x,str) and not isinstance(y,str) and abs(x-y)>1 for x,y in zip(num(A[i]),num(B[i])))]
print('gleich',20000-len(d),'um 1 W gerundet',len(d)-len(gross),'echt verschieden',len(gross)); [print(F[i],A[i],'|',B[i]) for i in gross[:3]]
