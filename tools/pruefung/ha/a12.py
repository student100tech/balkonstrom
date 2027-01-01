# Einstellungen fuers Display: Firmware bis 2027-01-01 kennt Home Assistant noch nicht, dann darf es weder uebertragen noch angezeigt werden
hans(); pg=seite('[]'); pg.click('.devbtn[data-ha]'); pg.wait_for_timeout(800); anmelden(pg); pg.ev("haFertig()"); pg.wait_for_timeout(500)
for nr in (0,2027010101,2027010201): print(nr,pg.ev(f"(()=>{{monFw={f'{{nr:{nr}}}' if nr else 'null'};const b=boardKonfig();return b.zeile+' | '+b.liste.join(' | ')}})()"))
print(pg.err)
