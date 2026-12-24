import sys; sys.path.insert(0,"K:/art/bl")
from flib import *
F=Fighter(8); B=F.bone
fing=['hand_','index','middle','ring','pinky','thumb']
F.shell(['spine','clavicle','pelvis','upperarm','lowerarm','thigh','calf','neck'],.002,'undersuit',.5,0)
F.shell(fing,.0018,'gauntlet',.5,0)
F.shell(['foot','ball'],.008,'boots',.4,3)
rad=lambda z,t:min(F.body_r(z,t),1/math.sqrt((math.sin(t)/.178)**2+(math.cos(t)/.150)**2)) if z>1.24 else min(F.body_r(z,t),.2)
wT=lambda p,r=0,s=0:F.body_w(p,8,['spine','pelvis'])
# lamellar cuirass
rows=np.linspace(1.375,1.075,8); n=96
for k,z in enumerate(rows):
    g=[]
    for dz,o in ((.030,.014),(.020,.024),(-.020,.036),(-.030,.034)):
        g.append([V(math.sin(t)*(r:=rad(z+dz*.3,t)+o),-math.cos(t)*r,z+dz-(.006*abs(math.sin(t*24)) if dz<0 else 0)) for t in np.linspace(0,2*np.pi,n,endpoint=False)])
    F.loft(np.array(g),'lamellar',wT,True,0,6,True,lambda r,s:(0,.15,.5,1)[r])
    if k<7:
        for t in np.linspace(0,2*np.pi,40,endpoint=False):
            r=rad(z,t)+.0385; c=V(math.sin(t)*r,-math.cos(t)*r,z-.018); F.plate(c,V(math.cos(t),math.sin(t),0),V(0,0,1),.0065,.030,'cord',wT(c),0,.002,2,2,wear_edge=.2)
# chest plate + straps
F.plate(V(0,-.150,1.425),V(1,0,0),V(0,.12,1),.27,.085,'iron',{'spine_05':.8,'spine_04':.2},1.0,.008,15,5,.006,1.08)
F.plate(V(0,.135,1.43),V(-1,0,0),V(0,-.1,1),.27,.10,'iron',{'spine_05':.85,'spine_04':.15},.8,.008,13,5,.004)
for s in (1,-1): F.tube([V(s*.095,-.155,1.45),V(s*.105,-.10,1.50),V(s*.105,-.01,1.522),V(s*.10,.08,1.50),V(s*.09,.128,1.45)],.021,'iron',{'spine_05':.7,'clavicle_'+('l' if s>0 else 'r'):.3},8,.45,wear=.5)
# collar guard
R=[[V(math.sin(t)*r,-math.cos(t)*r*1.02+.005,z+.012*math.cos(t)*-1) for t in np.linspace(.55,2*np.pi-.55,40)] for r,z in ((.082,1.500),(.098,1.530),(.110,1.565),(.116,1.585))]
F.loft(np.array(R),'cloth_white',{'spine_05':.55,'neck_01':.45},False,.006,6,True,.2)
# right pauldron: heavy tiers. left arm is under the haori
def sode(sd,s,rowsn,w0):
    u,l=B['upperarm_'+sd],B['lowerarm_'+sd]; d=unit(l-u); out=unit(V(s*.80,0,.62))
    for k in range(rowsn):
        c=u+d*(-.035+.046*k)+out*(.070+.009*k); W={'clavicle_'+sd:.45,'upperarm_twist_01_'+sd:.35,'upperarm_twist_02_'+sd:.20}
        F.plate(c,V(0,s,0),-d,w0+.010*k,.060,'lamellar' if k else 'iron',W,1.35,.006,15,3,.005,1.03)
        if k<rowsn-1:
            for q in np.linspace(-.42,.42,9): 
                a=q*1.35; F.plate(c+V(0,s,0)*math.sin(a)*(w0/1.35)+out*((math.cos(a)-math.cos(.675))*(w0/1.35)+.010)-(-d)*.028,V(0,s,0)*math.cos(a)-out*math.sin(a),-d,.008,.034,'cord',W,0,.002,2,2)
sode('r',-1,6,.235); 
def ring(c,u,v,off,n=24,rmax=.13):
    o=[]
    for th in np.linspace(0,2*np.pi,n,endpoint=False):
        d=np.cos(th)*u+np.sin(th)*v; h=F.bvh.ray_cast(Vector(c+d*rmax),Vector(-d),rmax); r=(np.asarray(h[0])-c)@d if h[0] is not None else .05; o.append(c+d*(max(r,.02)+off))
    return np.array(o)
