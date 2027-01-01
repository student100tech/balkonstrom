# H3 Smart nachgestellt: antwortet nur unter 247, eine Verbindung zugleich. argv: Port Modell AkkuZustand(-1=Fehler) SoC Watt
import socket,struct,sys,threading
STUMM='stumm' in sys.argv; BELEGT='belegt' in sys.argv; TRAEGE='traege' in sys.argv   # traege: jede fremde Frage beschaeftigt ihn 1,5 s, auch nach dem Auflegen
import time
# keinname: 30000 mit Fehler; ohne39: kennt die Fox-Werte nicht
P,M,Z,S,W=int(sys.argv[1]),sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),int(sys.argv[5])
R={}; t=M.encode().ljust(30,b'\0')
for i in range(15): R[30000+i]=t[2*i]<<8|t[2*i+1]
if Z>=0: R[37002]=Z; R[37700]=0
if S>=0: R[37612]=S
if 'keinname' in sys.argv:
    for i in range(15): del R[30000+i]
def i32(a,v): v&=0xffffffff; R[a]=v>>16; R[a+1]=v&65535
i32(39134,W); i32(39237,0)
for k,v in enumerate([1200,900,0,0]): i32(39279+2*k,v)
if 'ohne39' in sys.argv: R={a:v for a,v in R.items() if a<39000}
s=socket.socket(); s.setsockopt(1,2,1); s.bind(('127.0.0.1',P)); s.listen(4)
while 1:
    c,_=s.accept()
    if BELEGT: c.close(); continue
    try:
        while 1:
            q=c.recv(12)
            if len(q)<12: break
            tid,_,_,u,f,a,n=struct.unpack('>HHHBBHH',q)
            if TRAEGE and (u!=247 or f!=3 or any(a+i not in R for i in range(n))): time.sleep(1.5); continue
            if u!=247: continue
            if STUMM and (f!=3 or any(a+i not in R for i in range(n))): continue
            if f!=3 or any(a+i not in R for i in range(n)): c.sendall(struct.pack('>HHHBBB',tid,0,3,u,f|128,2)); continue
            c.sendall(struct.pack('>HHHBBB',tid,0,3+2*n,u,f,2*n)+b''.join(struct.pack('>H',R[a+i]) for i in range(n)))
    except OSError: pass
    c.close()
