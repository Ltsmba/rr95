import sys
from PIL import Image,ImageDraw
o=sys.argv[1]; n=sys.argv[2]; ks=[int(x) for x in sys.argv[3].split(',')]
W,H=560,460; c=4; S=Image.new('RGB',(c*W,-(-len(ks)//c)*H)); d=ImageDraw.Draw(S)
for i,k in enumerate(ks):
    im=Image.open(o+f'/{n}/frames/frame_{k:04d}.png').convert('RGB'); S.paste(im.crop((430,300,990,760)),(i%c*W,i//c*H)); d.text((i%c*W+4,i//c*H+4),str(k),fill='yellow')
S.save(o+f'/{n}-close.png')
