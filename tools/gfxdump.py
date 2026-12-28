"""Estrutura de um .gfx (somente leitura): python tools/gfxdump.py ARQ [resumo|arvore NOME prof]"""
import struct,sys
class B:
    def __init__(s,d,p=0): s.d=d;s.p=p*8
    def u(s,n):
        v=0
        for _ in range(n): v=v<<1|(s.d[s.p>>3]>>(7-(s.p&7)))&1; s.p+=1
        return v
    def i(s,n):
        v=s.u(n); return v-(1<<n) if n and v>>(n-1) else v
    def al(s): s.p=(s.p+7)&~7
    @property
    def o(s): s.al(); return s.p>>3
def rect(d,p):
    b=B(d,p); n=b.u(5); r=[b.i(n)/20 for _ in range(4)]; return r,b.o
def matrix(d,p):
    b=B(d,p); a=[1,0,0,1]
    if b.u(1): n=b.u(5); a[0]=b.i(n)/65536; a[3]=b.i(n)/65536
    if b.u(1): n=b.u(5); a[1]=b.i(n)/65536; a[2]=b.i(n)/65536
    n=b.u(5); return a+[b.i(n)/20,b.i(n)/20],b.o
def cx(d,p,alpha=True):
    b=B(d,p); a=b.u(1);m=b.u(1);n=b.u(4);k=4 if alpha else 3
    M=[b.i(n)/256 for _ in range(k)] if m else None; A=[b.i(n) for _ in range(k)] if a else None
    return (M,A),b.o
def z(d,p):
    e=d.index(b"\0",p); return d[p:e].decode("latin1"),e+1
def tags(d,p,end):
    while p<end:
        h,=struct.unpack_from("<H",d,p); p+=2; t=h>>6;l=h&63
        if l==63: l,=struct.unpack_from("<I",d,p); p+=4
        yield t,p,l
        p+=l
        if t==0: break
def place(t,d,p,e):
    f=d[p]; p+=1; f3=0
    if t==70: f3=d[p]; p+=1
    r={'move':f&1}; r['depth'],=struct.unpack_from("<H",d,p); p+=2
    if f3&8 or (f3&16 and f&2): r['cls'],p=z(d,p)
    if f&2: r['id'],=struct.unpack_from("<H",d,p); p+=2
    if f&4: r['m'],p=matrix(d,p)
    if f&8: r['cx'],p=cx(d,p)
    if f&16: r['ratio'],=struct.unpack_from("<H",d,p); p+=2
    if f&32: r['name'],p=z(d,p)
    if f&64: r['clip'],=struct.unpack_from("<H",d,p); p+=2
    if f3&1: r['filt']=1
    if f3&2 and not f3&1: r['blend']=d[p]
    return r
