import sys,re,subprocess
sys.argv=[sys.argv[0],sys.argv[1],sys.argv[2]]; dst=sys.argv[2]
txt=subprocess.run([sys.executable,sys.argv[1]+r'\cels.py',sys.argv[1]],capture_output=True,text=True).stdout
from iron import *
from PIL import ImageFont
grp={}
for l in txt.splitlines():
    m=re.match(r'\s*(\w{4}) \d+ (\d+) \d+ cel \(0, (\d+),',l)
    if m: grp.setdefault(m[1],[]).append((int(m[3]),int(m[2])))
def seq(*names): return [grp[n][1] for n in names if n in grp]
CH=seq('ChL0','ChL1','ChL2','ChL3','ChL4'); CB=seq('chL0','chL1','chL2','chL3','chL4'); CL=seq('ClL0','ClL1','ClL2'); BL=seq('clL0','clL1','clL2'); print(CH,CB,CL,BL)
FT=ImageFont.truetype('arialbd.ttf',30); FS=ImageFont.truetype('arial.ttf',20); BG=(84,82,92); OLD=frames('HIBOB.DAT'); NEW=build()['HIBOB.DAT']; ROW=1
def spr(G,k,z):
    a=G[k-1]; im=np.zeros(a.shape+(4,),np.uint8); im[...,:3]=pal[R[2][a]]; im[...,3]=(a>0)*255; return Image.fromarray(im).resize((a.shape[1]*z,a.shape[0]*z),0)
def foot(G,k):
    a=G[k-1]; ys,xs=np.nonzero(a); b=ys.max(); return int(np.median(xs[ys>b-6])),b
def cell(G,k,z,W,H):
    c=Image.new('RGB',(W,H),BG); im=spr(G,k,z); x,b=foot(G,k); c.paste(im,(int(W*.70)-x*z,H-20-b*z),im); return c
def strip(s): return s
# 1: real race pictures
W,H=560,430; L=170; pick=(('CLUB\n(original)','r-club',(269,288,289,216)),('CHAIN\n(original)','r-chain',(218,247,276,219)),('TIRE IRON\n(new)','r-iron',(191,209,237,263)))
S=Image.new('RGB',(L+4*(W+6),3*(H+6)),(20,20,22)); d=ImageDraw.Draw(S)
for r,(t,n,ks) in enumerate(pick):
    d.multiline_text((10,r*(H+6)+H//2-30),t,font=ImageFont.truetype('arialbd.ttf',26),fill='white')
    for i,k in enumerate(ks): S.paste(Image.open(sys.argv[1]+f'/{n}/frames/frame_{k:04d}.png').convert('RGB').crop((430,300,990,730)),(L+i*(W+6),r*(H+6)))
S.save(dst+r'\tire-iron-1-in-race.png'); print(S.size)
# 2: every drawing of the swing, enlarged
z=4; W,H=640,700; rows=(('CLUB (original)',OLD,CL+BL),('CHAIN (original)',OLD,CH+CB[:2]),('TIRE IRON (new)',NEW,CL+BL)); n=5
order=lambda s:list(dict.fromkeys(k for k,_ in s))
S=Image.new('RGB',(n*W,3*(H+44)),(20,20,22)); d=ImageDraw.Draw(S)
for r,(t,G,s) in enumerate(rows):
    d.text((12,r*(H+44)+5),t,font=FT,fill='white')
    for i,k in enumerate(order(s)[:n]): S.paste(cell(G,k,z,W-4,H),(i*W,r*(H+44)+44))
S.save(dst+r'\tire-iron-2-swing-large.png'); print(S.size,[order(s) for _,_,s in rows])
# 3: the swings moving, side by side
z=3; W,H=480,540; T=75; tl=[]
for t,G,s in (('Club',OLD,CL+BL),('Chain',OLD,CH+CB),('Tire iron (new)',NEW,CL+BL)): tl.append((t,G,[k for k,ms in s for _ in range(max(1,round(ms/T)))]))
N=max(len(x[2]) for x in tl)+4; F2=[]
for f in range(N):
    S=Image.new('RGB',(3*W,H+40),(20,20,22)); d=ImageDraw.Draw(S)
    for i,(t,G,ks) in enumerate(tl): S.paste(cell(G,ks[min(f,len(ks)-1)],z,W-4,H),(i*W,40)); d.text((i*W+10,4),t,font=FT,fill='white')
    F2.append(S.quantize(255))
F2[0].save(dst+r'\tire-iron-3-moving.gif',save_all=True,append_images=F2[1:],duration=T,loop=0); print(N,'gif frames')
F2[6].convert('RGB').save(sys.argv[1]+'/gifcheck.png')
