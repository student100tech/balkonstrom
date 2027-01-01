import json,sys,time
src=open('/tmp/yo/dz.py').read().split("with sync_playwright()")[0]; exec(src)
exec(open('/tmp/ha/t1.py').read().split("def login")[0].split("soll('suche'")[0])
HA='''Capacitor.Plugins.HomeAssistant=new Proxy({},{get:(_,m)=>m==='then'?undefined:async(o={})=>{
 const r=async(p,b)=>{const j=await (await fetch('http://127.0.0.1:8124/'+p,{method:'POST',body:JSON.stringify(b)})).json(); if(j.code)throw Object.assign(new Error(j.fehler),{code:j.code}); return j;};
 if(m==='finde'){await new Promise(x=>setTimeout(x,300)); return {geraete:o.ip?(o.ip==='1.2.3.4'?[]:[{ip:'192.168.1.5',url:'http://127.0.0.1:8123'}]):window.HAS||[]};}
 if(m==='anmelden'){const s=await r('start',{url:o.url,text:o.text}); window.SEITE=s.seite; return r('warte',{url:o.url});}
 return r(m,o);}});'''
E_=lambda **k:k
# Hans: 2 × HUB 2000 mit je 2 × AB2000, Energie-Dashboard mit Watt
def hans(soc=True):
    C(prefs={'energy_sources':[
      {'type':'grid','stat_energy_from':'sensor.zaehler_bezug','stat_energy_to':'sensor.zaehler_einspeisung','stat_rate':'sensor.hausanschluss_leistung'},
      {'type':'solar','stat_energy_from':'sensor.hub1_pv_kwh','stat_rate':'sensor.hub1_solar'},{'type':'solar','stat_energy_from':'sensor.hub2_pv_kwh','stat_rate':'sensor.hub2_solar'},
      {'type':'battery','stat_energy_from':'sensor.hub1_aus','stat_energy_to':'sensor.hub1_ein','stat_rate':'sensor.hub1_akku',**({'stat_soc':'sensor.hub1_soc','capacity':3.84} if soc else {})},
      {'type':'battery','stat_energy_from':'sensor.hub2_aus','stat_energy_to':'sensor.hub2_ein','stat_rate':'sensor.hub2_akku',**({'stat_soc':'sensor.hub2_soc','capacity':3.84} if soc else {})}],'device_consumption':[]},
     werte={'sun.sun':W('above_horizon',''),'sensor.hausanschluss_leistung':W('-35',n='Hausanschluss Leistung'),'sensor.hub1_solar':W('0.42','kW','Hub 1 Solar'),'sensor.hub2_solar':W('380',n='Hub 2 Solar'),
      'sensor.hub1_akku':W('-240',n='Hub 1 Akku'),'sensor.hub2_akku':W('-160',n='Hub 2 Akku'),'sensor.hub1_soc':W('60','%','Hub 1 Ladestand','battery'),'sensor.hub2_soc':W('71','%','Hub 2 Ladestand','battery'),
      'sensor.pixel_akku':W('88','%','Pixel 9 Akku','battery'),'sensor.tv':W('91',n='Fernseher'),'sensor.waschmaschine':W('2',n='Waschmaschine'),'sensor.feuchte':W('55','%','Bad Feuchte','humidity'),'sensor.hub1_ladeleistung':W('240',n='Hub 1 Ladeleistung'),**{f'sensor.steckdose_{i}':W('5',n=f'Steckdose {i}') for i in range(12)}})
def leer(): C(werte={k:None for k in ['sun.sun']})
import os
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--disable-features=LocalNetworkAccessChecks,BlockInsecurePrivateNetworkRequests,PrivateNetworkAccessSendPreflights'])
    def seite(devs,ort='de-DE',has="[{ip:'192.168.1.5',url:'http://127.0.0.1:8123',name:'Home',uuid:'u1'}]",farbe='dark'):
        B('abmelden'); c=b.new_context(viewport={'width':412,'height':915},locale=ort,color_scheme=farbe,device_scale_factor=2); pg=c.new_page(); pg.err=[]; pg.on('pageerror',lambda e:pg.err.append(str(e)))
        pg.route('**/*',lauf); pg.route('http://127.0.0.1:*/**',lambda r:r.continue_())
        pg.add_init_script('window.DEVS='+devs+';window.HAS='+has+';'+INI+HA); pg.goto('http://app.test/'); pg.wait_for_timeout(1200)
        if pg.locator('#wz1Weiter').is_visible(): pg.click('#wz1Weiter')
        pg.wait_for_timeout(2600); pg.ev=lambda x:pg.evaluate("x=>__ev(x)",x); return pg
    def anmelden(pg):
        pg.click('#haJa'); pg.wait_for_timeout(500); u=pg.evaluate('SEITE'); q=pg.context.new_page(); q.goto(u); q.click('#ja'); q.wait_for_timeout(300); t=q.inner_text('body'); q.screenshot(path='/tmp/ha/zurueck.png'); q.close(); pg.wait_for_timeout(900); return t
    LISTE=lambda pg:pg.locator('#haListe .wzsp').all_inner_texts()
    exec(open(sys.argv[1]).read()); b.close()