class G:
    def __init__(s,path):
        d=s.d=open(path,"rb").read(); s.size=struct.unpack_from("<I",d,4)[0]
        s.stage,p=rect(d,8); s.fps=d[p+1]+d[p]/256; s.frames,=struct.unpack_from("<H",d,p+2); p+=4
        s.C={}; s.sym={}; s.root=[]; s.names={}; s.other={}; s.imp=[]; s.abc=[]
        s.scan(p,s.size,s.root)
    def scan(s,p,end,fr):
        d=s.d; cur=[]; lab=None
        for t,p,l in tags(d,p,end):
            if t in(26,70): cur.append(place(t,d,p,p+l))
            elif t==28: cur.append({'rm':struct.unpack_from("<H",d,p)[0]})
            elif t==43: lab=z(d,p)[0]
            elif t==1: fr.append((lab,cur)); cur=[];lab=None
            elif t==39:
                i,n=struct.unpack_from("<2H",d,p); f=[]; s.C[i]=('sprite',n,f); s.scan(p+4,p+l,f)
            elif t in(2,22,32,83): i,=struct.unpack_from("<H",d,p); s.C[i]=('shape',rect(d,p+2)[0],l,t,p)
            elif t==37: s.C[struct.unpack_from("<H",d,p)[0]]=('text',s.edit(p))
            elif t in(48,75,1005): 
                i,=struct.unpack_from("<H",d,p); s.C[i]=('font',t,d[p+5:p+5+d[p+4]] if t!=1005 else z(d,p+2)[0],l)
            elif t in(76,56,):
                n,=struct.unpack_from("<H",d,p); q=p+2
                for _ in range(n): i,=struct.unpack_from("<H",d,q); nm,q=z(d,q+2); s.sym[i]=nm
            elif t in(57,71):
                u,q=z(d,p); q+=2 if t==71 else 0; n,=struct.unpack_from("<H",d,q); q+=2
                for _ in range(n): i,=struct.unpack_from("<H",d,q); nm,q=z(d,q+2); s.imp.append((u,i,nm)); s.C[i]=('import',u,nm)
            elif t==82: s.abc.append((p,l))
            elif t in(1009,1001,1003): s.C[struct.unpack_from("<H",d,p)[0]]=('image',t,d[p:p+l][:60])
            elif t: s.other[t]=s.other.get(t,0)+1
        if cur: fr.append((lab,cur))
    def edit(s,p):
        d=s.d; r={}; r['id'],=struct.unpack_from("<H",d,p); r['b'],p=rect(d,p+2); f=d[p]<<8|d[p+1]; p+=2; r['fl']=hex(f)
        if f&0x100: r['font'],=struct.unpack_from("<H",d,p); p+=2
        if f&0x80: r['fcls'],p=z(d,p)
        if f&0x100 or f&0x80: r['h']=struct.unpack_from("<H",d,p)[0]/20; p+=2
        if f&0x400: r['col']=d[p:p+4].hex(); p+=4
        if f&0x200: p+=2
        if f&0x20: r['al']=d[p]; r['lay']=[x/20 for x in struct.unpack_from("<3Hh",d,p+1)]; p+=9
        r['var'],p=z(d,p)
        if f&0x8000: r['txt'],p=z(d,p)
        return r
    def tree(s,i,ind=0,depth=9,nm='',m=None):
        c=s.C.get(i); 
        if not c: print(' '*ind+nm,i,'?'); return
        k=c[0]; info={'sprite':lambda:f"{c[1]}q {[f[0] for f in c[2] if f[0]][:14]}",'shape':lambda:c[1],'text':lambda:c[1],'font':lambda:c[2],'import':lambda:c[1:],'image':lambda:c[2]}[k]()
        print(' '*ind+f"{nm or '-'} #{i} {k} {s.sym.get(i,'')} {info} {[round(x,3) for x in m] if m else ''}")
        if k=='sprite' and depth>0:
            seen=set()
            for n,(lb,f) in enumerate(c[2]):
                for x in f:
                    if 'id' in x and (x['depth'],x['id']) not in seen: seen.add((x['depth'],x['id'])); s.tree(x['id'],ind+2,depth-1,(x.get('name','')+(f"@{n}" if n else '')+(' clip' if 'clip' in x else '')+(' cx%s'%(x['cx'],) if 'cx' in x and x['cx']!=(None,None) else '')),x.get('m'))
if __name__=="__main__":
    g=G(sys.argv[1]); 
    if len(sys.argv)<3 or sys.argv[2]=='resumo':
        print(sys.argv[1],'palco',g.stage,'fps',g.fps,'quadros',g.frames,'chars',len(g.C),'outros',g.other,'abc',g.abc); print(' sym',g.sym); print(' imp',g.imp)
    else:
        for lb,f in g.root:
            for x in f:
                if 'id' in x and (sys.argv[2]=='.' or x.get('name')==sys.argv[2]): g.tree(x['id'],0,int(sys.argv[3]) if len(sys.argv)>3 else 9,x.get('name',''),x.get('m'))
