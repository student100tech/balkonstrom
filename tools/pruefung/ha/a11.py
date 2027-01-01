# Nach dem Abwaehlen eines Hubs darf die Kapazitaet nicht die beider Hubs bleiben; wieder anwaehlen stellt sie her
hans(); pg=seite('[]'); pg.click('.devbtn[data-ha]'); pg.wait_for_timeout(800); anmelden(pg)
def wahl(k,*ids):
    pg.locator(f'#haListe [data-k="{k}"] [data-wahl]').click(); pg.wait_for_timeout(300)
    for i in ids: pg.locator(f'#haListe .devbtn[data-id="{i}"]').click(); pg.wait_for_timeout(100)
    pg.click('#haJa'); pg.wait_for_timeout(400)
def fertig(n): print(n,pg.ev("(()=>{haFertig();return JSON.stringify([haZ.wh,haZ.z.akku.length,haZ.z.soc.map(x=>x.g)])})()"),pg.err); pg.ev("haSeite({ip:haZ.ip,url:haZ.url,uuid:haZ.uuid})"); pg.wait_for_timeout(1500)
fertig('beide'); wahl('akku','sensor.hub2_akku'); wahl('soc','sensor.hub2_soc'); fertig('nur Hub 1')
wahl('soc','sensor.hub2_soc'); wahl('akku','sensor.hub2_akku'); fertig('wieder beide')
