def fertig(pg): pg.click('#wzFertig'); pg.wait_for_timeout(4500)
TX={f'text.pv_monitor_pv_quelle_{f}':'esphome' for f in ['solar','akku','ladestand','netz']}
# 1) Hans ganz durch, mit Display
hans(); C(text=TX,log=[],werte={k:W('','') for k in TX}); pg=seite('[]'); pg.click('.devbtn[data-ha]'); pg.wait_for_timeout(400); anmelden(pg); pg.click('#haJa'); pg.wait_for_timeout(1500); fertig(pg)
print('1 Display',{x['target']['entity_id'][26:]:x['service_data']['value'] for x in C()['log'] if isinstance(x,dict)}); print(pg.ev("boardKonfig().zeile"))
# 2) Neustart der App, Werte kommen wieder; Zugang widerrufen -> Meldung -> neu anmelden, Auswahl bleibt
pg.reload(); pg.wait_for_timeout(2500); print('2 Neustart',pg.ev('JSON.stringify(last.properties)'),pg.inner_text('#msg'))
C(zugang={},kurz={},zu=1); pg.wait_for_timeout(9000); print('widerrufen:',pg.inner_text('#msg')); pg.click('#msgFind'); pg.wait_for_timeout(500); print(pg.inner_text('#wzHa')[:160]); pg.screenshot(path='k1.png'); anmelden(pg); print(pg.inner_text('#haH'),LISTE(pg)[1].split('\n')[1]); pg.click('#haJa'); pg.wait_for_timeout(800); fertig(pg); print('wieder',pg.ev('last.properties.electricLevel'),pg.inner_text('#msg'))
# 3) HA aus
C(tot=True,zu=1); pg.wait_for_timeout(22000); print('3 aus:',pg.inner_text('#msg')); pg.screenshot(path='k2.png'); C(tot=False); pg.wait_for_timeout(16000); print('wieder da:',repr(pg.inner_text('#msg')))
# 4) Neue Adresse
pg.evaluate("window.HAS=[{ip:'192.168.1.77',url:'http://localhost:8123',uuid:'u1'}]"); pg.ev('haVerloren()'); pg.wait_for_timeout(2500); print('4 umgezogen',pg.ev('JSON.stringify([cfg.ip,haZ.url,last.properties.electricLevel])'))
# 5) Einrichtung wiederholen: HA vorgewählt, dann Zendure statt HA -> Zugang weg
pg.evaluate("DEVS=[{ip:'192.168.1.21',sn:'A1',product:'solarFlow2400Pro'}]"); pg.evaluate("document.getElementById('neuBox').hidden=true"); pg.ev('wizSuchen()'); pg.wait_for_timeout(1500); print('5',[ (x.inner_text().replace('\n',' '),'an' in x.get_attribute('class')) for x in pg.locator('#findResult .devbtn').all()]); pg.locator('#findResult .devbtn').nth(1).click(); print([('an' in x.get_attribute('class').split()) for x in pg.locator('#findResult .devbtn').all()]); pg.click('#findWeiter'); pg.wait_for_timeout(800); print(pg.ev('JSON.stringify([cfg.ip,haZ])'),'Zugänge',len(C()['zugang'])); print(pg.err)
# 6) Bericht