def limb(a,b,ts,off,mat,n=24,wear=0,fold=0):
    T=unit(b-a); u=unit(np.cross(T,V(0,1,0))); v=np.cross(T,u); F.loft(np.array([ring(a+(b-a)*t,u,v,off(t) if callable(off) else off,n) for t in ts]),mat,lambda p,r,s:F.body_w(p,5),True,0,6,True,wear)
for s,sd in ((1,'l'),(-1,'r')):
    a,b,c=B['upperarm_'+sd],B['lowerarm_'+sd],B['hand_'+sd]
    limb(a,b,np.linspace(.0,1.05,9),lambda t:.012+.010*math.sin(t*3),'cloth_dark')
    for t in np.linspace(.10,.92,7): limb(b,c,[t-.068,t-.052,t+.05,t+.066],lambda x,t=t:.009+(.008 if abs(x-t)<.06 else 0),'iron' if int(t*10)%2 else 'lamellar',22,.6)
    d=unit(c-b); F.plate(c+d*.045+V(s*.014,0,.020),np.cross(d,V(s*.6,0,.8))*s,d,.080,.085,'iron',{'hand_'+sd:1},.9,.005,9,4)
    k,f=B['calf_'+sd],B['foot_'+sd]
    for t in np.linspace(.10,.95,7): limb(k,f,[t-.075,t-.055,t+.055,t+.075],lambda x,t=t:.013+(.010 if abs(x-t)<.062 else 0),'iron',24,.6)
    kn=k+V(0,-.085,.0); F.plate(kn,V(1,0,0),V(0,.1,1),.11,.12,'lamellar',{'calf_'+sd:.5,'thigh_twist_02_'+sd:.5},1.6,.006,11,5,.018)
# hakama: one full pleated skirt, 12 chains
base={}
def hak(u,v):
    th=2*np.pi*u; k=round(th,4)
    if k not in base: base[k]=min(F.body_r(.985,th),.2)
    r=base[k]+.022+.235*v**.9*(1-.18*v)+.016*min(v*4,1)*math.sin(th*26)+.010*v*math.sin(th*7+1); return V(math.sin(th)*r,-math.cos(th)*r*(1-.04*v),1.045-.965*v)
curtain(F,'b_hak','pelvis',hak,12,5,156,26,'hakama',0,0,{'pelvis':1},True,.006,.10,wear=lambda r,s:float(r>=20)*.8)
# tassets
wp=[(0,.22),(52,.15),(-140,.15),(-98,.15),(-52,.15)]
for i,(deg,w) in enumerate(wp):
    th=math.radians(deg); r=min(F.body_r(1.0,th),.2)+.060; o=V(math.sin(th),-math.cos(th),0); rt=V(math.cos(th),math.sin(th),0); L=.30
    P=[V(0,0,1.035)+o*(r+.13*v)+V(0,0,-L*v) for v in np.linspace(0,1,3)]; ch=F.chain(f'b_tas_{i}','pelvis',P); dn=unit(P[1]-P[0])
    for k in range(5):
        v=(k+.4)/5; c=V(0,0,1.035)+o*(r+.13*v+.006*k)+V(0,0,-L*v); W={ch[0]:1} if k<2 else ({ch[0]:.5,ch[1]:.5} if k==2 else {ch[1]:1})
        F.plate(c,rt,-dn,w+.012*k,.078,'lamellar',W,.55,.006,11,3,.003)
        if k<4:
            for q in np.linspace(-.4,.4,6): F.plate(c+rt*q*w+o*(.012+.02*(.16-q*q))+dn*.034,rt,-dn,.008,.036,'cord',W,0,.002,2,2)
# shimenawa rope
for ph in (0,np.pi):
    P=[];
    for t in np.linspace(0,2*np.pi,160):
        r=min(F.body_r(1.055,t),.2)+.062; a=t*17+ph; P.append(V(math.sin(t)*(r+.015*math.cos(a)),-math.cos(t)*(r+.015*math.cos(a)),1.055+.015*math.sin(a)+.02*math.cos(t)*-1))
    F.tube(P,.0205,'rope',lambda p,r,s:F.body_w(p,5,['pelvis','spine_01']),8,1,16)
for i,x in enumerate((-.085,.085)):   # shide paper
    fn=lambda u,v,x=x:V(x+(u-.5)*.055+.030*(int(v*3.99)%2-.5),-.245-.02*v,1.03-.26*v); curtain(F,f'b_shide{i}','pelvis',fn,1,3,3,17,'paper',0,0,{'pelvis':1},False,.002)
