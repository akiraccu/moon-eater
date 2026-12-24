from tx import *
from scipy.interpolate import splprep,splev
def path(pts,n=700):
    p=np.array(pts,float)
    if len(p)==2: t=np.linspace(0,1,n)[:,None]; return p[0]*(1-t)+p[1]*t
    d=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]); d/=d[-1]; t=np.linspace(0,1,n)
    # centripetal-ish catmull through points with corner preservation handled by duplicated points
    m=np.zeros_like(p); m[1:-1]=(p[2:]-p[:-2])/(d[2:]-d[:-2])[:,None]; m[0]=(p[1]-p[0])/(d[1]-d[0]); m[-1]=(p[-1]-p[-2])/(d[-1]-d[-2]); i=np.clip(np.searchsorted(d,t,'right')-1,0,len(p)-2); h=(d[i+1]-d[i])[:,None]; u=((t-d[i])[:,None])/h; return (2*u**3-3*u**2+1)*p[i]+(u**3-2*u**2+u)*h*m[i]+(-2*u**3+3*u**2)*p[i+1]+(u**3-u**2)*h*m[i+1]
def brush(A,P,w,seed,dry=.35,ink=1.,flat=.0):
    """bristle brush. A: canvas (H,W). P: path px (n,2). w: width profile px(n)"""
    r=R(seed); H,W=A.shape; n=len(P); L=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))]); m=int(L[-1]*1.6)+8; s=np.linspace(0,L[-1],m); P=np.stack([np.interp(s,L,P[:,k]) for k in (0,1)],1); w=np.interp(s,L,w); T=np.gradient(gf(P,(3,0)),axis=0); T/=np.linalg.norm(T,axis=1,keepdims=True)+1e-9; N=np.stack([-T[:,1],T[:,0]],1)
    B=int(w.max()*2.4)+10; u=s/max(L[-1],1); wob=gf(r.standard_normal((m,)),30)*4
    for b in range(B):
        o=-1+2*b/(B-1)+r.normal(0,.01); lump=gf(r.standard_normal(m),14); lump/=lump.std()+1e-6; load=r.uniform(.55,1.25)*ink; v=load-dry*(u**1.5)*(1.1+.9*abs(o))-.20*np.abs(o)**6; k=v+.16*lump*(.25+u)>r.uniform(.05,.42)*(.4+dry); edge=1+.035*gf(r.standard_normal(m),9)*6
        q=P+N*(o*w*edge+wob*.02*w)[:,None]; x=q[:,0]; y=q[:,1]; ok=k&(x>=1)&(x<W-2)&(y>=1)&(y<H-2); x,y=x[ok],y[ok]; ix,iy=x.astype(int),y.astype(int); fx,fy=x-ix,y-iy; al=np.clip(.75+.35*v[ok],0,1)
        for dx,dy,ww in ((0,0,(1-fx)*(1-fy)),(1,0,fx*(1-fy)),(0,1,(1-fx)*fy),(1,1,fx*fy)): np.maximum.at(A,(iy+dy,ix+dx),np.minimum(al*ww*2.2,1))
    return A
def prof(kind,n,w):
    t=np.linspace(0,1,n); f=np.interp
    if kind=='h': a=f(t,[0,.05,.16,.5,.86,.95,1],[.55,1.05,.82,.66,.86,1.08,.62])
    elif kind=='v': a=f(t,[0,.05,.15,.6,.94,1],[.6,1.1,.92,.86,1.0,.6])
    elif kind=='l': a=f(t,[0,.06,.25,.7,1],[.6,1.1,.95,.62,.05])            # left sweep, needle end
    elif kind=='r': a=f(t,[0,.12,.55,.80,.90,1],[.22,.45,.86,1.42,1.12,.04])  # right sweep, broad foot
    elif kind=='k': a=f(t,[0,.05,.45,.55,.85,.93,1],[.55,1.,.8,1.1,.92,.8,.05])  # fold with a hook
    elif kind=='f': a=f(t,[0,.05,.40,.52,.9,1],[.5,.95,.75,1.12,.9,.6])       # fold
    elif kind=='d': a=f(t,[0,.55,1],[.15,1.25,.35])
    elif kind=='u': a=f(t,[0,.2,1],[.8,1.,.04])
    return a*w
