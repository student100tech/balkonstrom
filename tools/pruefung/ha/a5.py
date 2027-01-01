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
