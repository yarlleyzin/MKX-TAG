"""Layout de struct a partir de cache/tpi.bin: python tools/tpi.py NOME [regex_membro]"""
import struct,sys,re,bisect,pickle,os
b=open("cache/tpi.bin","rb").read(); hs,lo,hi=struct.unpack_from("<3I",b,4)
if os.path.exists("cache/tidx.pkl"): off,names=pickle.load(open("cache/tidx.pkl","rb"))
else:
    off=[];names={};p=hs
    while p<len(b):
        l,k=struct.unpack_from("<HH",b,p); off.append(p)
        if k in(0x1504,0x1505,0x1506,0x1507):
            pr,=struct.unpack_from("<H",b,p+6)
            if not pr&0x80:
                q=p+(20 if k in(0x1504,0x1505) else 12 if k==0x1506 else 16)
                if k!=0x1507:
                    v,=struct.unpack_from("<H",b,q); q+=2+({0x8000:1,0x8001:2,0x8002:2,0x8003:4,0x8004:4}.get(v,0) if v>=0x8000 else 0)
                n=b[q:b.index(b"\0",q)].decode("latin1"); names[n]=len(off)-1+lo
        p+=l+2
    pickle.dump((off,names),open("cache/tidx.pkl","wb"))
def num(q):
    v,=struct.unpack_from("<H",b,q)
    if v<0x8000: return v,q+2
    f,n={0x8000:("<b",1),0x8001:("<h",2),0x8002:("<H",2),0x8003:("<i",4),0x8004:("<I",4),0x8009:("<q",8),0x800a:("<Q",8)}[v]
    return struct.unpack_from(f,b,q+2)[0],q+2+n
S=lambda q:(b[q:b.index(b"\0",q)].decode("latin1"))
BT={0x03:"void",0x10:"char",0x20:"uchar",0x70:"char",0x71:"wchar",0x11:"short",0x21:"ushort",0x12:"long",0x22:"ulong",0x13:"int64",0x23:"uint64",0x40:"float",0x41:"double",0x30:"bool",0x74:"int",0x75:"uint",0x76:"int64",0x77:"uint64"}
def tn(t):
    if t<lo: return BT.get(t&0xff,hex(t))+("*" if t>>8 else "")
    p=off[t-lo]; k,=struct.unpack_from("<H",b,p+2)
    if k in(0x1504,0x1505): return S(num(p+20)[1])
    if k==0x1506: return S(num(p+12)[1])
    if k==0x1507: return S(p+16)
    u,=struct.unpack_from("<I",b,p+4)
    if k==0x1002: return tn(u)+"*"
    if k==0x1001: return tn(u)
    if k==0x1503: return tn(u)+"[%#xB]"%num(p+12)[0]
    if k==0x1205: return tn(u)+":%d@%d"%(b[p+8],b[p+9])
    return "<%x>"%k
def size(n):
    p=off[names[n]-lo]; k,=struct.unpack_from("<H",b,p+2); return num(p+(20 if k!=0x1506 else 12))[0]
def fields(n):
    p=off[names[n]-lo]; k,=struct.unpack_from("<H",b,p+2); fl,=struct.unpack_from("<I",b,p+(8 if k!=0x1507 else 12)); r=[]
    while fl:
        p=off[fl-lo]; l,=struct.unpack_from("<H",b,p); e=p+2+l; q=p+4; fl=0
        while q<e:
            if b[q]>=0xf0: q+=b[q]&15; continue
            k,at=struct.unpack_from("<HH",b,q)
            if k==0x150d: t,=struct.unpack_from("<I",b,q+4); o,z=num(q+8); s=S(z); r.append((o,s,tn(t))); q=z+len(s)+1
            elif k==0x1502: v,z=num(q+4); s=S(z); r.append((v,s,"enum")); q=z+len(s)+1
            elif k==0x1400: t,=struct.unpack_from("<I",b,q+4); o,z=num(q+8); r.append((o,"<base>",tn(t))); q=z
            elif k in(0x1401,0x1402): z=num(q+12)[1]; q=num(z)[1]
            elif k==0x1409: q+=8
            elif k==0x1404: fl,=struct.unpack_from("<I",b,q+4); q+=8
            elif k==0x150e: q+=8+len(S(q+8))+1
            elif k==0x150f: q+=8+len(S(q+8))+1
            elif k==0x1510: q+=8+len(S(q+8))+1
            elif k==0x1511: z=q+8+(4 if (at>>2)&7 in(4,6) else 0); q=z+len(S(z))+1
            else: raise SystemExit("leaf %x"%k)
    return r
if __name__=="__main__":
    a=sys.argv[1]
    if a.startswith("/"): print("\n".join(sorted(x for x in names if re.search(a[1:],x))[:80])); sys.exit()
    rx=re.compile(sys.argv[2],re.I) if len(sys.argv)>2 else None
    try: print(a,"size",hex(size(a)))
    except Exception: print(a)
    for o,s,t in fields(a):
        if not rx or rx.search(s+" "+t): print("  %#x %s : %s"%(o,s,t[:90]))