c2=lambda a,b,t:(a[0]*(1-t)+b[0]*t,a[1]*(1-t)+b[1]*t)
def fold(a,b,c,*rest): return [a,c2(a,b,.5),c2(a,b,.93),b,c2(b,c,.08),c2(b,c,.55),c,*rest]
K={
'shi':[('h',[(.11,.215),(.5,.185),(.89,.165)]),('l',[(.38,.20),(.33,.38),(.23,.52),(.09,.64)]),('l',fold((.29,.40),(.51,.365),(.43,.66),(.28,.84),(.10,.96))),('d',[(.24,.55),(.31,.60),(.37,.68)]),('l',[(.88,.35),(.76,.47),(.60,.55)]),('k',[(.60,.27),(.595,.5),(.60,.76),(.66,.88),(.80,.895),(.92,.86),(.945,.80),(.94,.68)])],
'ki':[('l',[(.45,.04),(.36,.18),(.12,.35)]),('l',fold((.38,.155),(.67,.13),(.60,.24),(.50,.335))),('h',[(.21,.365),(.5,.345),(.92,.315)]),('l',[(.25,.37),(.23,.62),(.03,.97)]),('k',fold((.40,.49),(.75,.465),(.74,.63),(.70,.69),(.60,.655))),('k',[(.395,.485),(.385,.70),(.41,.85),(.50,.905),(.74,.905),(.91,.87),(.945,.81),(.94,.70)])],
'kai':[('v',[(.15,.13),(.155,.5),(.17,.93)]),('f',fold((.15,.15),(.87,.12),(.86,.94))),('v',[(.35,.35),(.355,.5),(.37,.70)]),('f',fold((.35,.36),(.66,.345),(.645,.69))),('h',[(.37,.67),(.5,.665),(.65,.655)]),('h',[(.17,.875),(.5,.865),(.86,.855)])],
'sei':[('l',[(.29,.09),(.23,.27),(.09,.43)]),('h',[(.23,.285),(.5,.265),(.86,.245)]),('h',[(.20,.565),(.5,.545),(.81,.525)]),('v',[(.525,.03),(.525,.45),(.52,.91)]),('h',[(.05,.925),(.5,.905),(.96,.885)])],
'getsu':[('l',[(.27,.08),(.275,.45),(.23,.74),(.08,.97)]),('k',fold((.27,.10),(.79,.075),(.785,.80),(.76,.915),(.64,.84))),('h',[(.285,.345),(.5,.335),(.775,.325)]),('h',[(.28,.585),(.5,.575),(.775,.565)])],
'kuu':[('v',[(.045,.31),(.05,.48),(.075,.68)]),('f',fold((.045,.32),(.285,.305),(.265,.65))),('h',[(.075,.63),(.17,.625),(.265,.615)]),('l',[(.655,.02),(.55,.18),(.33,.36)]),('r',[(.655,.05),(.77,.18),(.985,.315)]),('h',[(.545,.285),(.65,.28),(.765,.27)]),('f',fold((.49,.40),(.835,.38),(.81,.65))),('h',[(.505,.51),(.65,.505),(.81,.495)]),('h',[(.50,.635),(.65,.63),(.81,.62)]),('u',[(.49,.40),(.49,.70),(.485,.95),(.53,.93),(.65,.82)]),('l',[(.93,.66),(.84,.74),(.71,.785)]),('r',[(.59,.67),(.72,.83),(.99,.965)])],
'raku':[('h',[(.08,.165),(.5,.15),(.93,.135)]),('v',[(.33,.045),(.335,.15),(.35,.27)]),('v',[(.665,.035),(.65,.15),(.63,.26)]),('d',[(.09,.33),(.15,.37),(.21,.43)]),('d',[(.045,.52),(.105,.56),(.165,.62)]),('u',[(.075,.95),(.14,.86),(.275,.67)]),('l',[(.525,.28),(.45,.42),(.31,.56)]),('l',fold((.49,.375),(.785,.345),(.64,.56),(.48,.68),(.27,.77))),('r',[(.45,.43),(.68,.59),(.985,.70)]),('v',[(.455,.715),(.46,.8),(.475,.965)]),('f',fold((.46,.73),(.825,.71),(.80,.95))),('h',[(.475,.905),(.63,.90),(.80,.89)])]}
def kanji(nm,strokes,n=1100,w=36,seed=1,dry=.32,splat=26):
    A=np.zeros((n,n)); m=n*.09; r=R(seed+200)
    for i,(k,p) in enumerate(strokes):
        P=path(p)*(n-2*m)+m; brush(A,P,prof(k,len(P),w*(.92 if len(strokes)<8 else .72)),seed*31+i,dry)
    for _ in range(splat):
        x,y=r.uniform(.05,.95,2)*n; s=r.pareto(2.2)*2+1.2; s=min(s,9); Y,X=np.mgrid[max(int(y-14),0):min(int(y+14),n),max(int(x-14),0):min(int(x+14),n)]; A[Y,X]=np.maximum(A[Y,X],np.clip(s-np.hypot(X-x,(Y-y)*r.uniform(.7,1.3)),0,1))
    A=np.clip(gf(A,1.1)*1.18,0,1); a=np.array(Image.fromarray((A*255).astype('u1')).resize((512,512),Image.LANCZOS))/255.; sv(nm,rgba((1,1,1),a)); return a
