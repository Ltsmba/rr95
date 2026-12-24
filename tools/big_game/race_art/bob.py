import re,sys,struct,numpy as np
from PIL import Image,ImageDraw
import pathlib; P=str(pathlib.Path(__file__).resolve().parents[3]); out=sys.argv[1]
import glob,os
src=None
for f in glob.glob(P+r'\src\**\*',recursive=True):
    if os.path.isfile(f) and f.upper().endswith(('.C','.H','.CPP')):
        t=open(f,encoding='latin1').read(); m=re.search(r'g_abRiderSkinRemap\[[^\]]*\]\[[^\]]*\]\s*=\s*\{',t)
        if m: src=f; body=t[m.end():t.index('};',m.end())]; break
print(src); v=[int(x,0) for x in re.findall(r'0x[0-9a-fA-F]+|\b\d+\b',re.sub(r'//.*|/\*.*?\*/','',body))]; print(len(v))
R=np.array(v,np.uint8).reshape(-1,256); np.save(out+'/remap.npy',R)
pal=np.frombuffer(open(P+r'\game\DATA\PALETTE.RAW','rb').read(),np.uint8).reshape(256,4)[:,:3]; np.save(out+'/pal.npy',pal)
def frames(f):
    H=open(P+r'\game\DATA\BIKERS'+'\\'+f,'rb').read(); F=[];o=0
    while o+2<=len(H): w,h=H[o],H[o+1]; F.append(np.frombuffer(H,np.uint8,w*h,o+2).reshape(h,w)); o+=2+w*h
    return F
if __name__=='__main__':
    for n in ('HIBOB.DAT','LOBOB.DAT'):
        F=frames(n); print(n,len(F))
        for k in (141,142,143,144,156,157,158,159,160,161,162,163): print(k,F[k-1].shape,end='; ')
        print()
    F=frames('HIBOB.DAT'); L=frames('LOBOB.DAT')
    print('columns which vary by rider', [c for c in range(32) if any(len(set(R[:,s*32+c]))>1 for s in range(8))])
    print('row0 cols'); 
    for c in range(32): print(c,[tuple(pal[R[0,s*32+c]]) for s in range(8)])
    for k,box in ((144,(0,0,50,25)),):
        a=F[k-1]; print(k); print('\n'.join(' '.join('%3d'%x if x else '  .' for x in r[:46]) for r in a[:46]))
    S=Image.new('RGB',(12*330,2*560),(90,100,110)); d=ImageDraw.Draw(S)
    for i,k in enumerate((141,142,143,144,156,157,158,159,160,161,162,163)):
        for row,(G,z) in enumerate(((F,3),(L,6))):
            a=G[k-1]; im=np.where((a>0)[...,None],pal[R[2][a]],np.array([90,100,110],np.uint8)).astype(np.uint8); im=Image.fromarray(im); S.paste(im.resize((im.width*z,im.height*z),0),(i*330,row*560+14)); d.text((i*330+4,row*560+1),str(k)+str(a.shape),fill='white')
    S.save(out+'/club.png')
