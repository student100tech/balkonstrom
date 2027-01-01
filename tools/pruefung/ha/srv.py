# Nachgestelltes Home Assistant: Anmeldung, WebSocket, Energie-Einstellungen, Werte. Steuerung über /__ctl (POST JSON)
import socket,threading,json,hashlib,base64,struct,sys,time,urllib.parse as U,secrets
PORT=int(sys.argv[1]); L=threading.RLock()
Z=dict(version='2026.12.4',prefs={'energy_sources':[],'device_consumption':[]},werte={},zugang={},kurz={},codes={},log=[],lauf=1800,stumm=False,text={},abos=[],liste=False,tot=False)
UUID='3f2a9c'
def les(c,n):
    b=b''
    while len(b)<n:
        d=c.recv(n-len(b))
        if not d: raise EOFError
        b+=d
    return b
class WS:
    def __init__(s,c): s.c=c; s.l=threading.Lock()
    def raus(s,o,art=1):
        d=(json.dumps(o) if not isinstance(o,(str,bytes)) else o); d=d if isinstance(d,bytes) else d.encode()
        # große Nachrichten in zwei Stücken, so wie es ein Proxy davor machen darf
        with s.l:
            st=[d] if len(d)<70000 else [d[:50000],d[50000:]]
            for i,x in enumerate(st):
                k=bytes([(0x80 if i==len(st)-1 else 0)|(art if i==0 else 0)]); n=len(x)
                k+=bytes([n]) if n<126 else b'\x7e'+struct.pack('>H',n) if n<65536 else b'\x7f'+struct.pack('>Q',n)
                s.c.sendall(k+x)
    def rein(s):
        while 1:
            a,b=les(s.c,2); n=b&127; assert b&128,'nicht maskiert'
            if n==126: n=struct.unpack('>H',les(s.c,2))[0]
            elif n==127: n=struct.unpack('>Q',les(s.c,8))[0]
            m=les(s.c,4); d=bytes(x^m[i&3] for i,x in enumerate(les(s.c,n)))
            if a&15==8: raise EOFError
            if a&15==10: Z['log'].append('pong'); continue
            return json.loads(d)
def zust(i): w=Z['werte'][i]; return {'s':w['s'],'a':w['a'],'c':'x','lc':1.0}
def wsock(c,kopf):
    k=kopf['sec-websocket-key']; c.sendall(('HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: '+base64.b64encode(hashlib.sha1((k+'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').encode()).digest()).decode()+'\r\n\r\n').encode())
    w=WS(c); w.raus({'type':'auth_required','ha_version':Z['version']}); m=w.rein(); t=m.get('access_token')
    if Z['kurz'].get(t,0)<time.time(): w.raus({'type':'auth_invalid','message':'Invalid access token or password'}); return
    w.raus({'type':'auth_ok','ha_version':Z['version']}); letzte=0; w.raus(b'',9)
    while 1:
        m=w.rein(); assert m['id']>letzte,'Nummer nicht steigend'; letzte=m['id']; Z['log'].append(m['type']); e=lambda r,ok=True: w.raus(dict(id=m['id'],type='result',success=ok,**({'result':r} if ok else {'error':{'code':'x'}})))
        with L:
            if m['type']=='ping': w.raus({'id':m['id'],'type':'pong'})
            elif m['type']=='energy/get_prefs': e(Z['prefs'],Z['prefs'] is not None)
            elif m['type']=='get_states': e([{'entity_id':i,'state':x['s'],'attributes':x['a'],'last_changed':'2027','context':{}} for i,x in Z['werte'].items()])
            elif m['type']=='subscribe_entities':
                ids=m['entity_ids']; e(None); ev={'id':m['id'],'type':'event','event':{'a':{i:zust(i) for i in ids if i in Z['werte']}}}; w.raus([ev] if Z['liste'] else ev); Z['abos'].append((w,m['id'],ids))
            elif m['type']=='config/entity_registry/list_for_display': e({'entity_categories':{},'entities':[{'ei':i,'pl':p} for i,p in Z['text'].items()]})
            elif m['type']=='call_service': Z['log'].append(m); e({'context':{}})
            else: e(None,False)
