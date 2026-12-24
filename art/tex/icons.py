from tx import *
S=4; N=256
def new(): im=Image.new("L",(N*S,N*S)); return im,ImageDraw.Draw(im)
def fin(nm,im,rough=.35,seed=1):
    a=np.array(im)/255.; n=fbm(1024,20,5,R(seed)); st=n01(gf(R(seed+1).standard_normal((1024,1024)),(2,26))); a=gf(a,1.6); a=np.clip((a+.10*n*(a>.02)-.02),0,1)*np.clip(1-rough*np.clip((st-.60)*5,0,1),0,1); b=np.array(Image.fromarray((np.clip(a,0,1)*255).astype('u1')).resize((N,N),Image.LANCZOS))/255.; sv("U_i_"+nm,rgba((1,1,1),b))
sc=lambda *p:[(x*N*S,y*N*S) for x,y in p]
def ell(d,x,y,rx,ry,f=255,**k): d.ellipse([ (x-rx)*N*S,(y-ry)*N*S,(x+rx)*N*S,(y+ry)*N*S],fill=f,**k)
def poly(d,p,f=255): d.polygon(sc(*p),fill=f)
def line(d,p,w,f=255): d.line(sc(*p),fill=f,width=int(w*N*S),joint='curve'); [ell(d,x,y,w/2,w/2,f) for x,y in (p[0],p[-1])]
def arc(x,y,r,a0,a1,n=40,ry=None): return [(x+r*math.cos(t),y+(ry or r)*math.sin(t)) for t in np.linspace(math.radians(a0),math.radians(a1),n)]
im,d=new(); ell(d,.5,.66,.25,.24); ell(d,.5,.36,.145,.14); d.rectangle([.455*1024,.12*1024,.545*1024,.26*1024],fill=255); ell(d,.5,.115,.075,.03); line(d,[(.34,.47),(.5,.50),(.66,.47)],.022,0); line(d,[(.40,.47),(.36,.60),(.42,.70)],.014,0); ell(d,.41,.60,.03,.07,60); fin("gourd",im,.3,1)
im,d=new(); 
for ang in (-28,0,28):
    ca,sa=math.cos(math.radians(ang)),math.sin(math.radians(ang)); f=lambda x,y:(.5+x*ca-y*sa,.78+x*sa+y*ca); poly(d,[f(0,-.66),f(.055,-.42),f(0,-.24),f(-.055,-.42)]); line(d,[f(0,-.26),f(0,-.05)],.022); a=f(0,-.02); ell(d,a[0],a[1],.032,.032); ell(d,a[0],a[1],.015,.015,0)
fin("kunai",im,.25,2)
def katana(d,x0,y0,x1,y1,c=.05,w=.042):
    t=np.linspace(0,1,40); dx,dy=x1-x0,y1-y0; L=math.hypot(dx,dy); nx,ny=-dy/L,dx/L; top=[(x0+dx*u+nx*c*math.sin(math.pi*u),y0+dy*u+ny*c*math.sin(math.pi*u)) for u in t]; q=[(x+nx*w*(1-max(u-.86,0)/.14),y+ny*w*(1-max(u-.86,0)/.14)) for (x,y),u in zip(top,t)]; poly(d,top+q[::-1])
im,d=new(); katana(d,.27,.74,.86,.10); line(d,[(.10,.93),(.24,.775)],.052); line(d,[(.20,.71),(.31,.82)],.03); fin("sword",im,.25,3)
im,d=new(); katana(d,.50,.72,.50,.06,.02,.06); line(d,[(.53,.94),(.53,.78)],.05); line(d,[(.44,.755),(.62,.755)],.028); 
for a0,r0 in ((200,.40),(212,.33)): line(d,arc(.52,.55,r0,a0,a0+72),.022)
fin("ichi",im,.25,4)
im,d=new(); 
for k in range(3): p=arc(.5,.5,.40-.10*k,20+110*k,250+110*k,60); w=.055-.012*k; line(d,p,w)
katana(d,.42,.60,.80,.24,.02,.045); fin("whirl",im,.25,5)
im,d=new(); [poly(d,[(.5+.40*math.cos(a)*(.52 if k%2 else 1),.5+.40*math.sin(a)*(.52 if k%2 else 1)) for k,a in enumerate(np.linspace(0,2*np.pi,16,endpoint=False))])]; ell(d,.5,.5,.12,.12,0); fin("star",im,.2,6)
im,d=new(); line(d,[(.5,.95),(.5,.5)],.03); 
for x,s in ((.32,.9),(.68,.9),(.5,1.1)): ell(d,x,.40,.085*s,.085*s)
fin("tool",im,.2,7)
# resurrection node: five petals. deathblow marker: disc with broken edge. emblem: folded paper man
im,d=new()
for k in range(5):
    a=-np.pi/2+k*2*np.pi/5; cx,cy=.5+.23*math.cos(a),.5+.23*math.sin(a); p=[]
    for t in np.linspace(0,2*np.pi,50): r0=.205*(1-.22*np.exp(-(((t+np.pi)%(2*np.pi)-np.pi)/.22)**2)); p.append((cx+r0*math.cos(t+a),cy+r0*.86*math.sin(t+a)))
    poly(d,p)
