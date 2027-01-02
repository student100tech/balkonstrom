# Stellt EcoFlow (502), AECC (8080), Indevolt (8080) und SunEnergyXT (80) nach. Aufruf: fremd_srv.py art Port [stoer]
# AECC: nur EINE Verbindung, Antwort in Stücken; mit „stoer“ schweigt er auf jede vierte Frage und antwortet verspätet.
import json,socket,struct,sys,threading,time
from http.server import BaseHTTPRequestHandler,HTTPServer
art,port=sys.argv[1],int(sys.argv[2]); stoer='stoer' in sys.argv; import os; WIRT=os.environ.get('WIRT','')
if art=='eco':
    R={}
    def f(a,*v):
        for i,x in enumerate(v): R[a+2*i],R[a+2*i+1]=struct.unpack('>HH',struct.pack('>f',x))
    def t(a,s):
        for i in range(8): R[a+i]=int.from_bytes(s.encode().ljust(16,b'\0')[2*i:2*i+2],'big')
    t(40004,'ES21ZAB1234567'); t(40015,'EcoFlow'); f(40519,640,-90,900,350); R[40527]=57; f(48453,300,250,200,150); R[40552],R[40553]=0,5024; R[48705],R[48706]=10,100; R[44097]=1
    def kunde(c):
        try:
            while True:
                q=c.recv(12)
                if len(q)<12: return
                a,n=struct.unpack('>HH',q[8:12]); ok=q[7]==3 and all(i in R for i in range(a,a+n))
                if q[7] not in (3,4): print('!!! SCHREIBT',q.hex(),flush=True)
                d=bytes([q[7],2*n])+b''.join(R[i].to_bytes(2,'big') for i in range(a,a+n)) if ok else bytes([q[7]|128,2])
                c.sendall(q[:4]+(len(d)+1).to_bytes(2,'big')+q[6:7]+d)
        except OSError: pass
        finally: c.close()
    s=socket.create_server((WIRT,port)); 
    while True: threading.Thread(target=kunde,args=(s.accept()[0],),daemon=True).start()
elif art=='aecc':
    belegt=threading.Lock(); N=[0,0]
    def kunde(c):
        N[1]+=1; print('Verbindung',N[1],flush=True)
        if not belegt.acquire(blocking=False): print('belegt',flush=True); time.sleep(6); c.close(); return
        try:
            b=b''
            while True:
                x=c.recv(500)
                if not x: return
                b+=x
                while b'\n' in b:
                    z,b=b.split(b'\n',1)
                    try: q=json.loads(z)
                    except ValueError: print('!!! kein JSON',z[:60],flush=True); continue
                    if 'Set' in q: print('!!! SCHREIBT',flush=True)
                    N[0]+=1; a=json.dumps({"Response":q["Get"],"SerialNumber":q["SerialNumber"],"Target":"HA","Storage_list":[{"StorageSN":"SIM}1\"{","BatterySoc":44}],"SSumInfoList":{"MeterTotalActivePower":25,"TotalPVPower":225,"AverageBatteryAverageSOC":14,"TotalGridOutputPower":-225,"TotalBackUpPower":0}},indent=1).encode()+b'\n'
                    if stoer and N[0]%4==0: threading.Timer(7,lambda a=a:c.sendall(a)).start(); continue
                    c.sendall(a[:150]); time.sleep(.05); c.sendall(a[150:])
        except OSError: pass
        finally: belegt.release(); c.close()
    s=socket.create_server((WIRT,port))
    while True: threading.Thread(target=kunde,args=(s.accept()[0],),daemon=True).start()
else:
    class H(BaseHTTPRequestHandler):
        protocol_version='HTTP/1.1'
        def log_message(s,*a): pass
        def aus(s,d,c=200): b=json.dumps(d).encode(); s.send_response(c); s.send_header('Content-Length',str(len(b))); s.end_headers(); s.wfile.write(b)
        def do_GET(s):
            if art=='ind' and s.path=='/rpc/Sys.GetConfig': s.aus({"device":{"type":"CMS-SF2000","sn":"SF1234567890","fw":"CMS_1.4","f_ver":"1"}})
            elif art=='sun' and s.path=='/read': s.aus({"state":{"reported":{"SN":"TBe072a1edb090","PK":1,"ST":1,"PV":620,"PV1":160,"PV2":155,"PV3":150,"PV4":155,"OP":300,"GP":300,"LP":0,"BP":310,"SC":54,"SC0":54,"ON":2,"SI":10,"SA":100,"IP":"192.168.1.102"}}})
            else: s.aus({},404)
        def do_POST(s):
            n=int(s.headers.get('Content-Length',0)); s.rfile.read(n)
            if 'SetData' in s.path or s.path=='/write': print('!!! SCHREIBT',flush=True)
            if art=='ind' and 'GetData' in s.path: s.aus({"1501":480,"1664":240,"1665":240,"1666":0,"1667":0,"2101":0,"2108":610,"667":0,"6000":150,"6001":1002,"6002":63,"6105":10,"142":5.4,"11005":31.5})
            else: s.aus({},404)
    HTTPServer((WIRT,port),H).serve_forever()
