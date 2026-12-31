#!/usr/bin/env python3
"""Disassembler for the European game (GM4P01), and shared access to its main.dol. Usage: game/tools/dis ...
  dis <symbole|0xadresse> [n]   desassemble une fonction (ou n instructions)
  xref <symbole|0xadresse>      appels bl, references lis/addi et r13/r2 vers une adresse
  sym <regex>                   cherche des symboles
  data <0xadresse> [n mots]     lit des mots initialises"""
import sys,re,struct,bisect,os,pickle
B=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); DISC=os.environ.get('RUSH_DISC',B+'/build/disc')   # extracted disc (sys/, files/), never modified
REF=os.environ.get('RUSH_REFERENCES',B+'/build/references')   # only for symbol names: clones of doubledashdeluxe/ddd (ddd/) and of the decompilation (mkdd/)
SDA,SDA2=0x803db240,0x803de3e0
D=open(DISC+'/sys/main.dol','rb').read()
SEC=[tuple(struct.unpack_from('>I',D,b+i*4)[0] for b in(0,0x48,0x90)) for i in range(18)]
def off(a):
    for o,ad,s in SEC:
        if s and ad<=a<ad+s: return o+a-ad
def syms():
    d={}
    a,b=REF+'/ddd/payload/Symbols.txt',REF+'/mkdd/config/Release_eu/symbols.yml'
    if not(os.path.exists(a) and os.path.exists(b)): return d
    for l in open(a):
        p=l.split()
        if len(p)>=2 and re.fullmatch('[0-9a-f]{8}',p[0]): d[int(p[0],16)]=p[1]
    for m in re.finditer(r'(0x8[0-9a-f]{7}):\s*(\S+)',open(b).read()): d[int(m[1],16)]=m[2]
    return d
SY=syms(); AD=sorted(SY)
def name(a):
    i=bisect.bisect_right(AD,a)-1
    return (SY[AD[i]]+(f'+{a-AD[i]:#x}' if a!=AD[i] else '')) if i>=0 else hex(a)
def find(x):
    if x.startswith('0x'): return int(x,16)
    r=[a for a in AD if SY[a]==x] or [a for a in AD if SY[a].startswith(x)] or [a for a in AD if x in SY[a]]
    if not r: sys.exit('inconnu: '+x)
    if len(r)>1: print('# candidats:',*[f'{a:#x} {SY[a]}' for a in r[:12]],sep='\n#   ')
    return r[0]
def code():
    c=B+'/build/dis.pickle'
    if os.path.exists(c): return pickle.load(open(c,'rb'))
    from capstone import Cs,CS_ARCH_PPC,CS_MODE_32,CS_MODE_BIG_ENDIAN
    md=Cs(CS_ARCH_PPC,CS_MODE_32|CS_MODE_BIG_ENDIAN); md.skipdata=True; r={}
    for o,ad,s in SEC[:7]:
        for i in md.disasm(D[o:o+s],ad): r[i.address]=(i.mnemonic,i.op_str,i.bytes.hex())
    pickle.dump(r,open(c,'wb')); return r
def sda(a,o):
    m=re.search(r'(-?0x[0-9a-f]+|-?\d+)\((r13|r2)\)',o) or re.search(r'(r13|r2), (-?0x[0-9a-f]+|-?\d+)$',o)
    if not m: return None
    g=m.groups(); r,v=(g[1],g[0]) if g[1] in('r13','r2') else (g[0],g[1])
    return (SDA if r=='r13' else SDA2)+int(v,0)
if __name__=='__main__':
    cmd,x=sys.argv[1:3]
    if cmd=='sym':
        for a in AD:
            if re.search(x,SY[a],re.I): print(f'{a:#x} {SY[a]}')
    elif cmd=='data':
        a=int(x,16)
        for i in range(int(sys.argv[3]) if len(sys.argv)>3 else 8):
            w=struct.unpack_from('>I',D,off(a+i*4))[0]; print(f'{a+i*4:#x}: {w:08x}  f={struct.unpack(">f",struct.pack(">I",w))[0]:.6g}  {SY.get(w,"")}')
    elif cmd=='dis':
        a=find(x); n=int(sys.argv[3]) if len(sys.argv)>3 else None; C=code()
        e=AD[bisect.bisect_right(AD,a)] if bisect.bisect_right(AD,a)<len(AD) else a+0x400
        e=a+4*n if n else min(e,a+0x2000); print(f'{name(a)}:')
        while a<e:
            m,o,b=C.get(a,('?','','')); t=''
            if m.startswith('b') and re.search(r'0x8[0-9a-f]{7}$',o): t='  ; '+name(int(o.split()[-1].split(',')[-1],16))
            s=sda(a,o)
            if s: t=f'  ; {s:#x} {SY.get(s,"")}'
            print(f'{a:#x} {b} {m} {o}{t}'); a+=4
    elif cmd=='xref':
        T=find(x); C=code(); hi={}
        for a in sorted(C):
            m,o,b=C[a]
            if m in('bl','b') and o.strip()==hex(T): print(f'{a:#x} {m} dans {name(a)}')
            if sda(a,o)==T: print(f'{a:#x} {m} {o} dans {name(a)}')
            if m=='lis':
                r,v=o.split(', '); hi[r]=((int(v,0)&0xffff)<<16,a)
            elif m in('addi','lwz','stw','lfs','ori','lbz','stb','lhz','sth'):
                g=re.fullmatch(r'(r\d+|f\d+), (r\d+), (-?\w+)',o) or re.fullmatch(r'(r\d+|f\d+), (-?\w+)\((r\d+)\)',o)
                if g:
                    r,v=(g[2],g[3]) if m in('addi','ori') else (g[3],g[2])
                    if r in hi and a-hi[r][1]<200 and (hi[r][0]+int(v,0))&0xffffffff==T: print(f'{a:#x} {m} {o} dans {name(a)}')
