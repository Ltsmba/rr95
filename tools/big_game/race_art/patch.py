import sys; sys.argv=[sys.argv[0],sys.argv[1],sys.argv[2]]
from iron import *
src=P+r'\game\DATA\BIKERS'; dst=sys.argv[2]+r'\DATA\BIKERS'
for name,G in build().items():
    old=open(src+'\\'+name,'rb').read(); used=sum(2+f.size for f in frames(name))
    new=b''.join(bytes([f.shape[1],f.shape[0]])+f.tobytes() for f in G)+old[used:]
    assert len(new)==len(old); open(dst+'\\'+name,'wb').write(new); print(name,len(new),sum(x!=y for x,y in zip(old,new)),'bytes differ')
