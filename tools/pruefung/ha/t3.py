import socket,subprocess,time,json,struct,random
from google.protobuf import descriptor_pb2 as D, descriptor_pool as P, message_factory as M
F=D.FieldDescriptorProto; f=D.FileDescriptorProto(name='a.proto',syntax='proto3')
T={'s':F.TYPE_STRING,'u':F.TYPE_UINT32,'f':F.TYPE_FIXED32,'b':F.TYPE_BOOL}
def msg(n,**k):
    m=f.message_type.add(name=n)
    for x,(nr,t) in k.items(): m.field.add(name=x,number=nr,type=T[t],label=1)
msg('Hello',client_info=(1,'s'),api_version_major=(2,'u'),api_version_minor=(3,'u')); msg('HelloR',major=(1,'u'),minor=(2,'u'),server_info=(3,'s'),name=(4,'s'))
msg('Info',name=(2,'s'),mac_address=(3,'s'),esphome_version=(4,'s'),model=(6,'s'),project_name=(8,'s'),project_version=(9,'s'),manufacturer=(12,'s'),friendly_name=(13,'s'))
msg('Text',object_id=(1,'s'),key=(2,'f'),name=(3,'s'),entity_category=(7,'u'),min_length=(8,'u'),max_length=(9,'u')); msg('TextS',key=(1,'f'),state=(2,'s'),missing=(3,'b')); msg('TextC',key=(1,'f'),state=(2,'s'),device_id=(3,'u'))
msg('Sub',entity_id=(1,'s'),attribute=(2,'s'),once=(3,'b')); msg('St',entity_id=(1,'s'),state=(2,'s'),attribute=(3,'s')); msg('Leer')
pool=P.DescriptorPool(); pool.Add(f); C={x.name:M.GetMessageClass(pool.FindMessageTypeByName(x.name)) for x in f.message_type}
ART={2:'HelloR',10:'Info',97:'Text',98:'TextS',39:'Sub',19:'Leer',8:'Leer',6:'Leer',4:'Leer'}
p=subprocess.Popen(['./disp','6053'],stdin=-1,stdout=-1,stderr=subprocess.STDOUT,text=True); print(p.stdout.readline().strip())
def var(x):
    b=b''
    while x>127: b+=bytes([x&127|128]); x>>=7
    return b+bytes([x])
class HA:
    def __init__(s): s.c=socket.create_connection(('127.0.0.1',6053)); s.c.settimeout(2); s.b=b''
    def raus(s,art,m): d=m.SerializeToString(); s.c.sendall(b'\0'+var(len(d))+var(art)+d)
    def rein(s,n=1,zeit=.4):
        aus=[]; s.c.settimeout(zeit)
        while len(aus)<n:
            r=s.eins()
            if r: aus.append(r); continue
            try: d=s.c.recv(4096)
            except socket.timeout: break
            if not d: aus.append('zu'); break
            s.b+=d
        return aus
    def eins(s):
        b=s.b; 
        if not b: return
        assert b[0]==0; i=1; z=[]
        for _ in 2*[0]:
            x=sh=0
            while 1:
                if i>=len(b): return
                x|=(b[i]&127)<<sh; sh+=7; i+=1
                if b[i-1]<128: break
            z.append(x)
        if len(b)<i+z[0]: return
        m=C[ART[z[1]]](); m.ParseFromString(b[i:i+z[0]]); s.b=b[i+z[0]:]; return z[1],m
def w(): p.stdin.write('w'); p.stdin.flush(); return json.loads(p.stdout.readline().replace('nan','null'))
def auf():
    h=HA(); h.raus(1,C['Hello'](client_info='Home Assistant 2026.12.4',api_version_major=1,api_version_minor=14)); r=h.rein()[0]; assert r[0]==2 and r[1].major==1
    h.raus(9,C['Leer']()); i=h.rein()[0][1]; h.raus(11,C['Leer']()); l=h.rein(5); assert [x[0] for x in l]==[97]*4+[19]; h.raus(20,C['Leer']()); h.fs=h.rein(4); h.raus(38,C['Leer']()); return h,i,l
h,i,l=auf(); print(str(i).replace('\n',' ')); print([(x[1].object_id,x[1].name,hex(x[1].key),x[1].max_length) for x in l[:4]])
assert h.rein(1)==[]
K=[x[1].key for x in l[:4]]
def setz(k,t): h.raus(99,C['TextC'](key=k,state=t)); return [(a,(m.entity_id if a==39 else m.state)) for a,m in h.rein(9)]
print(setz(K[0],'sensor.hub1_solar*1000;sensor.hub2_solar')); print(setz(K[1],'sensor.hub1_akku;sensor.hub2_akku')); print(setz(K[2],'sensor.hub1_soc@3.84;sensor.hub2_soc@3.84')); print(setz(K[3],'sensor.haus'))
def st(**k):
    for a,b in k.items(): h.raus(40,C['St'](entity_id='sun.sun' if a=='sonne' else 'sensor.'+a,state=b))
    time.sleep(.15)
st(hub1_solar='0.42',hub2_solar='380',hub1_akku='-240'); print('halb',w()['ok']); st(hub2_akku='-160',hub1_soc='60',hub2_soc='71',haus='-35',sonne='above_horizon'); print('voll',w())
st(hub1_akku='unavailable'); time.sleep(3); print('Akku fehlt',w()); st(hub1_akku='300'); print('wieder',w())
st(hub1_solar='unavailable'); print('Tag ohne Solar',w()); st(sonne='below_horizon',hub2_solar='unknown'); print('Nacht',w())
h.raus(40,C['St'](entity_id='sensor.viel',state='x'*3000)); h.raus(7,C['Leer']()); print('zu lang, Ping',h.rein()[0][0]); print('langer Text',len(setz(K[3],'sensor.'+'a'*240)[-1][1]),w()['netz']); setz(K[3],'sensor.haus')
h.raus(5,C['Leer']()); print('trennen',[x if x=='zu' else x[0] for x in h.rein(2)]); time.sleep(.2); print('getrennt',w()['ok'])
h,i,l=auf(); print('neu verbunden',[x[1].state for x in h.fs],[m.entity_id for a,m in h.rein(9)]); h.c.close(); time.sleep(.2)
q=socket.create_connection(('127.0.0.1',6053)); q.sendall(b'\x01\x00\x00'); q.settimeout(2); print('verschluesselt',q.recv(9)); p.stdin.close(); print(p.wait(3),p.stdout.read())
