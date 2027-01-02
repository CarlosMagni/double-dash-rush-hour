#!/usr/bin/env python3
"""Laps for the 7 bots of the server on fan courses, computed by game/src/route.h: the same code as in the game.
  uv run --with numpy python game/tools/fan_courses.py fans FOLDER_OF_ZIPS OUTPUT    one .lap per usable course, and why the others are left out
  uv run --with numpy python game/tools/fan_courses.py compare FOLDER_OF_ARCS        compares with the recorded laps of the original courses"""
import json,sys,os,re,glob,struct,zipfile,hashlib,ctypes,subprocess,tempfile,numpy as np
from multiprocessing import Pool
B=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); ORIGINAL=B+'/build/disc/files/Course'
HOST='''#include <math.h>
typedef unsigned char u8; typedef unsigned short u16; typedef short s16; typedef unsigned u32; typedef float f32; typedef struct { s16 x, y, z; u8 left, right; } Point;
static f32 root(f32 x) { return x > 0 ? sqrtf(x) : 0; }
#ifdef TUNING
f32 R[6]; 
#define TOP R[0]
#define GRIP R[1]
#define THRUST R[2]
#define CANNON R[3]
#define SMOOTH ((int)R[4])
#define WIDTH R[5]
#endif
#include "route.h"
static Work w; int lap_route(const u8 *bol, const u8 *bco, Point *o, int max, int *lap) { return route(bol, bco, &w, o, max, lap); }
int points(const u8 *bol, f32 (*q)[4]) { return lapOf(bol, q, 512); } f32 ground_at(const u8 *bco, f32 x, f32 y, f32 z, int *k) { u8 a; f32 h = ground(bco, x, y, z, &a); *k = a; return h; }
u32 fingerprint(const u8 *bol) { return printOf(bol); }
'''
def lib(tuning=False):
    d=tempfile.mkdtemp(); open(d+'/h.c','w').write(HOST); subprocess.run(['cc','-O2','-shared','-Wall','-Wno-unused-function','-I'+B+'/src',*(['-DTUNING'] if tuning else []),'-o',d+'/h.so',d+'/h.c'],check=True)
    L=ctypes.CDLL(d+'/h.so'); L.ground_at.restype=ctypes.c_float; L.ground_at.argtypes=[ctypes.c_char_p]+[ctypes.c_float]*3+[ctypes.c_void_p]; L.fingerprint.restype=ctypes.c_uint32; return L
def yaz0(d):
    if d[:4]!=b'Yaz0': return d
    n=struct.unpack_from('>I',d,4)[0]; o=bytearray(); i=16
    while len(o)<n:
        c=d[i]; i+=1
        for b in range(7,-1,-1):
            if len(o)>=n: break
            if c>>b&1: o.append(d[i]); i+=1; continue
            a,e=d[i],d[i+1]; i+=2; r=((a&15)<<8|e)+1; l=a>>4
            if l: l+=2
            else: l=d[i]+18; i+=1
            for _ in range(l): o.append(o[-r])
    return bytes(o)
def rarc(d):
    u=lambda o:struct.unpack_from('>I',d,o)[0]; h=u(8); data=h+u(12); nf,of,st=u(h+8),u(h+12),u(h+20); R={}
    for i in range(nf):
        o=h+of+20*i; s=h+st+(u(o+4)&0xffffff); name=d[s:d.index(b'\0',s)].decode('latin1').lower()
        if d[o+4]&1: R[name[name.rfind('.'):]]=d[data+u(o+8):data+u(o+8)+u(o+12)]
    return R['.bol'],R['.bco']
def read(f):   # (bol, bco, hash of the course as DDD computes it)
    if f.endswith('.zip'): z=zipfile.ZipFile(f); d=z.read(next(x for x in z.namelist() if x.endswith('track.arc')))
    else: d=open(f,'rb').read()
    d=yaz0(d); return *rarc(d),hashlib.blake2b(d,digest_size=32).digest()
def compute(L,bol,bco,most=4096):
    o=ctypes.create_string_buffer(8*most); T=ctypes.c_int(); n=L.lap_route(bol,bco,o,most,ctypes.byref(T)); a=np.frombuffer(o.raw[:8*n],np.dtype([('p','<i2',3),('g','u1',2)])); return n,T.value,a['p']*4.,a['g']*4.
def spline(p,u):
    n=len(p); i=np.floor(u).astype(int); t=(u-i)[:,None]; a,b,c,d=(p[(i+k)%n] for k in(-1,0,1,2)); return b+.5*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)))
def recorded():
    b=open(B+'/tools/loops.bin','rb').read(); nc=struct.unpack_from('>H',b,4)[0]; R={}
    for i in range(nc):
        c,n,T,o=struct.unpack_from('>4H',b,8+8*i); a=np.frombuffer(b,np.dtype([('p','>i2',3),('g','u1',2)]),n,8+8*nc+8*o); R[c]=(T,a['p']*4.,a['g']*4.)
    return R