# haori: worn on the left shoulder only, streaming off the back
def hao(u,v):
    a=lerp(-62,196,u); th=math.radians(a)      # from front-left round the back to the right blade
    w=float(sstep(.0,.35,v)); sx=math.sin(math.radians(lerp(100,-62,u))); 
    ang=math.radians(lerp(62,232,u)); r=.150+.035*math.sin(u*np.pi)+.27*v**1.1+.014*min(1,v*3)*math.sin(u*46)+.02*v*math.sin(u*13+v*3)
    top=1.500-.075*u-.02*math.sin(u*9); return V(math.sin(ang)*r*(1.12 if u<.5 else 1),-math.cos(ang)*r,top-1.13*v-.04*v*math.sin(u*5))
curtain(F,'b_hao','spine_05',hao,7,7,112,46,'haori',0,0,lambda p:norm_w({'spine_05':.75,'clavicle_l':.25 if p[0]>.05 else 0}),False,.005,.42)
# haori left sleeve
a,b,c=B['upperarm_l'],B['lowerarm_l'],B['hand_l']
axis=[a+V(-.075,0,.030)]+[a+(b-a)*t for t in (.2,.5,.8)]+[b+(c-b)*t for t in (.0,.3,.6,.9,1.05)]; rings=[]; ns=36
sl=[F.chain(f'b_slv_{q}','lowerarm_l',[b+(c-b)*(.25+.65*q)+V(0,.02,-.05-.115*j) for j in range(4)]) for q in range(2)]
for i,p in enumerate(axis):
    t=i/(len(axis)-1); T=unit(np.array(axis[min(i+1,8)])-axis[max(i-1,0)]); u=unit(np.cross(T,V(0,0,1))); dn=unit(np.cross(T,u)); dn=dn if dn[2]<0 else -dn; r=[]
    for th in np.linspace(0,2*np.pi,ns,endpoint=False):
        x=math.sin(th)*(.074+.010*t); y=math.cos(th); drop=.066+.018*t+(.36*sstep(.35,.95,t) if y>0 else 0)*max(y,0)**.8
        r.append(p+u*x*(1-.45*max(y,0)*float(sstep(.4,.9,t)))+dn*y*drop+u*.005*math.sin(th*9+i))
    rings.append(r)
R=np.array(rings); R=np.concatenate([lerp(R[i],R[i+1],f)[None] for i in range(8) for f in (0,.33,.66)]+[R[-1:]])
def sw(p,r,s):
    base_w=F.body_w(p,6,['upperarm','lowerarm','clavicle']); t=r/(len(R)-1); ax=np.array([np.interp(t*8,range(9),[q[k] for q in axis]) for k in range(3)]); dr=np.linalg.norm(p-ax)-.085
    if dr<=0 or t<.4: return base_w
    q=float(np.clip((t-.55)/.38,0,1)); y=np.clip(dr/.115,0,2.99); j=int(y); g=y-j; o={}
    for e,ew in ((0,1-q),(1,q)):
        o[sl[e][j]]=o.get(sl[e][j],0)+ew*(1-g*.5); 
        if j<2: o[sl[e][j+1]]=o.get(sl[e][j+1],0)+ew*g*.5
    return norm_w(mixw(base_w,norm_w(o),float(sstep(0,.08,dr))))
