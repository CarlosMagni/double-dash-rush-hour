#!/usr/bin/env python3
"""Grafts src/*.c into a COPY of the boot.dol of Double Dash Deluxe 1.0-beta.95 (European disc). The disc itself stays untouched: DDD checks its hashes.
build_online.py <original boot.dol> <out.dol>. Called by rush-hour.py. Most of the code goes to MEM2, the hooks are written after Patcher::Run (online_boot.c)."""
import sys,os,re,struct,subprocess,glob,zlib
B=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
T=B+'/build/obj'; os.makedirs(T,exist_ok=True)
A=[x for x in sys.argv[1:] if x[0]!='-']; SRC,OUT=A
Z=['uv','run','-q','--no-project','--with','ziglang==0.17.1','python','-m','ziglang']
def sh(*a):
    r=subprocess.run(a,capture_output=True,text=True)
    if r.returncode: sys.exit((r.stderr+r.stdout)[:6000])
sh('uv','run','-q','--no-project','--with','pillow','--with','numpy','python',B+'/tools/digits.py',os.environ.get('RUSH_DISC',B+'/build/disc')+'/files',B+'/build/chiffres.inc')
boot=bytearray(open(SRC,'rb').read()); CH,CHA=0x5360,0x80900000             # channel.dol dans boot.dol ; ses sections hautes : adresse = CHA + position
def ou(a): return CH+a-CHA
def m32(a): return struct.unpack_from('>I',boot,ou(a))[0]
def ecrire(a,v): struct.pack_into('>I',boot,ou(a),v)
def gonfler(a): d=zlib.decompressobj(-15); return bytearray(d.decompress(bytes(boot[ou(a):ou(a)+m32({0x809ab750:0x809e4680,0x809e4688:0x809ea6f8}[a])])))
I0,D0=0x802d84a0,0x80800000; PI,PD=gonfler(0x809ab750),gonfler(0x809e4688)
assert (len(PI),len(PD))==(0x82588,0x1a36c),'pas la version 1.0-beta.95'
TXT,DAT=I0+len(PI)+31&~31,D0+len(PD)+31&~31
HAUT=0x917c0000; LOIN=['chiffres','choix','classement','nombre','reseau','canal','page','persos']            # gros fichiers : code en MEM2, copie et rendu executable par online_boot.c
src=sorted(glob.glob(B+'/src/*.c'))+[B+'/tools/online_boot.c']; objs=[]
for s in src:
    o=f'{T}/ddd-{os.path.basename(s)}.o'; objs.append(o)
    sh(*Z,'cc','-target','powerpc-freestanding-eabihf','-mcpu=750','-Oz','-DDDD',*[x for x in sys.argv[1:] if x.startswith('-D')],'-I'+B+'/src','-ffreestanding','-fno-builtin','-fno-pic','-fno-stack-protector','-fno-sanitize=all','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-Wall','-Wno-unused','-Werror=implicit-function-declaration','-c',s,'-o',o)
txt=''.join(open(s).read() for s in src+sorted(glob.glob(B+'/src/*.h'))).replace('//@enligne ','//@')   # //@enligne : seulement dans DDD ; //@gc : seulement hors DDD
for D in [x[2:] for x in sys.argv if x.startswith('-D')]: txt=re.sub(r'^//@essai '+D.split('=')[0]+' ','//@',txt,flags=re.M)
H=[] if '--sans-crochets' in sys.argv else re.findall(r'^//@(bl!|bl|b|mot)\s+(0x[0-9a-fA-F]+)\s+(\w+)',txt,re.M)   # les //@gc (memoire GameCube) ne valent pas ici
open(T+'/relais.s','w').write('.section .text.bas,"ax"\n'+''.join(f'.globl relais_{f}\nrelais_{f}: b {f}\n' for f in sorted({f for t_,a,f in H if t_!='mot'}|set(re.findall(r'^//@ddd\s+0x[0-9a-fA-F]+\s+(\w+)',txt,re.M)))))   # lld ajoute seul le saut long quand la cible est en MEM2
sh(*Z,'cc','-target','powerpc-freestanding-eabihf','-mcpu=750','-c',T+'/relais.s','-o',T+'/ddd-relais.o'); objs.append(T+'/ddd-relais.o')
ext=dict(re.findall(r'JEU\(\s*([\w$]+)\s*,\s*(0x[0-9a-fA-F]+)\s*\)',txt))
open(T+'/ddd.ld','w').write(f'''ENTRY(demarrage) SECTIONS {{ . = {TXT:#x}; .text : {{ *(.text.bas*) *(EXCLUDE_FILE({' '.join(f'*ddd-{x}.c.o' for x in LOIN)}) .text*) }} ASSERT(. <= 0x80360000, "code trop gros")
. = {DAT:#x}; .data : {{ *(.rodata*) *(.sdata2*) *(.data*) *(.sdata*) *(.sbss*) *(.bss*) *(COMMON) . = ALIGN(8); crochets = .; . += {8*len(H)+8}; }} ASSERT(. <= 0x80820000, "donnees trop grosses")
. = {HAUT:#x}; .haut : {{ *(.text*) . = ALIGN(32); }} ASSERT(. <= 0x91800000, "code MEM2 trop gros")
/DISCARD/ : {{ *(.comment) *(.eh_frame*) *(.gnu*) }} }}\n'''+''.join(f'{n} = {a};\n' for n,a in ext.items()))
sh(*Z,'ld.lld','-T',T+'/ddd.ld','-o',T+'/ddd.elf',*objs)
e=open(T+'/ddd.elf','rb').read(); shoff,=struct.unpack_from('>I',e,32); n,=struct.unpack_from('>H',e,48); S=[struct.unpack_from('>10I',e,shoff+40*i) for i in range(n)]; sy={}; PH=bytearray()
for s in S:
    if s[2]&2 and s[5]:
        p,b=(PI,I0) if s[3]<0x80400000 else (PH,HAUT) if s[3]>=HAUT else (PD,D0); q=s[3]-b; p.extend(b'\0'*(q+s[5]-len(p)))
        if s[1]!=8: p[q:q+s[5]]=e[s[4]:s[4]+s[5]]
    if s[1]==2:
        for i in range(0,s[5],16):
            nm,v=struct.unpack_from('>II',e,s[4]+i); z=S[s[6]][4]+nm; sy[e[z:e.index(b'\0',z)].decode()]=v
