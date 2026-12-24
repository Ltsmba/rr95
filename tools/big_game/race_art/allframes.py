import sys
sys.argv=[sys.argv[0],sys.argv[1]]
from iron import *
G=build(); rows=[]
for name,z in (('HIBOB.DAT',4),('LOBOB.DAT',8)):
    A=frames(name)
    for src in (A,G[name]):
        ims=[]
        for k in SPEC:
            a=src[k-1]; ims.append(Image.fromarray(np.where((a>0)[...,None],pal[R[2][a]],np.array([84,82,92],np.uint8)).astype(np.uint8)).resize((a.shape[1]*z,a.shape[0]*z),0))
        W=sum(i.width+8 for i in ims[:12]); S=Image.new('RGB',(W,max(i.height for i in ims)+8),(84,82,92)); x=0
        for i in ims: S.paste(i,(x,0)); x+=i.width+8
        rows.append(S)
S=Image.new('RGB',(max(r.width for r in rows),sum(r.height for r in rows))); y=0
for r in rows: S.paste(r,(0,y)); y+=r.height
S.save(sys.argv[1]+'/all.png'); print(S.size)
