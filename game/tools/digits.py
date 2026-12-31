#!/usr/bin/env python3
"""Tire des images du disque le contour des chiffres et des suffixes de position : digits.py <dossier files du disque> <sortie.inc>
On ne garde que la face blanche, en polygones ; src/chiffres.c refait relief et contour, la lumiere reste donc dans le bon sens."""
import sys,struct,os
import numpy as np
from PIL import Image,ImageFilter
N=128; Z=6; LANGUES=['English','French','German','Italian','Spanish'] # ordre de KartLocale
def fichiers(arc):
    d=open(arc,'rb').read(); u=lambda o: struct.unpack_from('>I',d,o)[0]; assert d[:4]==b'RARC',arc
    a=u(8); base=a+u(0xc); n,ns,noms=u(a+8),a+u(a+0xc),a+u(a+0x14); r={}
    for i in range(n):
        o=ns+20*i; f=u(o+4)
        if not f>>24&2: z=noms+(f&0xffffff); r[d[z:d.index(b'\0',z)].decode()]=d[base+u(o+8):base+u(o+8)+u(o+12)]
    return r
def ia4(t):
    assert t[0]==2 and struct.unpack_from('>HH',t,2)==(N,N) and len(t)==32+N*N,'format inattendu'
    b=np.frombuffer(t[32:],np.uint8).reshape(N//4,N//8,4,8).swapaxes(1,2).reshape(N,N); return (b&15)*17,(b>>4)*17
def morceaux(m):
    """composantes connexes d'un masque, de la plus grande a la plus petite"""
    reste={(int(y),int(x)) for y,x in np.argwhere(m)}; r=[]
    while reste:
        f=[reste.pop()]; c=[]
        while f:
            y,x=f.pop(); c.append((y,x))
            for q in((y+1,x),(y-1,x),(y,x+1),(y,x-1)):
                if q in reste: reste.remove(q); f.append(q)
        k=np.zeros((N,N),bool); k[tuple(zip(*c))]=True; r.append(k)
    return sorted(r,key=lambda k:-k.sum())
def simplifier(p,tol):
    """Douglas-Peucker sur une ligne ouverte"""
    if len(p)<3: return p
    a,b=p[0],p[-1]; d=b-a; n=np.hypot(*d); v=p-a; e=np.abs(v[:,0]*d[1]-v[:,1]*d[0])/n if n else np.hypot(v[:,0],v[:,1]); k=int(e.argmax())
    return np.array([a,b]) if e[k]<=tol else np.vstack([simplifier(p[:k+1],tol)[:-1],simplifier(p[k:],tol)])
def polygones(m,tol=.45):
    """masque -> boite (x,y,l,h) et boucles dans la boite 0..255, interieur toujours du meme cote (trous compris)"""
    im=Image.fromarray((m*255).astype(np.uint8)); im=im.resize((N*Z,N*Z),Image.BICUBIC).filter(ImageFilter.GaussianBlur(Z*.8)); g=np.pad(np.asarray(im)>127,1); suite={}
    for y,x in np.argwhere(g):                                                             # aretes orientees, interieur a gauche a l'ecran
        for dy,dx,a,b in((-1,0,(x+1,y),(x,y)),(1,0,(x,y+1),(x+1,y+1)),(0,-1,(x,y),(x,y+1)),(0,1,(x+1,y+1),(x+1,y))):
            if not g[y+dy,x+dx]: suite.setdefault(a,[]).append(b)
    r=[]
    while suite:
        d=q=next(iter(suite)); c=[]
        while True:
            c.append(q); s=suite[q].pop()
            if not suite[q]: del suite[q]
            q=s
            if q==d: break
        c=np.array(c,float); c=np.roll(c,-int((c**2).sum(1).argmin()),0); k=int(((c-c[0])**2).sum(1).argmax())
        s=np.vstack([simplifier(c[:k+1],tol*Z)[:-1],simplifier(np.vstack([c[k:],c[:1]]),tol*Z)[:-1]])
        if len(s)>2: r.append(s/Z)
    h=np.vstack(r); a,b=h.min(0),h.max(0); return [round(v) for v in (*a,*(b-a))],[np.round((s-a)/(b-a)*255).astype(int) for s in r]
def tourner(r): return [255-s for s in r]                                                  # demi-tour : le sens des boucles est garde
ZERO=[[(20,0),(3,24),(0,71),(15,93),(39,93),(58,66),(60,21),(43,0)],[(26,23),(36,23),(41,32),(38,60),(31,70),(23,70),(19,61),(21,33)]]
def blanc(f,k): i,a=ia4(f[f'position1_{k}.bti']); return (i>=240)&(a>200)
def main():
    src,sortie=sys.argv[1:3]; F=[fichiers(f'{src}/MRAM_Locale/{l}/MRAMLoc.arc') for l in LANGUES]; x=np.arange(N)[None,:]; y=np.arange(N)[:,None]
    G=[[np.array(s)*[255/60,255/93] for s in ZERO]]+[polygones(morceaux(blanc(F[3],k))[0])[1] for k in range(1,9)]   # l'italien a des chiffres degages
    G=[[np.round(s).astype(int) for s in g] for g in G]; G.append(tourner(G[6])); boites=[]
    S=[np.any([m for m in morceaux(np.all([blanc(f,k) for k in range(4,9)],0)) if m.sum()>8 and np.where(m)[1].min()>=62],0) for f in F] # suffixe commun a 4..8
    e=[morceaux(blanc(F[0],k)) for k in(1,2)]; S+=[e[0][1],e[1][1],morceaux(blanc(F[0],3)&(x>=71-(y-70)*.14)&(y>45))[0]]  # st, nd, et rd qui touche le 3
    for m in S: b,p=polygones(m); boites.append(b); G.append(p)
    o=[]; d=[]
    for g in G: d.append(len(o)); o.append(len(g)); [o.extend([len(s),*map(int,s.ravel())]) for s in g]
    t=lambda v: '{'+','.join(map(str,v))+'}'; os.makedirs(os.path.dirname(sortie),exist_ok=True)
    open(sortie,'w').write(f'static const u8 glyphes[] = {t(o)};\nstatic const u16 debut[] = {t(d)}; /* 0 a 9, 5 langues, st nd rd */\nstatic const u8 boites[][4] = {t(map(t,boites))};\n')
    print(len(o),'octets de contours,',[sum(map(len,g)) for g in G],'sommets',boites)
if __name__=='__main__': main()
