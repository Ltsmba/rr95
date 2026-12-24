import struct,re
import pathlib; P=str(pathlib.Path(__file__).resolve().parents[3]); d=open(P+r'\game\DATA\GLOBAL.RSC','rb').read()
H=open(P+r'\game\DATA\BIKERS\HIBOB.DAT','rb').read(); S=[];o=0
while o+2<=len(H): S.append((H[o],H[o+1])); o+=2+H[o]*H[o+1]
tag=lambda v: struct.pack('>I',v&0xffffffff).decode('latin1')
for m in re.finditer(b'SNAC',d):
    p=m.start(); sz,ver=struct.unpack_from('<ii',d,p+4)
    if not(0<ver<5 and 0<sz<len(d)): continue
    print(hex(p),sz,ver,d[p:p+60].hex())
    n=struct.unpack_from('<i',d,p+12+(32 if ver==1 else 0))[0]; q=p+12+(36 if ver==1 else 4)
    c=p
    for _ in range(4): c+=struct.unpack_from('<i',d,c+4)[0]
    ids=[tag(struct.unpack_from('<i',d,c+12+16*k)[0]) for k in range(n)]
    for k in range(n):
        gid,cnt,dur,x=struct.unpack_from('<4i',d,q); q+=16
        for c in range(cnt):
            r=d[q+28*c:q+28*c+28]; v=struct.unpack('<14h',r)
            if v[1] in (1,2,141,142,143,144,156,157,158,159,160,161,162,163) or ids[k][:2] in('Cl','cl','Ch','ch'): print(ids[k],gid,dur,x,'cel',v,'size',S[v[1]-1] if 0<v[1]<=len(S) else None)
        q+=28*cnt
