import json,urllib.request as R,threading,time,re
R.install_opener(R.build_opener(R.ProxyHandler({})))
def post(p,o,port=8124,t=90): return json.loads(R.urlopen(R.Request(f'http://127.0.0.1:{port}/{p}',json.dumps(o).encode()),timeout=t).read() or b'{}')
B=lambda m,**o: post(m,o); C=lambda **o: post('__ctl',o,8123)
W=lambda s,u='W',n='',k='power': {'s':s,'a':{'unit_of_measurement':u,'friendly_name':n,'device_class':k}}
U='http://127.0.0.1:8123'; gut=0
def soll(name,a,b=True):
    global gut
    if a==b: gut+=1
    else: print('FALSCH',name,a,'statt',b)
soll('suche',B('suche',ip='127.0.0.1')['url'],U); soll('url/',B('suche',ip=U+'/')['url'],U); soll('port',B('suche',ip='127.0.0.1:8123')['url'],U); soll('falsch',B('suche',ip='127.0.0.1:81')['url'],''); soll('mist',B('suche',ip='a b')['url'],'')
def login():
    s=B('start',url=U,text='Zurück')['seite']; r={}
    th=threading.Thread(target=lambda:r.update(B('warte',url=U))); th.start(); time.sleep(.3)
    h=R.urlopen(s).read().decode(); z=re.search('id=ja href="(.*?)"',h)[1]
    try: R.urlopen(z.replace('state=','state=x')); print('FALSCH fremde Kennung angenommen')
    except R.HTTPError as e: soll('404',e.code,404)
    import socket; so=socket.create_connection(('127.0.0.1',int(re.search(r'127.0.0.1:(\d+)',z)[1])))     # Vorratsverbindung
    a=R.urlopen(z).read().decode(); soll('Seite','Zurück' in a); th.join(); so.close(); return r
B('abmelden'); soll('abgelehnt ohne',B('auswahl')['code'],'abgemeldet')
C(werte={'sensor.a':W('100'),'sensor.b':W('-1.5','kW','Öl "x"'),'sensor.t':W('20','°C'),'switch.a':W('on','')},prefs={'energy_sources':[{'type':'solar','stat_rate':'sensor.a'}]})
soll('login',login(),{}); soll('angemeldet',B('stand')['angemeldet'])
a=B('auswahl'); soll('zwei Werte',len(a['werte']),2); soll('Name',a['werte'][1]['n'],'Öl "x"'); soll('version',a['version'],'2026.12.4')
# viele: 6000 Sensoren
C(werte={f'sensor.viel{i}':W(str(i),n='Sensor mit langem Namen ü '*8) for i in range(6000)}); t=time.time(); soll('6002',len(B('auswahl')['werte']),6002); print('6002 Sensoren in',round(time.time()-t,2),'s')
ids=['sensor.a','sensor.b','sensor.weg']; w=B('werte',ids=ids)['werte']; soll('werte',w,{'sensor.a':{'s':'100','u':'W'},'sensor.b':{'s':'-1.5','u':'kW'}})
C(werte={'sensor.a':'222'}); time.sleep(.2); soll('neu',B('werte',ids=ids)['werte']['sensor.a']['s'],'222')
C(werte={'sensor.b':None}); time.sleep(.2); soll('entfernt','sensor.b' in B('werte',ids=ids)['werte'],False)
C(liste=True,werte={'sensor.b':W('3')}); soll('Liste',B('werte',ids=['sensor.b'])['werte']['sensor.b']['s'],'3')
C(log=[]); [B('werte',ids=['sensor.b']) for _ in range(20)]; soll('eine Verbindung',C()['log'].count('subscribe_entities'),0)
time.sleep(11); B('werte',ids=['sensor.b']); soll('Lebenszeichen','ping' in C()['log'])
# Neustart von HA: Verbindung weg, kurzer Zugang ungültig, langer gilt
C(zu=1,kurz={}); time.sleep(.3); r=[B('werte',ids=['sensor.b']) for _ in range(2)]; soll('nach Neustart','werte' in r[-1])
B('neustart'); soll('App neu',B('werte',ids=['sensor.b'])['werte']['sensor.b']['s'],'3')
C(zugang={},kurz={},zu=1); time.sleep(.3); r=[B('werte',ids=['sensor.b']) for _ in range(2)]; soll('Widerrufen',r[-1].get('code'),'abgemeldet')
soll('nochmal',login(),{}); soll('einer',len(C()['zugang']),1); B('abmelden'); soll('geloescht',len(C()['zugang']),0)
r={}; B('start',url=U); th=threading.Thread(target=lambda:r.update(B('warte',url=U))); th.start(); time.sleep(.3); B('abbrechen'); th.join(); soll('Abbruch',r['code'],'abbruch')
B('start',url=U); soll('Zeit',B('warte',url=U,ms=500)['code'],'zeit')
login(); FE=['solar','akku','ladestand','netz']
C(text={**{f'text.pv_monitor_pv_quelle_{f}{z}':'esphome' for f in FE for z in ['','_2']},'text.pv_quelle_akku_x':'esphome','text.y_pv_quelle_akku':'mqtt'},log=[],werte={**{f'text.pv_monitor_pv_quelle_{f}':W('unknown','') for f in FE},**{f'text.pv_monitor_pv_quelle_{f}_2':W('unavailable','') for f in FE}})
so=dict(solar='sensor.a',akku='-sensor.b*1000',ladestand='',netz='sensor.c'); soll('Display',B('display',felder=so)['anzahl'],4)
soll('nur unsere',sorted((x['target']['entity_id'][26:],x['service_data']['value'],x['domain'],x['service']) for x in C()['log'] if isinstance(x,dict)),[('akku','-sensor.b*1000','text','set_value'),('netz','sensor.c','text','set_value'),('solar','sensor.a','text','set_value')])
C(log=[],werte={'text.pv_monitor_pv_quelle_'+k:v or 'unknown' for k,v in so.items()}); B('display',felder=so); soll('unverändert',[x for x in C()['log'] if isinstance(x,dict)],[])
C(text={}); soll('ohne Display',B('display',felder=so)['anzahl'],0)
C(tot=True,zu=1); time.sleep(.2); t=time.time(); r=B('werte',ids=['sensor.b']); r=B('werte',ids=['sensor.b']); print('HA hängt:',r.get('code'),round(time.time()-t,1),'s'); C(tot=False)
print('gut',gut,'Fehler im Server',[x for x in C()['log'] if str(x).startswith('FEHLER')])
