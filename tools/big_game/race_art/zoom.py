from bob import *
from PIL import ImageDraw
R=np.load(out+'/remap.npy'); pal=np.load(out+'/pal.npy')
F=frames('HIBOB.DAT'); L=frames('LOBOB.DAT')
BOX={141:(0,0,40,40),142:(0,0,40,40),143:(0,20,40,40),144:(40,0,70,36),156:(0,0,40,40),157:(0,0,44,30),158:(0,10,40,40),159:(40,0,82,40),160:(20,0,62,40),161:(14,0,60,40),162:(86,24,128,54),163:(0,0,36,46)}
def view(G,k,b,z,div=1):
    a=G[k-1]; x0,y0,x1,y1=[v//div for v in b]; a=a[y0:y1,x0:x1]; im=np.where((a>0)[...,None],pal[R[2][a]],np.array([90,100,150],np.uint8)).astype(np.uint8)
    im=Image.fromarray(im).resize((a.shape[1]*z,a.shape[0]*z),0); d=ImageDraw.Draw(im)
    for x in range(a.shape[1]):
        if (x+x0)%5==0: d.line((x*z,0,x*z,im.height),fill=(150,60,150) if (x+x0)%10==0 else (110,90,130)); (x+x0)%10==0 and d.text((x*z+2,0),str(x+x0),fill='white')
    for y in range(a.shape[0]):
        if (y+y0)%5==0: d.line((0,y*z,im.width,y*z),fill=(150,60,150) if (y+y0)%10==0 else (110,90,130)); (y+y0)%10==0 and d.text((0,y*z+1),str(y+y0),fill='yellow')
    return im
if __name__=='__main__':
    for part,ks in enumerate(((141,142,143,144,156,157),(158,159,160,161,162,163))):
        S=Image.new('RGB',(3*640,2*660)); d=ImageDraw.Draw(S)
        for i,k in enumerate(ks): im=view(F,k,BOX[k],14); S.paste(im,(i%3*640,i//3*660+12)); d.text((i%3*640+300,i//3*660),str(k),fill='white')
        S.save(out+f'/zoom{part}.png')
