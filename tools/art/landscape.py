"""Original two-tone alpine print for the field guide. Offline art source."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
import numpy as np
import math, random
random.seed(2192)
rng=np.random.default_rng(2192)
W,H=2048,512
S=2
project = Path(__file__).resolve().parents[2]
out = project/'source'/'DZWebViewDemo'/'gui'
textures = project/'workspace'/'art'
assert out.resolve() == out and textures.resolve() == textures
textures.mkdir(exist_ok=True, parents=True)
x,y=np.meshgrid(np.arange(W),np.arange(H))
def color(hexcode):
    return np.array(list(bytes.fromhex(hexcode.lstrip('#'))),dtype=float)
def lerp(a,b,fac):
    return a+(b-a)*np.clip(fac,0,1)[:,:,None]
sky=lerp(color('57969c'),color('f9d798'),(y+16)/304)
sky=lerp(sky,color('ffd593'),np.exp(-((x-1460)/354)**2-((y-200)/160)**2)*0.86)
scene=Image.fromarray(sky.astype('uint8')).resize((W*S,H*S))
d=ImageDraw.Draw(scene)
def poly(points,col):
    d.polygon([(int(i*S),int(j*S)) for i,j in points],fill=col)
def line(points,col,width=1):
    d.line([(int(i*S),int(j*S)) for i,j in points],fill=col,width=round(width*S),joint='curve')
def circle(cx,cy,r,col):
    d.ellipse(tuple(round(e*S) for e in (cx-r,cy-r,cx+r,cy+r)),fill=col)
def ridgeline(points,rough):
    path=[]
    def rec(ax,ay,bx,by):
        n=bx-ax
        if n<4:
            path.append((ax,ay));return
        cx=(ax+bx)*0.5
        cy=(ay+by)*0.5+rough*random.uniform(-1,1)*n**0.72
        rec(ax,ay,cx,cy)
        rec(cx,cy,bx,by)
    for i in range(len(points)-1):rec(*points[i],*points[i+1])
    path.append(points[-1])
    return path
def field(points,rough,col):
    p=ridgeline(points,rough)
    poly(p+[(p[-1][0],560),(p[0][0],560)],col)
    return p
def pine(cx,bottom,height,col,width=1):
    top=bottom-height
    w=height*0.14*width
    line([(cx,top),(cx,bottom)],col,max(0.75,height*.019))
    n=int(max(3,min(12,height/11)))
    for i in range(n):
        k=(i+1)/n
        tip=top+i*height*0.72/n
        base=top+(k*0.69+0.16)*height
        for side in (1,-1):
            reach=w*side*(0.12+k)*random.uniform(.78,1.13)
            poly([(cx,tip),(cx+reach*.52,base-(base-tip)*.39),(cx+reach*.46,base-(base-tip)*.36),(cx+reach,base),(cx+reach*.45,base-(base-tip)*.08),(cx+reach*.58,base+(base-tip)*.08),(cx,base-(base-tip)*.05)],col)
def trees(path,small,large,step,col):
    xx,yy=zip(*path)
    for i in range(int(xx[0]),int(xx[-1]),step):
        pos=i+random.uniform(-step,step)
        h=random.uniform(small,large)
        pine(pos,float(np.interp(pos,xx,yy))+h*.19,h,col,random.uniform(.65,1.15))
circle(1470,191,105,'#ffe1a2')
circle(1470,191,101,'#ffc367')
circle(1470,191,87,'#ffbe58')
# Long, still clouds on a clear morning.
for i in range(19):
    cx=random.randrange(945,2050);cy=random.randrange(88,245)
    w=random.randrange(45,209)
    if abs(cx-1470)<127 and cy<184:continue
    poly([(cx-w,cy),(cx-w*.46,cy-2),(cx-w*.35,cy-5),(cx,cy-5),(cx+16,cy-2),(cx+w*.51,cy)],'#ffe4b1')
far=field([(0,145),(880,169),(1078,151),(1176,201),(1323,142),(1415,207),(1495,221),(1608,174),(1734,223),(1890,120),(2048,187)],.72,'#91b4aa')
ridge=field([(0,80),(668,176),(856,144),(933,187),(1052,96),(1146,210),(1253,174),(1381,264),(1510,257),(1671,152),(1753,207),(1810,155),(1958,198),(2048,160)],.68,'#588989')
for peak in [(1052,97),(1254,175),(1673,152),(1810,155)]:
    px,py=peak
    poly(ridgeline([(px-8,py+16),(px+2,py+3),(px+67,py+61)],.48)+[(px+24,py+38),(px+37,py+73),(px+1,py+27),(px-27,py+49)],'#acc7ad')
field([(0,180),(690,146),(842,204),(978,191),(1169,282),(1296,246),(1449,297),(1580,235),(1723,282),(1933,186),(2048,168)],.52,'#426f71')
hill=field([(0,208),(740,208),(999,240),(1219,314),(1392,305),(1542,337),(1709,262),(1884,217),(2048,134)],.35,'#31595c')
trees(hill,5,24,4,'#31595c')
# Sliver of water between the headlands.
poly([(967,336),(1955,336),(1784,441),(970,441)],'#a3bfab')
for i in range(131):
    cx=random.randrange(1130,1720)
    cy=random.randint(337,434)
    line([(cx,cy),(cx+random.uniform(2,58),cy)],random.choice(['#6e9a94','#d2cfa1','#c7cfa6']),1)
for i in range(55):
    cx=random.gauss(1470,34)
    cy=random.randint(337,420)
    line([(cx,cy),(cx+random.uniform(2,22),cy)],'#ffde8e',1.4)
hill=field([(0,310),(914,327),(1055,295),(1183,339),(1315,357),(1400,383),(1475,415),(1526,385),(1640,355),(1740,305),(1815,326),(1914,273),(2048,271)],.35,'#254b50')
trees(hill[:len(hill)//2],14,58,5,'#254b50')
trees(hill[-len(hill)//3:],15,65,6,'#254b50')
# The lookout on the right ridge.
ink='#142f36'
tx=1709
for side in [-1,1]:
    line([(tx+side*17,225),(tx+side*32,354)],ink,5)
    line([(tx+side*23,345),(tx-side*24,270)],ink,3)
    line([(tx+side*17,225),(tx-side*24,274)],ink,3)
    line([(tx+side*29,219),(tx+side*16,243)],ink,4)
for k in range(3):
    j=229+42*k
    line([(tx-22-k*4,j),(tx+22+k*4,j)],ink,4)
line([(tx-75,325),(tx-13,228)],ink,4)
line([(tx-72,306),(tx-14,214)],ink,2)
poly([(tx-27,218),(tx-27,178),(tx+27,178),(tx+27,218)],ink)
for i in range(-2,3):
    poly([(tx+i*10-4,185),(tx+i*10+4,185),(tx+i*10+4,199),(tx+i*10-4,199)],'#ffc977' if i<1 else '#86ada2')
poly([(tx-39,181),(tx-12,161),(tx+16,161),(tx+40,181)],ink)
line([(tx-13,160),(tx-38,181)],'#ffc97d',2)
line([(tx+10,162),(tx+10,90)],ink,2)
line([(tx-3,114),(tx+22,114)],ink,1)
line([(tx+15,119),(tx+25,160)],ink,1)
line([(tx-43,219),(tx+43,219)],ink,6)
line([(tx-43,205),(tx+43,205)],ink,1.75)
for dx in range(-42,43,7):
    line([(tx+dx,205),(tx+dx,218)],ink,1.5)
circle(tx+10,90,2,'#ffd380')
for bx,by,span in [(1250,105,19),(1282,124,10),(1310,95,14),(1542,164,11),(1569,153,8)]:
    line([(bx-span,by-5),(bx-5,by-3),(bx,by+1),(bx+5,by-5),(bx+span,by-8)],ink,2)
hill=field([(0,127),(624,120),(793,223),(911,278),(1027,370),(1254,386),(1455,450),(1562,397),(1648,362),(1739,314),(1814,343),(1934,252),(2048,232)],.45,ink)
trees(hill[:len(hill)//2],34,124,8,ink)
trees(hill[-len(hill)//6:],42,154,10,ink)
for px,ph in [(1620,88),(1650,80),(1778,110),(1810,82),(1860,158),(1908,191),(2020,241)]:
    pine(px,358,ph,ink)
front='#0b252a'
p=field([(0,312),(735,271),(927,365),(1154,414),(1260,492),(1426,529),(1599,460),(1704,427),(1883,392),(2048,354)],.52,front)
trees(p,17,100,10,front)
for px,ph in [(850,302),(934,205),(991,189),(1034,137),(1926,285),(1988,349),(2034,302)]:pine(px,448,ph,front)
# Keep the text area legible for both renderers.
art=np.asarray(scene.resize((W,H),Image.Resampling.LANCZOS),dtype=float)
f=np.clip((x-525)/654,0,1)
f=f*f*(3-2*f)
art=lerp(lerp(color('132d30'),color('0c2429'),y/H),art,f)
grain=rng.standard_normal((H,W,1))*(1+3*f[:,:,None])
art=Image.fromarray(np.clip(art+grain,0,255).astype('uint8'))
art.save(out/'lookout.png', optimize=True)
art.save(textures/'lookout_co.tga')
