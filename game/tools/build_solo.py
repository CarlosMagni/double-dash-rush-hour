#!/usr/bin/env python3
"""Compiles src/*.c and grafts it into main.dol. build_solo.py [out.dol] [--karts N]. Called by rush-hour.py.
Directives in the C comments:  //@bl 0xADR fonction   //@b 0xADR fonction   //@mot 0xADR 0xVALEUR   //@gc ... (not for Double Dash Deluxe)   @bl checks that it replaces a bl"""
import sys,os,re,struct,subprocess,glob
B=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,B+'/tools'); import ppcdis as P
T=B+'/build/obj'; os.makedirs(T,exist_ok=True); BASE=0x803ec140; ARENE=0x80420000
Z=['uv','run','-q','--no-project','--with','ziglang','python','-m','ziglang']
def sh(*a):
    r=subprocess.run(a,capture_output=True,text=True)
    if r.returncode: sys.exit((r.stderr+r.stdout)[:6000])
    return r.stdout
sh('uv','run','-q','--no-project','--with','pillow','--with','numpy','python',B+'/tools/digits.py',P.DISC+'/files',B+'/build/chiffres.inc')
src=sorted(glob.glob(B+'/src/*.c')); objs=[]; O={'--karts':'12','--paquet':'8'}
for q in O:
    if q in sys.argv: i=sys.argv.index(q); O[q]=str(int(sys.argv[i+1])); del sys.argv[i:i+2]
assert 8<=int(O['--karts'])<=8+24*int(O['--paquet']) and 1<=int(O['--paquet'])<=8,'nombre de karts hors limites'
for s in src:
    o=f'{T}/{os.path.basename(s)}.o'; objs.append(o)
    sh(*Z,'cc','-target','powerpc-freestanding-eabihf','-mcpu=750','-Os','-ffreestanding','-fno-builtin','-fno-pic','-fno-stack-protector','-fno-sanitize=all','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-Wall',*[x for x in sys.argv[1:] if x.startswith('-D')],'-DKARTS='+O['--karts'],'-DPAR_PAQUET='+O['--paquet'],'-Wno-unused','-Werror=implicit-function-declaration','-c',s,'-o',o)
txt=''.join(open(s).read() for s in src+sorted(glob.glob(B+'/src/*.h'))).replace('//@gc ','//@')
ld=f'''ENTRY(_debut_greffe) SECTIONS {{ . = {BASE:#x}; _debut_greffe = .; .text : {{ *(.text*) }} .rodata : {{ *(.rodata*) *(.sdata2*) }} .data : {{ *(.data*) *(.sdata*) }} .bss : {{ *(.sbss*) *(.bss*) *(COMMON) BYTE(0) }} _fin_greffe = .; /DISCARD/ : {{ *(.comment) *(.eh_frame*) *(.gnu*) }} }}\n'''
ext=dict(re.findall(r'JEU\(\s*([\w$]+)\s*,\s*(0x[0-9a-fA-F]+)\s*\)',txt)); open(T+'/l.ld','w').write(ld+''.join(f'{n} = {a};\n' for n,a in ext.items()))
sh(*Z,'ld.lld','-T',T+'/l.ld','-o',T+'/g.elf',*objs)
e=open(T+'/g.elf','rb').read(); assert e[:4]==b'\x7fELF' and e[5]==2
shoff,=struct.unpack_from('>I',e,32); n,=struct.unpack_from('>H',e,48); S=[struct.unpack_from('>10I',e,shoff+40*i) for i in range(n)]
blob=bytearray(); 
for s in S:
    if s[2]&2 and s[5]:
        q=s[3]-BASE; blob.extend(b'\0'*(q+s[5]-len(blob)))
        if s[1]!=8: blob[q:q+s[5]]=e[s[4]:s[4]+s[5]]
sy={}
for s in S:
    if s[1]==2:
        st=S[s[6]]
        for i in range(0,s[5],16):
            nm,v,sz,inf,oth,shn=struct.unpack_from('>IIIBBH',e,s[4]+i); z=e.index(b'\0',st[4]+nm); sy[e[st[4]+nm:z].decode()]=v
blob.extend(b'\0'*(-len(blob)%32)); assert BASE+len(blob)<=ARENE,'greffe trop grosse'
d=bytearray(P.D); o=len(d); o+=-o%32; d.extend(b'\0'*(o-len(d))); d+=blob
i=2; assert struct.unpack_from('>I',d,0x90+i*4)[0]==0
for b,v in((0,o),(0x48,BASE),(0x90,len(blob))): struct.pack_into('>I',d,b+i*4,v)
def mettre(a,v): struct.pack_into('>I',d,P.off(a),v)
def lire(a): return struct.unpack_from('>I',d,P.off(a))[0]
k=0
for D in [x[2:] for x in sys.argv if x.startswith('-D')]: txt=re.sub(r'^//@essai '+D+' ','//@',txt,flags=re.M)
for t,a,f in re.findall(r'^//@(bl!|bl|b|mot)\s+(0x[0-9a-fA-F]+)\s+(\w+)',txt,re.M):
    a=int(a,16)
    if t=='mot': mettre(a,int(f,16))
    else:
        if t=='bl': assert lire(a)>>26==18 and lire(a)&1,f'{a:#x} n est pas un bl'
        mettre(a,0x48000000|((sy[f]-a)&0x3fffffc)|(t!='b'))
    k+=1
# l'arene commence apres la greffe
refs=[(0x800e5c60,0x800e5c64),(0x800e5c98,0x800e5c9c)]   # OSInit
for x,y in refs: mettre(x,lire(x)&0xffff0000|((ARENE+0x8000)>>16)); mettre(y,lire(y)&0xffff0000|(ARENE&0xffff))
A=[x for x in sys.argv[1:] if x[0]!='-']; out=A[0] if A else T+'/main.dol'; open(out,'wb').write(d); open(out+'.nbkarts','w').write(str(o+sy['nbKarts']-BASE)); print(f'greffe {len(blob)} octets, {k} crochets, arene deplacee a {len(refs)} endroit(s) -> {out}')
if '-v' in sys.argv: print({n:hex(v) for n,v in sy.items() if v>=BASE})
