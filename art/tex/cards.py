from tx import *
S=1024
def petal_shape(n,notch=.16,wid=.62):
    c=np.linspace(-1,1,n); X,Y=np.meshgrid(c,c); y=(1-Y)/2; w=wid*np.sin(np.pi*np.clip(y,0,1)**.72)**.75; top=1-notch*np.exp(-(X/.16)**2); a=np.clip((w-np.abs(X))*n/5,0,1)*np.clip((top-y)*n/5,0,1)*np.clip(y*n/6,0,1); return a,X,y
a,X,y=petal_shape(256); vein=.5+.5*np.cos(X/(y+.25)*26); col=np.stack([np.full_like(y,.98),.74+.20*y-.05*vein,.80+.15*y-.03*vein],-1); sv("T_Petal",np.concatenate([col*(.82+.18*y)[...,None],a[...,None]],-1))
# blossom cluster
r=R(3); im=np.zeros((512,512,4)); pa=np.concatenate([col,a[...,None]],-1)
def stamp(dst,src,cx,cy,ang,sc,tint=1.):
    n=int(src.shape[0]*sc); H=dst.shape[0]; R_=int(n*.75); x0,x1,y0,y1=max(int(cx-R_),0),min(int(cx+R_),H),max(int(cy-R_),0),min(int(cy+R_),H)
    if x1<=x0 or y1<=y0: return
    X,Y=np.meshgrid(np.arange(x0,x1)-cx,np.arange(y0,y1)-cy); ca,sa=math.cos(ang),math.sin(ang); u=(X*ca+Y*sa)/sc+src.shape[1]/2; v=(-X*sa+Y*ca)/sc+src.shape[0]*1.0
    s=np.stack([map_coordinates(src[...,k],[v,u],order=1,cval=0) for k in range(4)],-1); al=s[...,3:]; d=dst[y0:y1,x0:x1]; d[...,:3]=d[...,:3]*(1-al)+s[...,:3]*tint*al; d[...,3:]=np.maximum(d[...,3:],al)
for i in range(30):
    x,y_=256+np.clip(r.normal(0,84,2),-140,140); z=i/30; base=r.uniform(0,6.28); sc=r.uniform(.24,.36); t=.45+.55*z
    for k in range(5): stamp(im,pa,x,y_,base+k*2*np.pi/5+r.normal(0,.08),sc*r.uniform(.9,1.05),t)
    X,Y=np.meshgrid(np.arange(512)-x,np.arange(512)-y_); g=np.exp(-(X**2+Y**2)/(2*(sc*18)**2))[...,None]; im[...,:3]=im[...,:3]*(1-.7*g)+np.array([.75,.22,.32])*t*.7*g
sv("T_Blossom",im)
c=np.linspace(0,1,256); X,Y=np.meshgrid(c,c); m=np.clip((.5-np.abs(X-.5))*22,0,1); st=.75+.25*np.sin(X*60); sv("T_Reed",np.stack([.55*st,.50*st,.34*st,m],-1))
r=R(8); a=np.zeros((256,256)); 
for i in range(420):
    y0=r.random(); s=r.choice([-1,1]); L=r.uniform(.12,.42)*(1-abs(y0-.45)*.8); t=np.linspace(0,1,60); px=.5+s*L*t; py=y0-.16*t+.10*t*t; ix=np.clip((px*255).astype(int),0,255); iy=np.clip((py*255).astype(int),0,255); a[iy,ix]=np.maximum(a[iy,ix],(1-t)**.5)
