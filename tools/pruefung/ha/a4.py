def bis(pg,ohne=False):
    pg.click('.devbtn[data-ha]'); pg.wait_for_timeout(400); anmelden(pg); return [x.replace('\n',' | ') for x in LISTE(pg)]
# A) ohne Ladestand im Dashboard (vor 2026.6)
hans(False); pg=seite('[]'); print('A',bis(pg)); pg.locator('[data-k="soc"] [data-wahl]').click(); pg.wait_for_timeout(300); print([x.replace('\n',' ') for x in pg.locator('#haListe .devbtn').all_inner_texts()]); pg.locator('#haListe .devbtn').nth(0).click(); pg.locator('#haListe .devbtn').nth(1).click(); pg.click('#haJa'); pg.wait_for_timeout(600); print(LISTE(pg)[2].replace('\n',' | '),pg.ev('haWh'))
# B) Energie-Dashboard leer: alles selbst wählen, mit Richtung
hans(); C(prefs={'energy_sources':[]}); pg=seite('[]'); print('B',bis(pg),pg.inner_text('#haHint'),pg.evaluate("document.querySelector('#haJa').disabled")); pg.screenshot(path='m1.png',full_page=True)
pg.locator('[data-k="akku"] [data-wahl]').click(); pg.wait_for_timeout(200); print([x.replace('\n',' ') for x in pg.locator('#haListe .devbtn').all_inner_texts()]); pg.fill('#haFilter','ladeleist'); pg.wait_for_timeout(200); pg.locator('#haListe .devbtn').nth(0).click(); pg.screenshot(path='m2.png'); pg.click('#haJa'); pg.wait_for_timeout(600); print(LISTE(pg)[1].replace('\n',' | ')); pg.click('[data-dreh]'); print('gedreht',LISTE(pg)[1].split('\n')[1]); pg.click('[data-dreh]'); pg.wait_for_timeout(3500)
pg.click('#haJa'); pg.wait_for_timeout(1500); print('weiter zu',pg.inner_text('#wzNr'),pg.inner_text('#wzM')[:200])
# C) power_config: umgedreht und getrennte Sensoren, HA-Hilfssensor fehlt; alte Netzform 2025.12
C(werte={'sensor.laden':W('0.5','kW','Laden'),'sensor.entladen':W('0',n='Entladen')},prefs={'energy_sources':[{'type':'grid','flow_from':[],'flow_to':[],'power':[{'stat_rate':'sensor.hausanschluss_leistung'}]},{'type':'battery','power_config':{'stat_rate_from':'sensor.entladen','stat_rate_to':'sensor.laden'}},{'type':'battery','stat_rate':'sensor.gibtsnicht','power_config':{'stat_rate_inverted':'sensor.hub1_akku'}},{'type':'solar','stat_energy_from':'x:y','stat_rate':'tibber:abc'},{'type':'gas','stat_rate':'sensor.tv'}]}); pg=seite('[]'); print('C',bis(pg)); 
# D) Netz nicht in HA, Smart Meter im WLAN; Shelly mit Solar nicht doppelt
hans(); C(prefs={'energy_sources':[x for x in json.loads(json.dumps([{'type':'solar','stat_rate':'sensor.hub2_solar'},{'type':'battery','stat_rate':'sensor.hub1_akku'}]))]}); pg=seite("[{ip:'192.168.1.65',sn:'',product:'',meter:true},{ip:'192.168.1.51',sn:'',product:'',meter:false,art:'shellypv',modell:'S3PL-00112EU',roh:'{\"apower\":30}'}]"); print('D',bis(pg)); pg.click('#haJa'); pg.wait_for_timeout(1000); print(pg.inner_text('#wzNr'),pg.inner_text('#msListe').replace('\n',' | ')); pg.click('#msWeiter'); pg.wait_for_timeout(300); pg.click('#wzFertig'); pg.wait_for_timeout(4000); print(pg.ev('JSON.stringify([last.properties,lastMeter,cfg.meterIp])'),pg.err)
# E) HA nicht gefunden, Adresse von Hand; Abbruch
pg=seite('[]',has='[]'); pg.click('#btnHa'); pg.wait_for_timeout(700); pg.screenshot(path='m3.png'); print('E',pg.inner_text('#haP')); pg.fill('#haAdr','1.2.3.4'); pg.press('#haAdr','Enter'); pg.wait_for_timeout(700); print('immer noch',pg.is_visible('#haForm')); pg.fill('#haAdr','192.168.1.5'); pg.press('#haAdr','Enter'); pg.wait_for_timeout(700); pg.click('#haJa'); pg.wait_for_timeout(600); pg.screenshot(path='m4.png'); print(pg.inner_text('#haListe'),pg.inner_text('#haHint')); pg.click('#haZurueck'); pg.wait_for_timeout(1500); print(pg.inner_text('#wzNr'),pg.ev('wizStufe'),pg.err)
# F) Speicher direkt da: HA wird nicht angeboten, der Verweis bleibt
pg=seite("[{ip:'192.168.1.21',sn:'A1',product:'solarFlow2400Pro'}]"); print('F',pg.locator('[data-ha]').count(),pg.is_visible('#btnHa'),pg.ev("wizNachSp()"))
# G) Sprachen
hans()
for o in ['de-DE','ru-RU','en-GB','fr-FR','es-ES']:
    pg=seite('[]',o,farbe='light' if o=='de-DE' else 'dark'); bis(pg); pg.screenshot(path=f's_{o}.png')