F.loft(R,'haori',sw,True,.005,6,True,lambda r,s:.8 if r>=len(R)-2 else 0)
# ---- head -----
F.shell(['head','neck'],.003,'cloth_dark',.5,2,zmin=1.48,keep=lambda p:~((p[:,1]<-.050)&(p[:,2]>1.592)&(p[:,2]<1.785)))
F.shell(['upperarm','clavicle','spine_05'],.030,'haori',.6,14,keep=lambda p:(p[:,0]>.075)&(p[:,2]>1.33)&(p[:,0]<.27),fold=.002,fold_f=14)
F.shell(['head'],.016,'hair',.6,4,keep=lambda p:(p[:,2]>1.70)&((p[:,1]>-.035)|(p[:,2]>1.775)))
fy=lambda x,z:(lambda h:h[0].y if h[0] is not None else -.06)(F.bvh.ray_cast(Vector((x,-.4,z)),Vector((0,1,0)),.6))
print('FACE',[(z,round(fy(0,z),3),round(fy(.05,z),3)) for z in (1.58,1.6,1.65,1.7,1.75,1.78)])
MY=min(fy(0,z)-(-.118+.03*max((z-1.688)/.114,0)**2+.018*max(-(z-1.688)/.114-.45,0)) for z in np.linspace(1.60,1.77,12))-.006
nx,ny=61,75; g=np.zeros((ny,nx,3)); cz=1.688
for j in range(ny):
    v=1-2*j/(ny-1)      # +1 top .. -1 chin
    hw=.079*(1-.50*max(-v,0)**2.1-.18*max(v,0)**3); z=cz+v*.114-(.010 if v<-.9 else 0)
    for i in range(nx):
        u=2*i/(nx-1)-1; x=u*hw; y=MY-.118+.075*abs(u)**2.3*(1+.2*v)+.030*max(v,0)**2+.018*max(-v-.45,0)
        y-=.024*math.exp(-(u/.13)**2)*float(sstep(.36,-.18,v))*float(sstep(-.40,-.20,v))          # nose
        y-=.010*math.exp(-((abs(u)-.42)/.24)**2)*math.exp(-((v-.33-.16*abs(u))/.10)**2)          # angry brow
        y+=.013*math.exp(-((abs(u)-.42)/.22)**2)*math.exp(-((v-.12-.10*abs(u))/.10)**2)          # eye socket
        y-=.008*math.exp(-((abs(u)-.55)/.2)**2)*math.exp(-((v+.18)/.17)**2)                      # cheekbone
        y-=.007*math.exp(-(u/.30)**2)*math.exp(-((v+.50)/.045)**2); y+=.006*math.exp(-(u/.34)**2)*math.exp(-((v+.565)/.022)**2); y-=.006*math.exp(-(u/.24)**2)*math.exp(-((v+.63)/.04)**2)
        y-=.010*math.exp(-(u/.22)**2)*math.exp(-((v+.93)/.12)**2)
        g[j,i]=(x,y,z)
def eye(r,s):
    v=1-2*(r+.5)/(ny-1); u=2*(s+.5)/(nx-1)-1; a=abs(u); return .17<a<.72 and abs(v-(.075+.20*(a-.2)))<.036*math.sqrt(max(0,1-((a-.45)/.28)**2))+.004
cx=[(0.10,1.0),(.16,.80),(.05,.62),(.20,.45),(.13,.33)]
def crack(r,s):
    v=1-2*(r+.5)/(ny-1); u=2*(s+.5)/(nx-1)-1
    if v<.33: return False
    return abs(u-np.interp(v,[p[1] for p in cx][::-1],[p[0] for p in cx][::-1]))<.018
def moonside(r,s):    # black crescent painted on the left half
    v=1-2*(r+.5)/(ny-1); u=2*(s+.5)/(nx-1)-1; return (u-.05)**2+(v*1.25-.0)**2<1.05 and (u+.42)**2+(v*1.25-.10)**2>.95
hidden=lambda r,s:eye(r,s) or crack(r,s)
F.loft(g,'mask',{'head':1},False,.0045,6,True,.1,lambda r,s:hidden(r,s) or moonside(r,s)); F.loft(g,'mask_black',{'head':1},False,.0045,6,True,.1,lambda r,s:hidden(r,s) or not moonside(r,s))
for s in (1,-1): F.plate(V(s*.034,MY-.086,1.7000),V(1,s*.42,s*.20),V(0,0,1),.046,.024,'eye_glow',{'head':1},.3,.002,7,3)
# crescent crest
C=V(0,MY-.090,1.965); R0,r0,dz=.255,.228,.062; g=[]
for t in np.linspace(-math.radians(126),math.radians(126),61):
    o=V(math.sin(t)*R0,0,-math.cos(t)*R0); dd=V(math.sin(t),0,-math.cos(t)); e=V(0,0,dz); bq=dd@e; q=bq+math.sqrt(max(bq*bq-(dz*dz-r0*r0),0)); inn=dd*min(q,R0-.0015); w=np.linalg.norm(o-inn); m=(o+inn)/2; y=V(0,.0030+.10*w,0)
    lean=lambda p:C+p+V(0,-.05*max(p[2]+.2,0)*1.2+.0,0); g.append([lean(o),lean(m-y),lean(inn),lean(m+y)])