a=np.clip(gf(a,.7)*2.2,0,1); sv("T_Plume",np.stack([a*0+.86,a*0+.82,a*0+.72,a],-1))
m=np.clip((.5-np.abs(X-.5)-.02)*18,0,1); st=.7+.3*np.cos((X-.5)*30)*(1-Y*.3); sv("T_Lily",np.stack([.86*st,.045*st,.03*st,m],-1))
# ---- FX atlas: 4x4 cells of 256, white with alpha
C=256; A=np.zeros((1024,1024)); c=np.linspace(-1,1,C); X,Y=np.meshgrid(c,c); rr=np.hypot(X,Y); th=np.arctan2(Y,X); edge=np.clip((1-np.maximum(np.abs(X),np.abs(Y)))*10,0,1)
def cell(i,a): A[(i//4)*C:(i//4+1)*C,(i%4)*C:(i%4+1)*C]=np.clip(a,0,1)*edge
r=R(21); cell(0,np.exp(-rr**2*5.5)*np.clip(1.05-rr,0,1))
sp=np.zeros(C*4); 
for _ in range(46): a0=r.uniform(-np.pi,np.pi); w=r.uniform(.008,.05); L=r.uniform(.25,1)**1.4; sp=np.maximum(sp,0)
def rays(seed,n,wmin,wmax,pw):
    r=R(seed); o=np.zeros_like(rr)
    for _ in range(n): a0=r.uniform(-np.pi,np.pi); w=r.uniform(wmin,wmax); L=.3+.7*r.random()**pw; d=np.abs((th-a0+np.pi)%(2*np.pi)-np.pi); o=np.maximum(o,np.exp(-(d*rr/(w*(1-np.clip(rr/L,0,1))+1e-4))**2)*np.clip(1-rr/L,0,1)**.7)
    return o
cell(1,np.maximum(rays(5,34,.010,.030,1.6),np.exp(-rr**2*26)*1.3))                                        # impact burst
cell(2,np.exp(-(Y/.16)**2)*np.clip(1-np.abs(X)**3,0,1)*np.where(X>0,1,np.clip(1+X,0,1)**.7))               # spark streak, head at +X
cell(3,np.exp(-((rr-.86)/.030)**2)*(.75+.25*np.sin(th*7+1))+.25*np.exp(-((rr-.80)/.09)**2))                # thin ring
for k,s in ((4,31),(5,32)):
    n=n01(fbm(C,4,6,R(s))); cell(k,np.clip((n*1.5-.30)*np.clip(1.08-rr*1.12,0,1)**1.1*1.9,0,1)*.95)          # smoke/mist
cell(6,np.exp(-((X/.30)**2+((Y+.05)/.55)**2)**2)*.8+.5*np.exp(-(((X+.1)/.10)**2+((Y+.25)/.18)**2)))          # droplet
o=np.zeros_like(rr); r=R(41)
for _ in range(26):
    x0=r.uniform(-.7,.7); lean=x0*.45; H=r.uniform(.5,1.7)*(1-abs(x0)*.5); t=np.clip((1-Y)/H,0,1); w=.055*(1-t)**.6+.012; o=np.maximum(o,np.exp(-((X-(x0+lean*t))/w)**2)*(((1-Y)<H)*1.)*np.clip((1-t)*2,0,1))
n=n01(fbm(C,8,5,R(42))); cell(7,np.clip(o*(.5+.9*n)+.8*np.exp(-((Y-.92)/.10)**2)*np.clip(1-np.abs(X)*1.1,0,1),0,1)) # splash crown
p,_,_=petal_shape(C); cell(8,p)
cell(9,np.exp(-rr**2*60)+.35*np.exp(-rr**2*9))                                                              # ember
d1=np.hypot(X,Y); d2=np.hypot(X-.34,Y); cr=np.clip((.93-d1)*16,0,1)*np.clip((d2-.80)*12,0,1); cell(10,cr*(.55+.45*np.clip((d1-.5)*2,0,1)))   # crescent
cell(11,(np.exp(-(Y/.030)**2)*np.clip(1-np.abs(X),0,1)**1.6+.45*np.exp(-(Y/.10)**2)*np.clip(1-np.abs(X)*1.2,0,1)**3))                      # anamorphic flare
q=np.zeros_like(rr); im=Image.new("L",(C,C)); d=ImageDraw.Draw(im); d.polygon([(128,14),(176,120),(140,240),(92,150)],fill=235); d.polygon([(128,14),(140,240),(92,150)],fill=150); cell(12,np.array(im)/255.)
for k,s in ((13,51),(14,52)):
    r=R(s); o=np.zeros_like(rr); o+=np.exp(-(rr/.30)**4)
    for _ in range(60): a0=r.uniform(-np.pi,np.pi); L=r.uniform(.2,.92); w=r.uniform(.02,.07)*(1.2-L); x,y0=L*math.cos(a0),L*math.sin(a0); o=np.maximum(o,np.exp(-(((X-x)**2+(Y-y0)**2)/w**2)**2)); tt=np.clip(X*math.cos(a0)+Y*math.sin(a0),0,L); o=np.maximum(o,.9*np.exp(-(((X-tt*math.cos(a0))**2+(Y-tt*math.sin(a0))**2)/(.030*(1-tt/L*.7))**2)))
    cell(k,np.clip(o*1.4-.2*n01(fbm(C,16,3,R(s+5))),0,1))
cell(15,np.clip((.92-rr)*20,0,1)*np.clip((rr-.70)*14,0,1))
sv("T_Fx",np.stack([A*0+1,A*0+1,A*0+1,A],-1))
# trail: u = age, v = across (1 = tip)
H,W=128,512; u,v=np.meshgrid(np.linspace(0,1,W),np.linspace(0,1,H)); r=R(61); st=n01(gf(r.standard_normal((H,W)),(1.1,90))); st2=n01(gf(r.standard_normal((H,W)),(4,60))); a=(np.clip(1-u,0,1)**1.1)*(.20+.55*v**2.2+.85*np.exp(-((v-.95)/.035)**2)+.55*st*st2*2.*v)*np.clip(v*6,0,1)*np.clip((1-v)*40,0,1); sv("T_Trail",np.stack([a*0+1]*3+[np.clip(a,0,1)],-1))
