"""Original illustrated topographic print, rendered offline. No runtime dependencies."""
from pathlib import Path
from PIL import Image, ImageDraw
import numpy as np
import math
from random import Random

project = Path(__file__).resolve().parents[2]
source = project/'source'/'DZWebViewDemo'/'gui'
textures = project/'workspace'/'art'
assert source.resolve() == source and textures.resolve() == textures
textures.mkdir(exist_ok=True, parents=True)
N = 1536
seed = Random(379)
rng = np.random.default_rng(379)
x, y = (np.indices((N, N), dtype=np.float32)[::-1]+0.5) / N
def tone(html):
    return np.array(list(bytes.fromhex(html)), dtype=np.float32)
def merge(a,b,t):
    return a+(b-a)*t[:,:,None]
def bell(x0,y0,sx,sy):
    return np.exp(-((u-x0)**2/sx**2+(v-y0)**2/sy**2))
u = x+.034*np.sin(17*y+4*x)+.013*np.cos(39*x-12*y)+.004*np.sin(65*y+24*x)
v = y+.015*np.cos(x*16)+.012*np.sin(x*18+y*35)+.004*np.cos(x*22+y*74)
h = (.7*bell(.54,.33,.18,.09)+.86*bell(.07,.43,.18,.16)+.7*bell(.97,.72,.37,.23)
    +.5*bell(.32,.01,.35,.21)+.42*bell(.27,.97,.21,.14)+.46*bell(.94,.22,.12,.15)
    +.45*bell(.76,.38,.36,.12)+.39*bell(.38,.61,.11,.17)+.025*np.cos(16*u-21*v))
height = h + .005*np.sin(x*69+y*102)+.003*np.sin(x*120-y*59)
shade = np.clip(np.gradient(height,axis=1)*135+np.gradient(height,axis=0)*80,-.5,.45)
base = merge(tone('153636'),tone('50705a'),(.12+np.clip(h+shade,0,1)*.84))
lev = height*25
minor = np.minimum(lev%1, 1-lev%1)
major = np.minimum(lev%5, 5-lev%5)
derivative = np.maximum(.028,np.hypot(*np.gradient(lev)))
opacity = .15*np.clip(1.5-minor/derivative,0,1)+.2*np.clip(2.2-major/derivative,0,1)
base = merge(base,tone('b5c99f'),opacity)
im = Image.fromarray(np.uint8(np.clip(base,0,255)),'RGB')
pen = ImageDraw.Draw(im,'RGBA')
S = N / 440
def pt(p):
    return (round(p[0]*S), round(p[1]*N/660))
def stroke(path,col,w):
    pen.line([pt(p) for p in path],col,round(S*w),joint='curve')
def patch(path,col):
    pen.polygon([pt(p) for p in path],col)
def ring(x,y,r,c,w):
    a,b=pt((x-r,y-r))
    c1,d=pt((x+r,y+r))
    pen.ellipse((a,b,c1,d),outline=c,width=round(w*S))
def smooth(path,k=3):
    for i in range(k):
        out=[path[0]]
        for (x0,y0),(x1,y1) in zip(path,path[1:]):
            out.extend([(.75*x0+.25*x1,.75*y0+.25*y1),(.25*x0+.75*x1,.25*y0+.75*y1)])
        path=out+[path[-1]]
    return path
def dash(path,col,width,on,off):
    dist=0
    for (x0,y0),(x1,y1) in zip(path,path[1:]):
        step=0
        length=math.hypot(x1-x0,y1-y0)
        while step<length:
            phase=(dist+step)%(on+off)
            end=min(length,step+max(.02,on-phase if phase<on else on+off-phase))
            if phase<on:
                stroke([(x0+(x1-x0)*p/length,y0+(y1-y0)*p/length) for p in (step,end)],col,width)
            step=end
        dist+=length
# A meandering creek and two pools.
river = smooth([(-12,611),(60,590),(55,556),(107,547),(141,557),(188,487),(158,462),
                (173,442),(129,406),(192,365),(209,384),(243,349),(305,356),(339,299),(359,280),(373,228),(464,198)])
