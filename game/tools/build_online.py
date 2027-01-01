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
sh('uv','run','-q','--no-project','--with','pillow','--with','numpy','python',B+'/tools/digits.py',os.environ.get('RUSH_DISC',B+'/build/disc')+'/files',B+'/build/digits.inc')
boot=bytearray(open(SRC,'rb').read()); CH,CHA=0x5360,0x80900000             # channel.dol in boot.dol; its high sections: address = CHA + position
def pos(a): return CH+a-CHA
def m32(a): return struct.unpack_from('>I',boot,pos(a))[0]
def put32(a,v): struct.pack_into('>I',boot,pos(a),v)
def inflate(a): d=zlib.decompressobj(-15); return bytearray(d.decompress(bytes(boot[pos(a):pos(a)+m32({0x809ab750:0x809e4680,0x809e4688:0x809ea6f8}[a])])))
I0,D0=0x802d84a0,0x80800000; PI,PD=inflate(0x809ab750),inflate(0x809e4688)
assert (len(PI),len(PD))==(0x82588,0x1a36c),'pas la version 1.0-beta.95'
TXT,DAT=I0+len(PI)+31&~31,D0+len(PD)+31&~31
HIGH=0x917c0000; FAR=['digits','menu','standings','grid','network','vote','screen','cast']            # big files: code in MEM2, copied and made executable by online_boot.c
src=[B+f'/src/{x}.c' for x in 'vote minimap digits menu standings hits core ddd grid items screen cast network'.split()]+[B+'/tools/online_boot.c']; objs=[]
for s in src:
    o=f'{T}/ddd-{os.path.basename(s)}.o'; objs.append(o)
    sh(*Z,'cc','-target','powerpc-freestanding-eabihf','-mcpu=750','-Oz','-DDDD',*[x for x in sys.argv[1:] if x.startswith('-D')],'-I'+B+'/src','-ffreestanding','-fno-builtin','-fno-pic','-fno-stack-protector','-fno-sanitize=all','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-Wall','-Wno-unused','-Werror=implicit-function-declaration','-c',s,'-o',o)
txt=''.join(open(s).read() for s in src+sorted(glob.glob(B+'/src/*.h'))).replace('//@dddOnly ','//@')   # //@dddOnly: only in DDD; //@gc: only outside DDD
for D in [x[2:] for x in sys.argv if x.startswith('-D')]: txt=re.sub(r'^//@test '+D.split('=')[0]+' ','//@',txt,flags=re.M)
H=[] if '--sans-crochets' in sys.argv else re.findall(r'^//@(bl!|bl|b|word)\s+(0x[0-9a-fA-F]+)\s+(\w+)',txt,re.M)   # the //@gc ones (GameCube memory) do not apply here
open(T+'/relay.s','w').write('.section .text.low,"ax"\n'+''.join(f'.globl relay_{f}\nrelay_{f}: b {f}\n' for f in dict.fromkeys([f for t_,a,f in H if t_!='word']+re.findall(r'^//@ddd\s+0x[0-9a-fA-F]+\s+(\w+)',txt,re.M))))   # lld adds the long jump by itself when the target is in MEM2
sh(*Z,'cc','-target','powerpc-freestanding-eabihf','-mcpu=750','-c',T+'/relay.s','-o',T+'/ddd-relay.o'); objs.append(T+'/ddd-relay.o')
ext=dict(re.findall(r'GAME\(\s*([\w$]+)\s*,\s*(0x[0-9a-fA-F]+)\s*\)',txt))
open(T+'/ddd.ld','w').write(f'''ENTRY(boot) SECTIONS {{ . = {TXT:#x}; .text : {{ *(.text.low*) *(EXCLUDE_FILE({' '.join(f'*ddd-{x}.c.o' for x in FAR)}) .text*) }} ASSERT(. <= 0x80360000, "code trop gros")
. = {DAT:#x}; .data : {{ *(.rodata*) *(.sdata2*) *(.data*) *(.sdata*) *(.sbss*) *(.bss*) *(COMMON) . = ALIGN(8); hooks = .; . += {8*len(H)+8}; }} ASSERT(. <= 0x80820000, "donnees trop grosses")
. = {HIGH:#x}; .haut : {{ *(.text*) . = ALIGN(32); }} ASSERT(. <= 0x91800000, "code MEM2 trop gros")
/DISCARD/ : {{ *(.comment) *(.eh_frame*) *(.gnu*) }} }}\n'''+''.join(f'{n} = {a};\n' for n,a in ext.items()))
sh(*Z,'ld.lld','-T',T+'/ddd.ld','-o',T+'/ddd.elf',*objs)
e=open(T+'/ddd.elf','rb').read(); shoff,=struct.unpack_from('>I',e,32); n,=struct.unpack_from('>H',e,48); S=[struct.unpack_from('>10I',e,shoff+40*i) for i in range(n)]; sy={}; PH=bytearray()
for s in S:
    if s[2]&2 and s[5]:
        p,b=(PI,I0) if s[3]<0x80400000 else (PH,HIGH) if s[3]>=HIGH else (PD,D0); q=s[3]-b; p.extend(b'\0'*(q+s[5]-len(p)))
        if s[1]!=8: p[q:q+s[5]]=e[s[4]:s[4]+s[5]]
    if s[1]==2:
        for i in range(0,s[5],16):
            nm,v=struct.unpack_from('>II',e,s[4]+i); z=S[s[6]][4]+nm; sy[e[z:e.index(b'\0',z)].decode()]=v