def compare(L,V,bol,bco):
    n,T,p,g=compute(L,bol,bco); Tv,q,gv=V[bol[0x19]]
    if not n: return None
    d=np.linalg.norm(p[:,None]-q[None],axis=2); j=d.argmin(0); ec=d.min(0); r=lambda x:np.linalg.norm(np.roll(x,-1,0)-x,axis=1).sum()
    ph=(j/n-np.arange(len(q))/len(q)+.5)%1-.5; ph-=np.median(ph)
    return dict(n=n,T=T/Tv,L=r(p)/r(q),med=np.median(ec),p95=np.percentile(ec,95),y=np.median(p[j,1]-q[:,1]),y95=np.percentile(p[j,1]-q[:,1],95),ph=np.percentile(abs(ph),95)*100,g=np.median(g.sum(1)),gv=np.median(gv.sum(1)))
def start_of(bol):   # where player 1 starts: position, heading, side
    n,o=bol[0x37],struct.unpack_from('>I',bol,0x58)[0]; s=next((i for i in range(max(n,1)) if bol[o+40*i+37] in (0,255)),0); b=o+40*s; x,y,z=struct.unpack_from('>3f',bol,b); dx,_,dz=struct.unpack_from('>3h',bol,b+24); r=(dx*dx+dz*dz)**.5 or 1; return (x,y,z),(dx/r,dz/r),bol[b+36]
def check(f):
    name=os.path.basename(f)[:-4]
    try: bol,bco,h=read(f)
    except Exception as e: return name,None,f'cannot be read: {type(e).__name__} {e}',None,''
    L=lib(); n,T,p,g=compute(L,bol,bco)
    if not n: return name,h,'no closed lap',None,''
    (x,y,z),(dx,dz),side=start_of(bol); i=np.linalg.norm(p-(x,y,z),axis=1).argmin(); gap=np.linalg.norm(p[i]-(x,y,z)); t=p[(i+2)%n]-p[i-2]; way=(t[0]*dx+t[2]*dz)/(np.hypot(t[0],t[2])+.1)
    u=np.arange(0,n,n/T); m=[]; c=spline(p,u); tt=spline(p,u+.05)-c; tt=tt[:,[0,2]]/(np.linalg.norm(tt[:,[0,2]],axis=1)[:,None]+1e-3)
    for w in(-1,0,1):
        k=g[:,int(w>0)]; e=np.interp(u%n,np.arange(n+1),np.append(k,k[0]))*w; q=c.copy(); q[:,0]+=tt[:,1]*e; q[:,2]-=tt[:,0]*e; m.append(np.linalg.norm(np.roll(q,-1,0)-q,axis=1).max())
    a=ctypes.c_int(); height=np.array([v[1]-L.ground_at(bco,float(v[0]),float(v[1]+150),float(v[2]),ctypes.byref(a)) for v in c]); void=(height>900).mean(); worst=np.percentile(height[height<900],99) if (height<900).any() else 999
    r=[]
    if way<.5: r.append('route backwards, or far from the start')
    if gap>1500: r.append('route far from the start')
    if max(m)>400: r.append(f'jumps {max(m):.0f} per frame')
    if worst>250: r.append(f'route {worst:.0f} above the ground')   # the karts would float (Shroom Ridge)
    if void>.25: r.append('too much void')
    lap=dict(hash=h.hex(),laps=bol[0x18],start=[x,y,z],heading=[dx,dz],left=bool(side),frames=T,points=p.tolist())
    return name,h,', '.join(r),lap,f'lap {T/60:5.1f} s x{bol[0x18]} {n:4} points, start at {gap:5.0f} way {way:5.2f}, step {m[0]:3.0f} {m[1]:3.0f} {m[2]:3.0f}, void {100*void:2.0f} %, height {worst:4.0f}, road {np.median(g.sum(1)):4.0f}, length {np.linalg.norm(np.roll(p,-1,0)-p,axis=1).sum():.0f}'
if __name__=='__main__':
    if sys.argv[1]=='compare':
        L=lib(); V=recorded(); X=[]
        for f in sorted(glob.glob((sys.argv[2] if len(sys.argv)>2 else ORIGINAL)+'/*.arc')):
            if re.search('Mini|Award|Ending|L.arc$',f): continue
            bol,bco,_=read(f); m=compare(L,V,bol,bco); name=os.path.basename(f)[:-4]; print(f'{name:10} {L.fingerprint(bol):#010x}',' '.join(f'{k} {v:.2f}' for k,v in m.items()) if m else 'NO LAP')
            if m and name!='Luigi': X.append(m)
        print(f"{len(X)} courses: time {np.mean([m['T'] for m in X]):.3f} +- {np.std([m['T'] for m in X]):.3f} of the recorded lap, length {np.mean([m['L'] for m in X]):.3f} +- {np.std([m['L'] for m in X]):.3f}")
    if sys.argv[1]=='fans':
        seen={}
        with Pool(4) as P:
            for (name,h,why,lap,d) in P.imap(check,sorted(glob.glob(os.path.expanduser(sys.argv[2])+'/*.zip'))):
                if h in seen: why=(why+', ' if why else '')+'same as '+seen[h]
                seen.setdefault(h,name); print(f"{'LEFT OUT' if why else 'ok':8} {name[:30]:30} {d} {why}")
                if lap and not why and len(sys.argv)>3: os.makedirs(sys.argv[3],exist_ok=True); json.dump(lap,open(f'{sys.argv[3]}/{name}.lap','w'))
