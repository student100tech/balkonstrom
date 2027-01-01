# Anker Smart Meter: neben einem Zendure von selbst vorbelegt, neben einer einzelnen Solarbank nicht
AZ="{ip:'192.168.1.63',sn:'',product:'',meter:true,art:'ankerzaehler',modell:'Anker Smart Meter Gen 2'}"
Z="{ip:'192.168.1.21',sn:'A1',product:'solarFlow2400Pro'}"; S="{ip:'192.168.1.22',sn:'',product:'Anker Solarbank Max AC'}"
for name,devs in [('Zendure',f'[{Z},{AZ}]'),('Solarbank',f'[{S},{AZ}]')]:
    pg=seite(devs); pg.evaluate("Capacitor.Plugins.Discovery.ankerzaehler=async o=>{(window.AR=window.AR||[]).push(o.pruefen);return o.pruefen?{modell:'Anker Smart Meter Gen 2',r10644:-1830,r10638:-600,r10640:-600,r10642:-630,r10630:2,r10656:12345,r10664:678,r10675:0}:{r10644:-1830}};1")
    print(name,'vorbelegt:',pg.ev('cfg.meterIp'))
    pg.click('#findWeiter'); pg.wait_for_timeout(700); print(' ',pg.inner_text('#msListe').replace('\n',' | '),'| gewählt:',pg.locator('#msListe .an, #msListe [aria-pressed=true], #msListe [aria-checked=true]').all_inner_texts())
    if name=='Zendure':
        pg.screenshot(path='g1.png',full_page=True); pg.click('#msWeiter'); pg.wait_for_timeout(400); pg.click('#wzFertig'); pg.wait_for_timeout(7000)
        print(' ',pg.ev('JSON.stringify([lastMeter,zArt,zMerk])'),pg.evaluate('AR'))
        pg.evaluate("DEVS=DEVS.slice(0,1)"); pg.ev('runDiagnose()'); pg.wait_for_timeout(9000); d=pg.input_value('#diagOut'); print(d[d.find('== Anker'):][:520])
    print(' Hinweis:',pg.ev("$('msHinweis').hidden ? '' : $('msHinweis').textContent"),pg.err)
