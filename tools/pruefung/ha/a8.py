# Fox H3 Smart als Solarquelle: Einrichtung, Werte, Geraeteliste, Bericht
F="[{ip:'192.168.1.21',sn:'A1',product:'solarFlow2400Pro'},{ip:'192.168.1.80',sn:'',product:'',meter:false,art:'shellypv',modell:'Fox Modbus',unit:247,roh:'{\"modell\":\"H3-10.0-SMART\",\"r37002\":0,\"r37612\":0,\"r39134\":2050}'}]"
pg=seite(F); pg.evaluate("Capacitor.Plugins.Discovery.foxwr=async o=>{window.FR=(window.FR||[]).concat(o.pruefen);return {r39134:2050}};1")
print([x.replace('\n',' ') for x in pg.locator('#findResult .devbtn').all_inner_texts()]); pg.screenshot(path='f0.png')
for i in range(8):
    if pg.is_visible('#msListe'): print('Liste',pg.inner_text('#msListe').replace('\n',' | ')); pg.screenshot(path='f1.png',full_page=True)
    bb=[x for x in ['#wz1Weiter','#wz2Weiter','#spWeiter','#msWeiter','#wzFertig'] if pg.locator(x).count() and pg.is_visible(x)]
    if not bb:
        k=[(x.get_attribute('id'),x.inner_text()) for x in pg.locator('#setup button:visible').all()]; print(pg.inner_text('#wzNr') if pg.is_visible('#wzNr') else '-',k[:12])
        w=[x for x,t in k if x and t.strip().startswith('Weiter')]
        if not w: break
        bb=['#'+w[0]]
    print('->',bb[0]); pg.click(bb[0]); pg.wait_for_timeout(900)
pg.wait_for_timeout(13000); print(pg.ev('JSON.stringify([cfg.sh,shStand])'),pg.evaluate('window.FR')); pg.screenshot(path='f2.png')
print('\n'.join(pg.ev("foxWrZeilen({modell:'H3-10.0-SMART',r39134:2050,r39279:1200,r39281:900,r39283:0,r39285:0,r37002:0,r37612:0,r39237:4294967286})")))
print(pg.err)
# Bericht, auch wenn die Suche ihn gerade nicht findet
pg.evaluate("Capacitor.Plugins.Discovery.modbus=async o=>{window.MO=o;return {ip:o.ip,unit:o.unit,blocks:[],foxwr:{modell:'H3-10.0-SMART',r39134:2050,r39279:1200,r39281:900,r39283:0,r39285:0,r37002:0,r37612:0,r37700:0,r39237:0}}};1")
for weg in [0,1]:
    if weg: pg.evaluate("DEVS=DEVS.slice(0,1)")
    pg.ev('runDiagnose()'); pg.wait_for_timeout(9000); d=pg.input_value('#diagOut'); i=d.find('== Fox Modbus'); print('Bericht',pg.evaluate('MO'),d[i:i+700])
# Port 502 offen, aber nicht erkannt: steht im Bericht
pg.evaluate("""const D=Capacitor.Plugins.Discovery, alt=D.search; D.search=async o=>({...await alt(o),port502:{'192.168.1.80':'legt sofort wieder auf'}});1""")
pg.ev('runDiagnose()'); pg.wait_for_timeout(9000); print([z for z in pg.input_value('#diagOut').split('\n') if '502' in z],pg.err)
pg.ev('runNetz()'); pg.wait_for_timeout(3500); print([z for z in pg.input_value('#netzOut').split('\n') if 'Home Assistant' in z or 'FAZIT' in z or '502' in z],pg.err)