F.loft(np.array(g),'silver',{'head':1},True,0,6,False,.8,cap=True)
F.plate(V(0,MY-.112,1.758),V(1,0,0),V(0,.2,1),.060,.062,'gold',{'head':1},1.0,.012,9,5,.006)
# hair: long, white
fronts=[]
hc=[]
for q,(ang,L) in enumerate(((-72,.80),(-34,.95),(0,1.02),(34,.95),(72,.80))):
    t=math.radians(ang); o=V(math.sin(t),math.cos(t),0); P=[V(0,-.005,1.755)+o*.088]+[V(0,.01,0)+o*(.105+.055*v+.0)+V(0,.030*v,1.70-L*v) for v in np.linspace(0,1,7)]; hc.append((ang,P[1:],F.chain(f'b_hair_{q}','head',P[1:]),L))
def clump(P,ch,r,mat='hair',tw=0,ns=5):
    n=len(P); nb=len(ch)
    def w(p,i,s): 
        x=max(i/(n-1)*nb-.5,0); j=min(int(x),nb-1); g=x-j; o={ch[j]:1-g}; o[ch[min(j+1,nb-1)]]=o.get(ch[min(j+1,nb-1)],0)+g
        return mixw({'head':1},o,float(sstep(0,.12,i/(n-1))))
    F.tube(P,r,mat,w,ns,.38,10,up=V(0,1,.05))
for k in range(150):
    ang=F.rng.uniform(-88,88); q=int(np.argmin([abs(h[0]-ang) for h in hc])); L=hc[q][3]*F.rng.uniform(.62,1.08); t=math.radians(ang); o=V(math.sin(t),math.cos(t),0); f=np.linspace(0,1,18); d=F.rng.uniform(-.012,.030); ph=F.rng.uniform(0,6)
    top=V(0,-.005,1.79+F.rng.uniform(-.05,.02))+o*(.082+F.rng.uniform(0,.01)); P=np.array([V(0,.01,0)+o*(.105+.055*x+d*x**.5)+V(0,.030*x,1.70-L*x)+V(.016*math.sin(x*7+ph),.010*math.cos(x*6+ph),0)*x for x in f]); P=np.concatenate([[top,lerp(top,P[0],.6)+o*.012],P]); m=len(P); y=np.linspace(0,1,m)
    clump(P,hc[q][2],.017*np.sin(np.clip(y*1.25+.18,0,1)*np.pi*.5)*(1-y**3)+.0006)
for s in (1,-1):       # front locks
    P=[V(s*.080,-.055,1.745)]+[V(s*(.094+.030*v),-.085-.075*math.sin(v*2.2),1.70-.46*v) for v in np.linspace(0,1,5)]; ch=F.chain(f'b_lock_{0 if s>0 else 1}','head',P[1:])
    for k in range(13):
        f=np.linspace(0,1,15); L=F.rng.uniform(.7,1.05); j=F.rng.normal(size=3)*[.010,.012,.004]; Q=np.array([[np.interp(min(x*L,1)*4,range(5),[p[a] for p in P[1:]]) for a in range(3)] for x in f])+j*(.4+f[:,None])+np.stack([.008*np.sin(f*6+k),.006*np.cos(f*5+k),f*0],1); Q=np.concatenate([[P[0]+j*.4+V(0,0,.02)],Q]); y=np.linspace(0,1,16)
        clump(Q,ch,.0105*(1-y**2.6)+.0006)
F.build('boss',dict(undersuit=((.02,.02,.025),.9,0),gauntlet=((.03,.03,.035),.5,0),boots=((.03,.03,.035),.6,0),lamellar=((.022,.024,.032),.28,.35),cord=((.10,.13,.32),.8,0),iron=((.10,.105,.12),.38,1),cloth_white=((.62,.61,.60),.9,0),
 cloth_dark=((.03,.03,.04),.9,0),hakama=((.022,.024,.038),.9,0),rope=((.50,.42,.28),.9,0),paper=((.85,.84,.80),.9,0),haori=((.62,.62,.66),.9,0),hair=((.72,.74,.80),.45,0),mask=((.82,.80,.76),.22,0),mask_black=((.012,.012,.016),.14,0),
 eye_glow=((.1,.2,.4),.5,0,(.45,.75,1.0),9),silver=((.80,.83,.90),.20,1),gold=((.75,.52,.22),.3,1)))
export(F,'boss')
if '--render' in sys.argv:
    c=setup_render(); [shoot(c,f"K:/art/data/r_boss_{n}.png",f,at,l) for n,f,at,l in (('f',(0,-6.0,1.15),(0,0,1.05),75),('b',(1.8,5.7,1.5),(0,0,1.05),75),('s',(4.6,-3.4,1.2),(0,0,1.05),75),('h',(-.55,-1.9,1.72),(0,0,1.78),75))]