stroke(river,'#102f32',12)
stroke(river,'#528e91',8)
stroke(river,'#61a6a1',4)
for cx,cy,rx,ry in [(174,378,34,23),(65,565,35,20)]:
    path=[]
    for j in range(70):
        t=j/70*2*math.pi
        r=1+.06*math.cos(t*6)+.12*math.sin(t*3)+.055*math.sin(t*11)
        path.append((cx+math.cos(t)*rx*r,cy+math.sin(t)*ry*r+8*math.cos(t)))
    patch(path,'#569793')
    for i in range(12):
        xc=cx+seed.uniform(-rx*.65,rx*.65)
        yc=cy+seed.uniform(-ry*.45,ry*.45)
        stroke([(xc-5,yc),(xc+5,yc)],(176,211,193,105),.8)
# Trails, contour grid and cabin clusters.
for road in [
    [(-10,478),(86,520),(189,535),(272,591),(364,604),(476,651)],
    [(115,521),(66,472),(53,396),(69,373),(31,301),(71,262),(53,199),(-15,184)],
    [(464,126),(389,161),(363,196),(320,194),(288,230),(171,182),(143,83),(164,-12)],
    [(267,593),(321,502),(384,482),(459,417)]]:
    road=smooth(road)
    stroke(road,(14,45,44,194),5)
    stroke(road,(229,222,179,137),2.6)
    dash(road,(60,89,69,175),.8,3,4)
for i in range(10,450,86):
    stroke([(i,0),(i,660)],(230,226,176,36),.6)
for j in range(24,670,86):
    stroke([(0,j),(440,j)],(230,226,176,36),.6)
    for i in range(10,450,86):
        stroke([(i-3,j),(i+3,j)],(221,226,187,85),.7)
        stroke([(i,j-3),(i,j+3)],(221,226,187,85),.7)
for x0,y0 in [(113,534),(92,505),(374,485),(48,285),(322,188)]:
    for i in range(5):
        tx,ty=x0+seed.uniform(-14,14),y0+seed.uniform(-11,11)
        patch([(tx,ty),(tx+6,ty+2),(tx+5,ty+6),(tx-1,ty+4)],(220,213,182,170))
for cx,cy in [(68,188),(101,365),(388,391),(256,291),(244,518),(353,548),(310,110),(25,540)]:
    for i in range(9):
        px = cx+seed.uniform(-20,20)
        py = cy+seed.uniform(-17,17)
        stroke([(px,py-1),(px,py+2)],(191,207,168,127),.8)
        patch([(px-3,py),(px,py-7),(px+3,py)],(191,207,168,127))
# The three round markers are HTML controls, not baked into the artwork.
route = smooth([(105.6,528),(94,492),(143,469),(92,431),(73,380),(102,355),(78,317),
                (151,308),(133,266),(165,224),(193.6,204.6),(221,198),(267,237),(264,278),
                (338,268),(351,296),(303,323),(305,351),(316.8,382.8),(358,435),(326,457),
                (278,441),(275,482),(216,487),(206,528),(180,552),(105.6,528)])
stroke(route,(15,34,29,189),7)
stroke(route,'#f4a358',3.5)
dash(route,'#fff0aa',1.5,6,5)
for px,py in [(133,279),(241,217),(270,475),(350,432),(94,410)]:
    ring(px,py,3,'#fff6c9',1.5)
a = np.asarray(im,dtype=np.float32)
a = merge(a,tone('0b2929'),np.clip((.32-y)*4.45,0,.99)+np.clip((y-.76)*4.7,0,1))
a += rng.normal(0,2.1,(N,N,1))
im = Image.fromarray(np.clip(a,0,255).astype('uint8'))
im=im.resize((1024,1024),Image.Resampling.LANCZOS)
im.save(source/'north.png', optimize=True)
im.save(textures/'north_co.tga')

# Keep the compass circular even when the panel has a landscape aspect ratio.
rose = Image.new('RGBA', (256, 256))
ink = ImageDraw.Draw(rose)
ink.ellipse((40, 56, 216, 232), outline=(222, 232, 202, 156), width=4)
for dx, dy in [(84, 0), (-84, 0), (0, 84), (0, -84)]:
    ink.line([(128+dx*.83, 144+dy*.83), (128+dx*1.15, 144+dy*1.15)], (239, 242, 208, 198), 4)
ink.polygon([(128, 72), (96, 188), (128, 164), (160, 188)], '#f7edca')
ink.polygon([(128, 72), (128, 164), (160, 188)], '#e29854')
ink.line([(114, 38), (114, 9), (142, 38), (142, 9)], '#ffefca', 5)
rose = rose.resize((128, 128), Image.Resampling.LANCZOS)
rose.save(source/'compass.png', optimize=True)
rose.save(textures/'compass_ca.tga')