def bl(de,a): struct.pack_into('>I',PI,de-I0,0x48000001|(a-de)&0x3fffffc)
def reach(f): return sy[f] if sy[f]<0x80400000 else sy['relay_'+f]
def branch_target(de): return de+((struct.unpack_from('>I',PI,de-I0)[0]&0x3fffffc^0x2000000)-0x2000000)
assert (branch_target(0x803478dc),branch_target(0x80347928))==(0x80345e4c,0x80345f60)
bl(0x803478dc,sy['boot']); bl(0x80347928,sy['hello'])
struct.pack_into('>I',PI,0x803478fc-I0,0x3c80917c)                          # lis r4,0x917c (HAUT): the last 28 MB of DDD's MEM2 arena come back to us
for a,f in re.findall(r'^//@ddd\s+(0x[0-9a-fA-F]+)\s+(\w+)',txt,re.M): a=int(a,16); assert struct.unpack_from('>I',PI,a-I0)[0]&0xfc000003==0x48000001; bl(a,reach(f))   # calls in payloadI
for k,(t,a,f) in enumerate(H): a=int(a,16); assert t!='bl!' or sy[f]<0x80400000,f; struct.pack_into('>II',PD,sy['hooks']-D0+8*k,a,int(f,16) if t=='word' else 0x48000000|((reach(f)-a)&0x3fffffc)|(t!='b'))
def squeeze(x): c=zlib.compressobj(9,8,-15,9); return c.compress(bytes(x))+c.flush()
LI,LD=0x809ea700,0x80a29698                                                # slots of the E and J versions, useless with a PAL disc
i,d=squeeze(PI),squeeze(PD); LH=0x80a685f0-len(PH)&~31; assert len(i)<=LD-LI and LD+len(d)<=LH
boot[pos(LI):pos(LI)+len(i)]=i; put32(0x809e4680,len(i))
assert m32(0x809ea6f8)==24688; put32(0x809ea6f8,len(d)); boot[pos(LD):pos(LD)+len(d)]=d
BO=open(B+'/tools/loops.bin','rb').read(); BO=struct.pack('>I',sum(struct.unpack(f'>{len(BO)//4-1}I',BO[4:]))&0xffffffff)+BO; LB=0x80a50000   # routes of the added karts online, copied into MEM2 by online_boot.c
assert LD+len(d)<=LB and len(BO)<=0xb000 and LB+0xb000<=LH; boot[pos(LB):pos(LB)+len(BO)]=BO
def point_to(lis,addi,a): put32(lis,m32(lis)&0xffff0000|(a+0x8000>>16)); put32(addi,m32(addi)&0xffff0000|a&0xffff)
point_to(0x80917f0c,0x80917f20,LI); point_to(0x80917f14,0x80917f24,LD)
put32(0x80a685fc,8); put32(0x80a685f8,LH); put32(0x80a685f4,len(PH)); boot[pos(LH):pos(LH)+len(PH)]=PH   # read by online_boot.c
out=OUT; open(out,'wb').write(boot)
print(f'Mod built: {I0+len(PI)-TXT+len(PH)} bytes, {len(H)} hooks.')