for i,k in enumerate(K): kanji("U_k_"+k,K[k],seed=i+3)
# brush bars
def bar(nm,W,H,w,seed,dry,passes=1,taper=.0,wave=.03):
    A=np.zeros((H*2,W*2)); r=R(seed)
    for q in range(passes):
        t=np.linspace(0,1,500); y=H*(1+(q-(passes-1)/2)*w*.55+wave*np.sin(t*4+r.uniform(0,6))+wave*.6*np.sin(t*9+q)); P=np.stack([W*2*(.03+.93*t+r.uniform(-.015,.015)),y],1); pr=np.interp(t,[0,.02,.10,.7,.93,1],[.35,.85,1,.9,.72,.15 if taper else .5])*H*w; brush(A,P,pr,seed*7+q,dry)
    A=np.clip(gf(A,1.2)*1.2,0,1); a=np.array(Image.fromarray((A*255).astype('u1')).resize((W,H),Image.LANCZOS))/255.; sv(nm,rgba((1,1,1),a))
bar("U_bar0",1024,128,.62,11,.55); bar("U_bar1",1024,128,.50,12,.85,2,1); bar("U_bar2",1024,192,.42,13,.40,3); bar("U_bar3",512,96,.60,14,.75)
# enso (title + loading)
t=np.linspace(-1.9,4.05,900); P=np.stack([1024+760*np.cos(t)*(1+.02*np.sin(3*t)),1024+745*np.sin(t)],1); A=np.zeros((2048,2048)); brush(A,P,np.interp(np.linspace(0,1,900),[0,.05,.5,.85,1],[40,92,78,60,20]),77,.80); A=np.clip(gf(A,1.4)*1.2,0,1); sv("U_enso",rgba((1,1,1),np.array(Image.fromarray((A*255).astype('u1')).resize((1024,1024),Image.LANCZOS))/255.))
# aged paper over dark wood, menu ground
r=R(70); H,W=768,1366; g=zoom(fbm(512,3,7,r),(H/512,W/512),order=1); fib=n01(gf(r.standard_normal((H,W)),(1,26))); X,Y=np.meshgrid(np.linspace(-1,1,W),np.linspace(-1,1,H)); vg=np.clip(1.12-.55*(X**2*.8+Y**2),0,1.1); b=np.array([.42,.33,.215])[None,None]*(1+.42*g[...,None]+.16*(fib[...,None]-.5))*vg[...,None]; stain=np.clip((fbm(512,5,5,r)-.12)*3,0,1); stain=zoom(stain,(H/512,W/512),order=1); b*=(1-.28*stain)[...,None]; sv("U_paper",b)
# ink-black panel with a worn double gilt border and cloud corners (9-slice: 64 px margins of 512)
n=1024; A=np.zeros((n,n,4)); c=np.arange(n); X,Y=np.meshgrid(c,c); e=np.minimum(np.minimum(X,n-1-X),np.minimum(Y,n-1-Y)); r=R(71); nz=fbm(1024,8,6,r); body=np.array([.030,.026,.024])*(1+.8*nz[...,None]); A[...,:3]=body; A[...,3]=np.clip((e-14+nz*5)/5,0,1)*.93
gold=np.array([.62,.47,.24])*(1+.7*nz[...,None]); wear=np.clip(1.15-1.5*np.clip(perlin(n,24,r)*1.6+.25*perlin(n,64,r),0,1),0,1)
def ln(m,col): A[...,:3]=A[...,:3]*(1-m[...,None])+col*m[...,None]
ln(np.clip(1-np.abs(e-28)/3.0,0,1)*wear,gold); ln(np.clip(1-np.abs(e-40)/1.4,0,1)*wear*.75,gold)
cx=np.minimum(X,n-1-X).astype(float); cy=np.minimum(Y,n-1-Y).astype(float); orn=np.zeros((n,n))
for (ox,oy,rd,t0) in ((58,58,22,2.4),(96,46,13,2.2),(46,96,13,2.2),(80,80,9,2.),(126,42,8,1.8),(42,126,8,1.8)):
    d=np.hypot(cx-ox,cy-oy); orn=np.maximum(orn,np.clip(t0-np.abs(d-rd),0,1)); orn=np.maximum(orn,np.clip(t0*.7-np.abs(d-rd*.52),0,1)); orn=np.maximum(orn,np.clip(rd*.18-d,0,1))
ln(orn*np.clip(wear+.25,0,1),gold*1.25); sv("U_panel",np.array(Image.fromarray((np.clip(A,0,1)*255).astype('u1')).resize((512,512),Image.LANCZOS))/255.)
# vignettes
H=W=512; X,Y=np.meshgrid(np.linspace(-1,1,W),np.linspace(-1,1,H)); d=np.hypot(X*.92,Y*.98); nz=fbm(512,5,6,R(72)); sv("U_vig",rgba((1,1,1),np.clip((d+.16*nz-.55)*1.5,0,1)**1.4)); sv("U_glow",rgba((1,1,1),np.exp(-(X**2+Y**2)*5)*np.clip((1-np.hypot(X,Y))*4,0,1))); sv("U_inkblot",rgba((1,1,1),np.clip((.80-np.hypot(X,Y)+.30*nz)*4,0,1)))
sv("U_white",np.ones((8,8,4)))
