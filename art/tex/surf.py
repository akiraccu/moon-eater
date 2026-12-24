from tx import *
N=512; c=np.arange(N)/N; X,Y=np.meshgrid(c,c)
def out(n,h,s,alb): sv(n+"_N",nrm(h,s)); sv(n+"_D",alb)
r=R(1)
# woven cloth: over/under threads with slub
k=64; a=(X*k)%1; b=(Y*k)%1; ch=((X*k).astype(int)+(Y*k).astype(int))%2; wa=np.sin(np.pi*a)*np.where(ch,1,.45); we=np.sin(np.pi*b)*np.where(ch,.45,1); h=np.maximum(wa,we); sl=perlin(N,8,r)*.3+perlin(N,64,r)*.25; out("T_Weave",h+sl,1.1,.62+.3*h+.35*(sl+.12*fbm(N,4,5,r)))
# leather / skin
w1,w2=worley(N,40,r); g=n01(w2-w1); h=np.minimum(g*3,1)+.35*fbm(N,8,5,r); out("T_Hide",h,1.6,.72+.18*np.minimum(g*3,1)+.28*fbm(N,4,6,r))
# hammered, scratched steel
h=fbm(N,16,4,r)*.6; sc=np.zeros((N,N)); im=Image.new("F",(N*3,N*3)); d=ImageDraw.Draw(im)
for _ in range(520):
    x,y=r.uniform(N*.8,N*2.2,2); t=r.normal(0,.5)+(r.random()<.25)*1.4; L=r.exponential(60)+12; d.line((x,y,x+L*math.cos(t),y+L*math.sin(t)),fill=float(r.uniform(.2,1)),width=1)
A=np.array(im); sc=sum(A[i*N:(i+1)*N,j*N:(j+1)*N] for i in range(3) for j in range(3)); sc=np.clip(sc,0,1); out("T_Steel",h-.5*sc,.9,np.clip(.55+.35*fbm(N,4,6,r)+.35*sc,0,1))
# plaited straw / rope (twist)
p=(X*10+Y*10)%1; q=((X-Y)*3)%1; h=np.sin(np.pi*p)**.6+.25*np.sin(2*np.pi*(X*70+Y*70))*.5+.2*perlin(N,64,r); out("T_Rope",h,1.8,.45+.42*np.sin(np.pi*p)**.8+.3*perlin(N,64,r))
u=(X*24)%1; v=(Y*24)%1; ck=((X*24).astype(int)+(Y*24).astype(int))%2; h=np.where(ck,np.sin(np.pi*u)**.5+.25*np.sin(2*np.pi*Y*24*5),np.sin(np.pi*v)**.5+.25*np.sin(2*np.pi*X*24*5)); out("T_Straw",h,1.2,.50+.32*h/1.2+.3*fbm(N,4,5,r))
# wood: stretched grain with chips (V along the grain)
base=zoom(perlin(N,64,r)[:N//16],(16,1),order=1,mode='wrap')[:N]; warp=fbm(N,4,3,r); gr=np.sin(2*np.pi*(X*18+warp*1.3))*.5+.5; gr=gr*.6+n01(gf(r.standard_normal((N,N)),(34,.7),mode='wrap'))*.8; chip=np.clip((fbm(N,6,6,r)-.18)*6,0,1); out("T_Wood",gr-.9*chip,1.3,np.clip(.35+.5*gr-.35*chip,0,1))
# stone
h=fbm(N,4,7,r,.58); w1,w2=worley(N,9,r); cr=np.clip(1-(w2-w1)*9,0,1)*np.clip(perlin(N,4,r)*3+.2,0,1); out("T_Stone",h*1.6-cr*.6,3.4,np.clip(.55+.5*h-.35*cr+.15*perlin(N,64,r),0,1))
# hair strands (V along strand)
s=n01(gf(r.standard_normal((N,N)),(60,.8),mode='wrap')); s2=n01(gf(r.standard_normal((N,N)),(90,5),mode='wrap')); h=s*.7+s2*.6; out("T_Hair",h,2.4,np.clip(.25+.9*(h-.35),0,1))
# scale lacing for the lamellar body
u=(X*12)%1; v=(Y*10)%1; pl=np.minimum(np.minimum(u,1-u)*9,1)*np.minimum(np.minimum(v,1-v)*7,1); dome=np.sin(np.pi*u)*.4; hole=np.exp(-(((u-.5)/.09)**2+((v-.22)/.09)**2)); h=pl*(1+dome)-hole*.8; out("T_Lamel",gf(h,.7,mode='wrap'),2.2,np.clip(.35+.55*pl-.4*hole+.2*fbm(N,8,4,r),0,1))
# water: sum of directional tiling waves
N2=1024; c=np.arange(N2)/N2; X2,Y2=np.meshgrid(c,c); h=np.zeros((N2,N2)); r=R(9)
for i in range(70): kx,ky=r.integers(-26,27,2); m=max(math.hypot(kx,ky),2); h+=np.sin(2*np.pi*(kx*X2+ky*Y2)+r.uniform(0,6.28))/m**1.25
h=h/h.std()+.25*fbm(N2,24,4,r); sv("T_Water_N",nrm(h,2.2))
w1,w2=worley(N,10,R(4)); sv("T_Noise",np.stack([n01(fbm(N,4,7,R(5))),n01(w1),n01(fbm(N,16,5,R(6))),R(7).random((N,N))],-1))
# moon
r=R(31); N=1024; c=np.linspace(-1,1,N); X,Y=np.meshgrid(c,c); rr=np.hypot(X,Y); h=.86+.08*fbm(N,6,7,r)
def blob(x,y,sx,sy,a,w): 
    ca,sa=math.cos(a),math.sin(a); u=(X-x)*ca+(Y-y)*sa; v=-(X-x)*sa+(Y-y)*ca; return np.clip(1.25-np.hypot(u/sx,v/sy)-w*fbm(N,5,6,r),0,1)
mare=np.zeros((N,N))
for q in ((-.34,-.36,.46,.20,.5,.75),(-.08,-.10,.34,.16,.9,.8),(.30,-.48,.24,.13,-.4,.8),(-.52,.06,.22,.40,.2,.8),(.42,-.10,.17,.12,.3,.7)): mare=np.maximum(mare,blob(*q))
h-=.40*np.clip(mare*1.5,0,1)*(.8+.35*fbm(N,9,6,r))
for _ in range(900):
    x,y=r.uniform(-1,1,2); s=min(r.pareto(2.2)*.004+.0035,.040); d=np.hypot(X-x,Y-y)/s; h+=np.where(d<2.6,(.13*np.exp(-((d-1)/.18)**2)-.09*np.exp(-(d/.75)**4)+.04*np.exp(-((d-1.4)/.6)**2))*min(1,.35+s*14),0)
for x,y,s in ((.18,.70,.022),(-.62,.30,.012),(.60,.22,.010)):
    t=np.arctan2(Y-y,X-x); d=np.hypot(X-x,Y-y); ray=np.clip(perlin(N,8,r)*.3+np.sin(t*9+x*9)*np.sin(t*17+3)*.6,0,1)*np.exp(-d*3.6); h+=.22*ray+.25*np.exp(-(d/s)**2)
h=np.clip(h,0,1.1); mask=np.clip((1-rr)*N/3,0,1); sv("T_Moon",np.stack([h*.98,h*.985,np.minimum(h*1.02,1),mask],-1))