ell(d,.5,.5,.075,.075,0); [line(d,[(.5+.08*math.cos(a),.5+.08*math.sin(a)),(.5+.17*math.cos(a),.5+.17*math.sin(a))],.012,0) for a in np.linspace(0,2*np.pi,10,endpoint=False)]; fin("petal",im,.12,8)
im,d=new(); ell(d,.5,.5,.34,.34); fin("disc",im,.10,9)
im,d=new(); ell(d,.5,.5,.36,.36); ell(d,.5,.5,.285,.285,0); fin("ring",im,.10,10)
im,d=new(); ell(d,.5,.20,.10,.115); poly(d,[(.42,.33),(.58,.33),(.90,.44),(.90,.56),(.62,.52),(.66,.92),(.54,.92),(.5,.70),(.46,.92),(.34,.92),(.38,.52),(.10,.56),(.10,.44)]); fin("emblem",im,.18,11)
# menu categories: bag, hand, moon, flame
im,d=new(); ell(d,.47,.5,.36,.36); ell(d,.62,.42,.30,.30,0); fin("moon",im,.15,12)
im,d=new(); [line(d,arc(.5,.5,.36,a,a+62),.06) for a in (10,100,190,280)]; ell(d,.5,.5,.15,.15); fin("gear",im,.15,13)
im,d=new(); poly(d,[(.18,.20),(.46,.27),(.46,.86),(.18,.78)]); poly(d,[(.82,.20),(.54,.27),(.54,.86),(.82,.78)]); fin("book",im,.2,14)
im,d=new(); d.rounded_rectangle([.20*1024,.36*1024,.80*1024,.86*1024],100,fill=255); line(d,arc(.5,.36,.17,180,360),.05); line(d,[(.20,.54),(.80,.54)],.03,0); fin("bag",im,.2,15)
# posture bar parts: wedge end + arrow bracket. right half, mirrored in code
im=Image.new("L",(512,128)); d=ImageDraw.Draw(im); d.line([(20,64),(230,64)],fill=150,width=5); d.polygon([(230,64),(300,20),(286,64),(300,108)],fill=255); d.line([(330,64),(480,64)],fill=90,width=3); a=np.array(im.resize((256,64),Image.LANCZOS))/255.; sv("U_wedge",rgba((1,1,1),a))
H,W=64,512; X,Y=np.meshgrid(np.linspace(0,1,W),np.linspace(-1,1,H)); a=np.clip((1-np.abs(Y)*1.25)*9,0,1); n=n01(gf(R(80).standard_normal((H,W)),(1.2,22))); lum=.62+.38*np.clip(1-Y**2*1.4,0,1)-.25*np.clip((n-.6)*3,0,1); sv("U_fill",np.stack([lum]*3+[a],-1))
sv("U_flare",rgba((1,1,1),np.exp(-(Y/.10)**2)*np.clip(1-np.abs(X*2-1),0,1)**1.4+.55*np.exp(-(Y/.38)**2)*np.clip(1-np.abs(X*2-1)*1.1,0,1)**3))
# rounded key plate + pad face button plate
im,d=new(); d.rounded_rectangle([90,90,934,934],180,fill=255); d.rounded_rectangle([130,130,894,894],150,fill=70); fin("key",im,.0,16)
im,d=new(); ell(d,.5,.5,.42,.42); ell(d,.5,.5,.375,.375,70); fin("btn",im,.0,17)
