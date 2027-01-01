for o in ['de-DE','en-GB','fr-FR','ru-RU','es-ES']:
    pg=seite('[]',o,farbe='light' if o=='en-GB' else 'dark'); pg.locator('nav.tabs button').nth(2).click(); pg.evaluate("document.querySelector('#glSuche').scrollIntoView()"); pg.evaluate("scrollBy(0,-40)"); pg.wait_for_timeout(300); pg.screenshot(path=f'l_{o[:2]}.png')
    print(o,pg.evaluate("document.documentElement.scrollWidth"),pg.err)
    if o=='de-DE':
        pg.locator('#glOrt summary').nth(1).click(); pg.locator('#glOrt summary').nth(3).click(); pg.wait_for_timeout(200); pg.screenshot(path='l_auf.png'); 
        pg.locator('#glOrt summary').nth(3).scroll_into_view_if_needed(); pg.evaluate("scrollBy(0,350)"); pg.wait_for_timeout(200); pg.screenshot(path='l_auf2.png')
        for q in ['B2500','shelly 3em','800 plus','zendure hub','solarflow 2400ac+','venus e','xyz','anker','Zendure – SolarFlow 800','h3 smart','smart meter d0','hybrid']:
            pg.fill('#glSuche',q); print(q,'→',[x.replace('\n',' | ') for x in pg.locator('#glOrt .gltr').all_inner_texts()][:5])
            if q=='shelly 3em': pg.evaluate("document.querySelector('#glSuche').scrollIntoView();scrollBy(0,-40)"); pg.wait_for_timeout(200); pg.screenshot(path='l_such.png')
        pg.fill('#glSuche','Deye X1'); pg.evaluate("document.querySelector('#lnkMail').addEventListener('click',e=>e.preventDefault())"); pg.click('#glNach'); print(pg.evaluate("decodeURIComponent(document.querySelector('#lnkMail').href)"))
        pg.fill('#glSuche',''); pg.ev("setLang('en')"); print(pg.locator('#glOrt summary').all_inner_texts())
        print([pg.ev("ungeprueft({product:'%s'})"%x) for x in ['solarFlow800Plus','solarFlow4000MixPro','solarFlow3000MixAC+','Anker Solarbank Max AC','Anker Power Dock','Marstek Venus E 3.0','Solakon ONE','Home Assistant']])
