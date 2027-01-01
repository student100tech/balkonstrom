import json,mimetypes,os
from playwright.sync_api import sync_playwright
BER=json.dumps({"sn":"X","product":"solarFlow2400Pro","properties":{"electricLevel":40,"solarInputPower":300,"solarPower1":150,"solarPower2":150,"solarPower3":0,"solarPower4":0,"outputHomePower":250,"outputPackPower":40,"packInputPower":0,"gridInputPower":0,"packNum":1,"socSet":1000,"minSoc":100,"rssi":-50,"acMode":2,"gridOffMode":2,"gridOffPower":0},"packData":[{"sn":"CO4H1","packType":70,"socLevel":40,"power":40,"maxVol":332,"minVol":331,"maxTemp":2931,"totalVol":4900,"batcur":8}]})
CT=lambda w:json.dumps({"timestamp":1794762837,"messageId":3,"deviceId":"TEST","a_aprt_power":54,"b_aprt_power":59,"c_aprt_power":205,"total_power":w})
INI='''window.Capacitor={isNativePlatform:()=>true,Plugins:{Discovery:{find:async()=>({devices:DEVS}),search:async()=>({devices:DEVS}),scan:async()=>({devices:DEVS}),wlan:async()=>({wlan:true,rssi:-50}),vollbild:async()=>({}),anker:async()=>{throw new Error('nein')}},Updater:{},App:{addListener(){}}},nativePromise:async(p,m)=>{ if(m==='wlan')return{wlan:true,rssi:-50}; if(/anker/.test(m))throw new Error('nein'); return {devices:DEVS,geraete:DEVS}}};'''
V='play-v3.26'; CTIP='192.168.1.65'; LAHM=0
import time
def lauf(route):
    global V
    r=route; u=r.request.url; host=u.split('/')[2]; h={'Access-Control-Allow-Origin':'*'}
    if host=='app.test':
        p='/home/claude/balkonstrom/www/'+(u.split('app.test/')[1].split('?')[0] or 'index.html')
        if not os.path.exists(p): return r.fulfill(status=404,body='')
        b=open(p,'rb').read()
        if p.endswith('index.html'):
            s=b.decode(); i=s.rindex('})();'); b=(s[:i]+'window.__ev=x=>eval(x);'+s[i:]).encode()
        return r.fulfill(status=200,content_type='application/wasm' if p.endswith('wasm') else mimetypes.guess_type(p)[0] or 'text/plain',body=b)
    if host=='192.168.1.21' and 'properties' in u: return r.fulfill(status=200,headers=h,body=BER)
    if host=='192.168.1.60': return r.fulfill(status=200,headers=h,body='{"inverter":[{"name":"GEHEIM","cur_pwr":6.5,"is_avail":true},{"cur_pwr":16.1,"is_avail":true}]}') if u.endswith('/api/index') and AH else (r.abort() if not AH else r.fulfill(status=404,headers=h,body=''))
    if host==CTIP: return r.fulfill(status=200,headers=h,body=CT(318)) if u.endswith('/properties/report') else r.fulfill(status=404,headers=h,body='')
    r.abort()
INI='''window.Capacitor={isNativePlatform:()=>true,Plugins:{Discovery:{search:async()=>({devices:DEVS.map(d=>({...d}))}),wlan:async()=>({wlan:true,rssi:-55}),addListener:async()=>({remove(){}}),pruefe:async()=>({}),anker:async()=>{throw new Error('nein')}}},nativePromise:async()=>({})};'''
SP="{ip:'192.168.1.21',sn:'A1',product:'solarFlow2400Pro'}"
ct=lambda ip:"{ip:'%s',sn:'',product:'',meter:true}"%ip
EM="{ip:'192.168.1.60',sn:'',product:'',meter:true,art:'shelly',modell:'SPEM-003CEBEU'}"
ST="JSON.stringify({ip:cfg.ip,m:cfg.meterIp,netz:lastMeter&&lastMeter.total_power,fertig:localStorage.getItem('wzFertig'),x:0})"
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    def seite(devs,sp,lang='fr'):
        c=b.new_context(viewport={'width':412,'height':1100},locale='fr-FR'); pg=c.new_page(); pg.err=[]; pg.on('pageerror',lambda e:pg.err.append(str(e)))
        pg.route('**/*',lauf); pg.add_init_script("window.DEVS=["+devs+"];"+INI); pg.goto('http://app.test/index.html')
        if sp is not None: pg.evaluate("s=>{for(const k in s)localStorage.setItem(k,s[k])}",sp); pg.reload()
        pg.ev=lambda x:pg.evaluate("x=>__ev(x)",x); return pg
    def alle(name,pg,extra=None):
        global V
        pg.wait_for_timeout(8000); print(name,V,pg.ev(ST),pg.err)
    G={'ip':'192.168.1.21','meterIp':'192.168.1.65','wzFertig':'1','wz1':'1','lang':'fr','devsAt':'1766900000000'}

    V='neu'; AH=True; CTIP='x'
    D=SP+""",{ip:'192.168.1.51',sn:'',product:'',meter:false,art:'shellypv',modell:'S3PL-00112EU',roh:'{"apower":30}'},{ip:'192.168.1.50',sn:'',product:'',meter:false,art:'shellypv',modell:'S3PL-00112EU',roh:'{"apower":0}'},{ip:'192.168.1.55',sn:'',product:'',meter:false,art:'shellypv',modell:'OpenDTU',roh:'{"inverters":[],"total":{"Power":{"v":20}}}'},{ip:'192.168.1.60',sn:'',product:'',meter:false,art:'shellysperre',modell:'SPEM-003CEBEU',eigen:''},{ip:'192.168.1.61',sn:'',product:'',meter:false,art:'shellysperre',modell:'S3PL-00112EU',eigen:'Garage'},{ip:'192.168.1.70',sn:'',product:'',meter:false,modbus:true,unit:1}"""
    pg=seite(D,None,'de'); pg.evaluate("localStorage.setItem('lang','de')"); pg.reload(); pg.wait_for_timeout(1500)
    pg.evaluate("""Capacitor.Plugins.Discovery.modbus=async o=>({ip:o.ip,unit:1,blocks:[],huawei:{unit:1,modell:'SUN2000-8KTL-M1',r32064:1234,r32080:1190,r32089:512,r32106:1234567,r32114:543,r37000:0,r37001:4294967196,r37100:65535,r37113:2147483647}});1""")
    pg.ev("cfg.ip='192.168.1.21'"); pg.ev("wizGehe(2)"); pg.ev("runFind()"); pg.wait_for_timeout(1500); pg.screenshot(path='/tmp/yo/z2.png'); pg.ev("wizGehe(3)"); pg.wait_for_timeout(600); pg.locator('#msListe button[data-ip="192.168.1.51"][data-rolle="solar"]').click(); [(pg.evaluate("x=>document.documentElement.dataset.theme=x",th),pg.wait_for_timeout(200),pg.screenshot(path=f'/tmp/yo/z3{th}.png')) for th in ('light','dark')]; pg.ev("wizGehe(4)"); pg.wait_for_timeout(300); pg.screenshot(path='/tmp/yo/z4.png')
    print(pg.err); b.close()
