import numpy as np, math
from PIL import Image,ImageDraw,ImageFilter
from scipy.ndimage import gaussian_filter as gf, map_coordinates, zoom
O="K:/art/data/tex/"
def R(s): return np.random.default_rng(s)
def sv(n,a):
    a=np.clip(a,0,1); Image.fromarray((a*255+.5).astype('u1')).save(O+n+".png")
def perlin(n,f,r):
    """tiling gradient noise"""
    g=r.uniform(0,2*np.pi,(f,f)); G=np.stack([np.cos(g),np.sin(g)],-1); c=np.linspace(0,f,n,endpoint=False); x,y=np.meshgrid(c,c); xi,yi=x.astype(int),y.astype(int); xf,yf=x-xi,y-yi; u,v=xf**3*(xf*(xf*6-15)+10),yf**3*(yf*(yf*6-15)+10)
    def d(a,b): g=G[(yi+b)%f,(xi+a)%f]; return g[...,0]*(xf-a)+g[...,1]*(yf-b)
    return ((d(0,0)*(1-u)+d(1,0)*u)*(1-v)+(d(0,1)*(1-u)+d(1,1)*u)*v)*1.4
def fbm(n,f,o,r,g=.5): return sum(perlin(n,f*2**i,r)*g**i for i in range(o))
def worley(n,f,r):
    p=r.random((f,f,2)); c=np.linspace(0,f,n,endpoint=False); x,y=np.meshgrid(c,c); xi,yi=x.astype(int),y.astype(int); b=np.full((n,n),9.); b2=b.copy()
    for a in (-1,0,1):
        for d in (-1,0,1):
            q=p[(yi+d)%f,(xi+a)%f]; k=np.hypot(xi+a+q[...,0]-x,yi+d+q[...,1]-y); b2=np.where(k<b,b,np.minimum(b2,k)); b=np.minimum(b,k)
    return b,b2
def nrm(h,s):
    dx=(np.roll(h,-1,1)-np.roll(h,1,1))*s; dy=(np.roll(h,-1,0)-np.roll(h,1,0))*s; z=np.ones_like(h); l=np.sqrt(dx*dx+dy*dy+1); return np.stack([-dx/l,dy*-1/l*-1*-1,z/l],-1)*.5+.5
def n01(a): return (a-a.min())/(a.max()-a.min()+1e-9)
def rgba(rgb,a): return np.concatenate([np.broadcast_to(rgb,a.shape+(3,)),a[...,None]],-1)
