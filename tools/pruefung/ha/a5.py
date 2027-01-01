def bis(pg):
    pg.click('.devbtn[data-ha]'); pg.wait_for_timeout(400); anmelden(pg); return [x.replace('\n',' | ') for x in LISTE(pg)]
# Hans wirklich (1.1.2027): 2 x Hub 2000 ueber Zendures Anbindung, im Energie-Dashboard nur Gas
Z=lambda n,so,la,en,soc,kwh:{f'sensor.{n}_solar_input_power':W(so,n=n+' Solarleistung'),f'sensor.{n}_output_pack_power':W(la,n=n+' Batterieladeleistung'),f'sensor.{n}_pack_input_power':W(en,n=n+' Batterieentladeleistung'),f'sensor.{n}_electric_level':W(soc,'%',n+' Batterieladezustand (SoC)','battery'),f'sensor.{n}_total_kwh':W(kwh,'kWh',n+' Gesamt','energy_storage'),f'sensor.{n}_output_home_power':W('100',n=n+' Haus-Ausgangsleistung')}
def nurgas(kw='3.84'):
    hans(); C(prefs={'energy_sources':[{'type':'gas','stat_energy_from':'sensor.gas'}]}); leer2={f'sensor.{k}':None for k in ['hausanschluss_leistung','hub1_solar','hub2_solar','hub1_akku','hub2_akku','hub1_soc','hub2_soc']}
    C(werte={**leer2,**Z('studio_hub','420','240','0','60',kw),**Z('garage','380','0','160','71','3.84')})
nurgas(); pg=seite("[{ip:'192.168.1.65',sn:'',product:'',meter:true}]"); print('Gas',bis(pg),'Weiter gesperrt:',pg.evaluate("document.querySelector('#haJa').disabled"),pg.ev('haWh')); pg.screenshot(path='z1.png',full_page=True)
C(werte={'sensor.garage_pack_input_power':'300'}); pg.wait_for_timeout(3500); print('live',LISTE(pg)[1].split('\n')[1])
pg.click('#haJa'); pg.wait_for_timeout(1200); print(pg.inner_text('#wzNr')); pg.click('#msWeiter'); pg.wait_for_timeout(300); pg.click('#wzFertig'); pg.wait_for_timeout(5000); print(pg.ev('JSON.stringify([last.properties,cfg.meterIp,cfg.cap])'),pg.err)
nurgas('0'); pg=seite('[]'); print('ohne Groesse',bis(pg)[2],pg.ev('haWh'),pg.err)
# Dashboard mit Akku hat Vorrang
hans(); C(werte=Z('studio_hub','420','240','0','60','3.84')); pg=seite('[]'); print('Vorrang',bis(pg)[1],pg.err)
# Hans, 1.1.2027, 15:44: ein drittes, stummes Geraet derselben Bauart; einmal mit, einmal ohne Angabe der Anbindung, einmal lebend und doppelt
def doppelt(tot,pl):
    nurgas(); d=Z('studio_sf','420','240','0','60','3.84'); d={k:v for k,v in d.items() if 'electric' not in k and 'total' not in k}
    if tot: d={k:dict(v,s='unavailable') for k,v in d.items()}
    C(werte=d,text={**({f'sensor.{n}_{x}':'zendure_ha' for n in ['studio_hub','garage'] for x in ['output_pack_power','pack_input_power','solar_input_power']} if pl else {}),**({f'sensor.studio_sf_{x}':'mqtt' for x in ['output_pack_power','pack_input_power']} if pl else {})})
for tot,pl in [(1,0),(1,1),(0,1)]:
    doppelt(tot,pl); pg=seite('[]'); r=bis(pg); print('doppelt',tot,pl,r[0][:16],r[1][:28],r[2][:20],'sf' if 'studio_sf' in str(r) else 'ohne sf',pg.ev('haWh'),pg.err)
# seine gemerkte Auswahl mit dem stummen Geraet wird beim naechsten Mal bereinigt
doppelt(1,1); pg=seite('[]'); bis(pg); pg.ev("haSetz({ip:haFund.ip,url:haFund.url,uuid:'u1',wh:0,z:{solar:[{id:'sensor.studio_sf_solar_input_power'}],soc:[],netz:[],akku:[...haJetzt.akku,{id:'sensor.studio_sf_pack_input_power'},{id:'sensor.studio_sf_output_pack_power',f:-1}]}})"); pg.ev('haLesen()'); pg.wait_for_timeout(1500); print('bereinigt',[x.replace('\n',' | ')[:30] for x in LISTE(pg)],pg.err)