def bl(de,a): struct.pack_into('>I',PI,de-I0,0x48000001|(a-de)&0x3fffffc)
def vers(f): return sy[f] if sy[f]<0x80400000 else sy['relais_'+f]
def cible(de): return de+((struct.unpack_from('>I',PI,de-I0)[0]&0x3fffffc^0x2000000)-0x2000000)
assert (cible(0x803478dc),cible(0x80347928))==(0x80345e4c,0x80345f60)
bl(0x803478dc,sy['demarrage']); bl(0x80347928,sy['bonjour'])
struct.pack_into('>I',PI,0x803478fc-I0,0x3c80917c)                          # lis r4,0x917c (HAUT) : les 28 derniers Mo de l'arene MEM2 de DDD nous reviennent
for a,f in re.findall(r'^//@ddd\s+(0x[0-9a-fA-F]+)\s+(\w+)',txt,re.M): a=int(a,16); assert struct.unpack_from('>I',PI,a-I0)[0]&0xfc000003==0x48000001; bl(a,vers(f))   # appels dans payloadI
for k,(t,a,f) in enumerate(H): a=int(a,16); assert t!='bl!' or sy[f]<0x80400000,f; struct.pack_into('>II',PD,sy['crochets']-D0+8*k,a,int(f,16) if t=='mot' else 0x48000000|((vers(f)-a)&0x3fffffc)|(t!='b'))
def tasser(x): c=zlib.compressobj(9,8,-15,9); return c.compress(bytes(x))+c.flush()
LI,LD=0x809ea700,0x80a29698                                                # places des versions E et J, inutiles avec un disque PAL
i,d=tasser(PI),tasser(PD); LH=0x80a685f0-len(PH)&~31; assert len(i)<=LD-LI and LD+len(d)<=LH
boot[ou(LI):ou(LI)+len(i)]=i; ecrire(0x809e4680,len(i))
assert m32(0x809ea6f8)==24688; ecrire(0x809ea6f8,len(d)); boot[ou(LD):ou(LD)+len(d)]=d
LOOPS=B+'/tools/loops.bin'                                                   # trajets des karts en plus en ligne, copies en MEM2 par online_boot.c ; sans eux, les salles restent a 8 karts
if os.path.exists(LOOPS):
    BO=open(LOOPS,'rb').read(); BO=struct.pack('>I',sum(struct.unpack(f'>{len(BO)//4-1}I',BO[4:]))&0xffffffff)+BO; LB=0x80a50000
    assert LD+len(d)<=LB and len(BO)<=0xb000 and LB+0xb000<=LH; boot[ou(LB):ou(LB)+len(BO)]=BO
else: print('No routes for the online karts (game/tools/loops.bin): online rooms stay at 8 karts, see the README.')
def viser(lis,addi,a): ecrire(lis,m32(lis)&0xffff0000|(a+0x8000>>16)); ecrire(addi,m32(addi)&0xffff0000|a&0xffff)
viser(0x80917f0c,0x80917f20,LI); viser(0x80917f14,0x80917f24,LD)
ecrire(0x80a685fc,8); ecrire(0x80a685f8,LH); ecrire(0x80a685f4,len(PH)); boot[ou(LH):ou(LH)+len(PH)]=PH   # lus par online_boot.c
out=OUT; open(out,'wb').write(boot)
print(f'Mod built: {I0+len(PI)-TXT+len(PH)} bytes, {len(H)} hooks.')