def setz(neu):
    for i,s in neu.items():
        alt=Z['werte'].get(i)
        if s is None:
            Z['werte'].pop(i,None); ev={'r':[i]}
        elif alt is None: Z['werte'][i]={'s':s['s'],'a':s['a']}; ev={'a':{i:zust(i)}}
        else: alt['s']=s if isinstance(s,str) else s['s']; ev={'c':{i:{'+':{'s':alt['s'],'lc':2.0}}}}
        for a in list(Z['abos']):
            if i in a[2]:
                try: a[0].raus({'id':a[1],'type':'event','event':ev})
                except OSError: Z['abos'].remove(a)
def antw(c,st,b,art='application/json',mehr=''):
    b=b if isinstance(b,bytes) else b.encode(); c.sendall(f'HTTP/1.1 {st} X\r\nContent-Type: {art}\r\nContent-Length: {len(b)}\r\n{mehr}Connection: close\r\n\r\n'.encode()+b)
def eins(c):
    try:
        b=b''
        while b'\r\n\r\n' not in b:
            d=c.recv(4096)
            if not d: return
            b+=d
        k,_,rest=b.partition(b'\r\n\r\n'); z=k.decode().split('\r\n'); m,pf,_=z[0].split(' '); H={x.split(':',1)[0].lower():x.split(':',1)[1].strip() for x in z[1:]}
        n=int(H.get('content-length',0)); rest+=les(c,n-len(rest)) if n>len(rest) else b''; u=U.urlsplit(pf); q=dict(U.parse_qsl(u.query))
        if u.path=='/__ctl':
            j=json.loads(rest); 
            with L:
                if 'werte' in j: setz(j.pop('werte'))
                if j.pop('zu',0):
                    for a in Z['abos']:
                        try: a[0].c.shutdown(2)
                        except OSError: pass
                    Z['abos']=[]
                Z.update(j); r=json.dumps({x:Z[x] for x in ('log','zugang','kurz')})
            return antw(c,200,r)
        if Z['tot']: time.sleep(20); return
        if u.path=='/manifest.json': return antw(c,200,'{"name":"Home Assistant","short_name":"Home Assistant"}')
        if u.path=='/auth/authorize':
            assert q['response_type']=='code' and q['redirect_uri'].startswith(q['client_id']),q
            code=secrets.token_hex(16); Z['codes'][code]=q['client_id']; ziel=q['redirect_uri']+'?code='+code+'&state='+U.quote(q['state'])+'&storeToken=true'
            return antw(c,200,f'<html><body style="font:16px sans-serif;padding:30px"><h2>Home Assistant</h2><p>{U.urlsplit(q["client_id"]).netloc} Zugriff geben</p><input placeholder=Benutzername><br><br><a id=ja href="{ziel}">Anmelden</a></body></html>','text/html')
        if u.path=='/auth/token':
            f=dict(U.parse_qsl(rest.decode()))
            if f['grant_type']=='authorization_code':
                if Z['codes'].pop(f['code'],None)!=f['client_id']: return antw(c,400,'{"error":"invalid_request"}')
                r=secrets.token_hex(64); Z['zugang'][r]=f['client_id']
            else:
                r=f['refresh_token']
                if Z['zugang'].get(r)!=f['client_id']: return antw(c,400,'{"error":"invalid_grant"}')
            a=secrets.token_hex(60); Z['kurz'][a]=time.time()+Z['lauf']; Z['log'].append('token:'+f['grant_type'])
            o={'access_token':a,'token_type':'Bearer','expires_in':Z['lauf'],'ha_auth_provider':'homeassistant'}
            if f['grant_type']=='authorization_code': o['refresh_token']=r
            return antw(c,200,json.dumps(o))
        if u.path=='/auth/revoke': Z['zugang'].pop(dict(U.parse_qsl(rest.decode())).get('token'),None); return antw(c,200,'')
        if u.path=='/api/websocket': return wsock(c,H)
        antw(c,404,'')
    except (EOFError,OSError): pass
    except Exception as e: Z['log'].append('FEHLER '+repr(e)); print('FEHLER',repr(e),flush=True)
    finally: c.close()
s=socket.socket(); s.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1); s.bind(('0.0.0.0',PORT)); s.listen(50)
while 1: threading.Thread(target=eins,args=(s.accept()[0],),daemon=True).start()
