import sys,glob
from PIL import Image,ImageDraw
o=sys.argv[1]
for n in ('r-iron','r-club','r-chain'):
    fs=sorted(glob.glob(o+f'/{n}/frames/*.png')); print(n,len(fs),Image.open(fs[-1]).size)
    fs=fs[int(sys.argv[2]):]; W,H=200,150; c=10
    S=Image.new('RGB',(c*W,-(-len(fs)//c)*H)); d=ImageDraw.Draw(S)
    for i,f in enumerate(fs):
        S.paste(Image.open(f).convert('RGB').resize((W,H)),(i%c*W,i//c*H)); d.text((i%c*W+3,i//c*H+2),f[-8:-4],fill='yellow')
    S.save(o+f'/{n}.png'); print(S.size)
