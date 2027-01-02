# EcoFlow, AECC, Indevolt, SunEnergyXT (2.1.2027): finden, anzeigen, Bericht, Hinweisfenster
import json,struct
fl=lambda *v:[x for w in v for x in struct.unpack('>HH',struct.pack('>f',w))]
eco={'name':'EcoFlow STREAM 5000','t':'','r':{'40519':fl(640,-90,900,350)+[57],'48453':fl(300,250,200,150),'40552':[0,5024],'48705':[10,100],'44097':[1]}}
ind={'name':'Indevolt SolidFlex 2000','r':{},'t':json.dumps({"1501":480,"1664":240,"1665":240,"1666":0,"1667":0,"2101":0,"2108":610,"667":0,"6000":150,"6001":1002,"6002":63,"6105":10,"142":5.4,"11005":31.5})}
sun={'name':'SunEnergyXT 500','r':{},'t':json.dumps({"state":{"reported":{"SN":"TBe072a1edb090","PK":1,"PV":620,"PV1":160,"PV2":155,"PV3":150,"PV4":155,"GP":300,"LP":0,"BP":310,"SC":54,"ON":2,"SI":10,"SA":100,"IP":"192.168.1.102"}}})}
aecc={'name':'Speicher (AECC)','r':{},'t':json.dumps({"SerialNumber":3,"Storage_list":[{"StorageSN":"GEHEIM12345","BatterySoc":44}],"SSumInfoList":{"TotalPVPower":225,"AverageBatteryAverageSOC":44,"TotalGridOutputPower":-225,"TotalBackUpPower":0}})}
ALLE={'eco':eco,'ind':ind,'sun':sun,'aecc':aecc}
for art,x in ALLE.items():
    pg=seite("[{ip:'192.168.1.90',sn:'',product:'%s',meter:false}%s]"%(x['name'],",{ip:'192.168.1.91',sn:'',product:'EcoFlow STREAM AC 5000',meter:false}" if art=='eco' else ''))
    pg.evaluate("x=>{window.FREMD=x;const D=Capacitor.Plugins.Discovery;D.fremd=async o=>{window.FA=o;return FREMD};}",x)
    print('==',art,[b.replace('\n',' ') for b in pg.locator('#findResult .devbtn').all_inner_texts()],'gewählt',pg.locator('#findResult .devbtn.an').count())
    for i in range(9):
        bb=[b for b in ['#findWeiter','#wz1Weiter','#wz2Weiter','#spWeiter','#msWeiter','#wzFertig'] if pg.locator(b).count() and pg.is_visible(b)]
        if not bb: break
        pg.click(bb[0]); pg.wait_for_timeout(900)
    pg.wait_for_timeout(4000)
    for i in range(6):
        k=[b for b in pg.locator('#setup button:visible').all() if b.inner_text().strip().startswith(('Weiter','Fertig','Ohne'))]
        if not k: break
        k[0].click(); pg.wait_for_timeout(900)
    pg.wait_for_timeout(6000); print(pg.ev("JSON.stringify([cfg.ip,cfg.cap,spArt,FA,last&&last.product,last&&last.properties])"),pg.err); pg.screenshot(path=f'n_{art}.png')
    pg.ev("berichte(z=>(window.ZZ=(window.ZZ||'')+z+'\\n'),'Speicher','192.168.1.90')"); pg.wait_for_timeout(500); print(pg.evaluate('ZZ')[:900]); print('ungeprüft:',pg.ev("ungeprueft(last)"))
for o in ['de-DE','ru-RU','en-GB','fr-FR','es-ES']:
    pg=seite('[]',o,has='[]',farbe='light' if o=='en-GB' else 'dark'); l=o[:2]
    pg.wait_for_timeout(500); pg.screenshot(path=f'n_leer_{l}.png'); pg.locator('.fso button').nth(1).click(); pg.wait_for_timeout(200); pg.screenshot(path=f'n_so_{l}.png'); pg.click('#soZu')
    pg.locator('nav.tabs button').nth(2).click(); pg.locator('#glOrt summary').nth(0).click(); pg.evaluate("document.querySelector('#glSuche').scrollIntoView();scrollBy(0,-40)"); pg.wait_for_timeout(300); pg.screenshot(path=f'n_liste_{l}.png',full_page=(l=='de'))
    print(o,'Breite',pg.evaluate("document.documentElement.scrollWidth"),'Zeilen mit So geht’s',pg.locator('.glg[data-so]').count(),pg.err)
    for i in range(7): pg.evaluate("i=>document.querySelectorAll('.glg[data-so]')[i*4].click()",i); assert pg.locator('#soL li').count()>=2; pg.click('#soZu')
pg=seite('[]',has='[]'); pg.locator('nav.tabs button').nth(2).click()
for q in ['ecoflow','sunpura','indevolt','stream ultra','500']: pg.fill('#glSuche',q); print(q,'→',[x.replace('\n',' | ') for x in pg.locator('#glOrt .gltr').all_inner_texts()][:4])
pg.locator('#glOrt [data-so]').first.click(); print(pg.inner_text('#soBox')); print(pg.err)
