# Michael, 1.1.2027, 17:39: vier Speicher, der SolarFlow 800 ohne Akku. Ladestand muss 46 % sein, nicht 40, und in der Mitte keine Stoerung stehen
M='''(()=>{const pk=(t,s)=>({sn:t+'XXXXXXXXX1',packType:t=='JO2A'?500:300,socLevel:s,state:2,power:200,maxTemp:2911,totalVol:4950,batcur:0,maxVol:330,minVol:329,softVersion:4354,typ:t});
const g=(product,sn,soc,aus,packs,mehr={})=>({timestamp:1,messageId:1,sn,version:4,product,properties:{packInputPower:aus,outputPackPower:0,outputHomePower:aus,gridInputPower:0,solarInputPower:0,solarPower1:0,solarPower2:0,electricLevel:soc,packNum:packs.length,packState:2,remainOutTime:59940,hyperTmp:2921,minSoc:250,socSet:1000,inverseMaxPower:800,outputLimit:800,inputLimit:0,faultLevel:0,is_error:0,derateFlag:0,socLimit:0,rssi:-40,gridOffMode:2,gridOffPower:0,...mehr},packData:packs});
window.REP={'192.168.1.209':g('solarFlow2400Pro','A1',46,663,[pk('JO2A',46),pk('CO4F',46),pk('CO4H',46)]),'192.168.1.210':g('solarFlow800','A2',0,0,[],{faultLevel:3,socLimit:2,minSoc:150}),'192.168.1.212':g('solarFlow800Pro2','A3',45,633,[pk('CO4A',45)]),'192.168.1.213':g('solarFlow2400AC+','A4',46,663,[pk('JO2A',46),pk('CO4E',46),pk('CO4H',46)],{derateFlag:1})};})()'''
IPS=['192.168.1.209','192.168.1.210','192.168.1.212','192.168.1.213']
pg=seite("[]",has='[]'); pg.evaluate(M)
def rep(r):
    ip=r.request.url.split('/')[2]; d=pg.evaluate("ip=>REP[ip]||null",ip)
    return r.fulfill(json=d,headers={'Access-Control-Allow-Origin':'*'}) if d else r.fulfill(status=404)
pg.route('http://192.168.1.2**/properties/report',rep)
def zeig(ips,n):
    pg.ev(f"setzeSpeicher({json.dumps(ips)})"); pg.ev("(()=>{demo=false;wizOffen=false;$('setup').style.display='none';cfg.meterIp='';cfg.cap=0;monEinst();start()})()"); pg.wait_for_timeout(5000)
    print(n,pg.ev('JSON.stringify([last.properties.electricLevel,last.properties.faultLevel,last.properties.packInputPower,last.properties.remainOutTime,last.wh])'))
    for s in [0,1]: pg.ev(f'MON.mon_gehe({s})'); pg.wait_for_timeout(1200); pg.locator('#monCanvas').screenshot(path=f'o_{n}_{s}.png')
zeig(IPS,'vier'); zeig([IPS[1]],'allein'); 
# SolarFlow 800 Pro, dessen eingebauter Akku nicht mehr erkannt wird: Stoerung und 0 % muessen bleiben
pg.evaluate("()=>{const r=JSON.parse(JSON.stringify(REP['192.168.1.210']));r.product='solarFlow800Pro';REP['192.168.1.210']=r}"); print('Pro defekt ohne Akku?',pg.ev("akkuLos(REP['192.168.1.210'])")); zeig([IPS[1]],'defekt'); print(pg.err)
