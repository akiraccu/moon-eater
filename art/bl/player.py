import sys; sys.path.insert(0,"K:/art/bl")
from flib import *
F=Fighter(3); B=F.bone
def ring(c,u,v,off,n=24,rmax=.2):
    c=np.asarray(c,float); u=unit(u); v=unit(v); o=[]
    for th in np.linspace(0,2*np.pi,n,endpoint=False):
        d=np.cos(th)*u+np.sin(th)*v; h=F.bvh.ray_cast(Vector(c+d*rmax),Vector(-d),rmax)
        r=(np.asarray(h[0])-c)@d if h[0] is not None else .05
        o.append(c+d*(max(r,.02)+(off(th) if callable(off) else off)))
    return np.array(o)
def limb(a,b,ts,off,mat,n=24,rmax=.13,fold=0,ff=9,wear=0,only=None,cap=False,seed=0):
    a,b=np.asarray(a),np.asarray(b); T=unit(b-a); u=unit(np.cross(T,V(0,1,0))); v=np.cross(T,u); R=[]
    for i,t in enumerate(ts):
        o=off(t) if callable(off) else off
        R.append(ring(a+(b-a)*t,u,v,(lambda th,o=o,i=i:o+fold*(np.sin(ff*th+i*1.7+seed)+.6*np.sin((ff//2+1)*th-i*2.3))),n,rmax))
    F.loft(np.array(R),mat,lambda p,r,s:F.body_w(p,5,only),True,0,6,True,wear,cap=cap); return np.array(R)
fing=['hand_','index','middle','ring','pinky','thumb']
# under layers
F.shell(['spine','clavicle','pelvis','upperarm','lowerarm','thigh','calf','neck'],.002,'undersuit',.5,0)
F.shell(fing,.0015,'leather',.5,0)
F.shell(['foot','ball'],.004,'tabi',.4,2)
# kimono jacket
F.shell(['spine','clavicle','pelvis'],lambda p:.016+.012*sstep(1.45,1.2,p[:,2]),'kimono',.55,60,zmin=.93,zmax=1.50,fold=.0022,fold_f=15)
for s,sd in ((1,'l'),(-1,'r')):
    a,b,c=B['upperarm_'+sd],B['lowerarm_'+sd],B['hand_'+sd]
    limb(a+(b-a)*-.12,b,np.linspace(0,1.12,11),lambda t:.014+.022*t**1.5,'kimono',26,.16,.0045,7,seed=s,only=['upperarm','clavicle','lowerarm'])
    # forearm wraps + kote
    limb(b,c,np.linspace(.02,.96,12),.005,'wrap',20,.1,.0012,5)
    if s==1:   # left: iron gauntlet
        for k,t in enumerate(np.linspace(.12,.9,6)):
            limb(b,c,[t-.075,t-.06,t+.05,t+.07],lambda x,t=t:.011+.006*(1 if abs(x-t)<.062 else 0),'iron',22,.1,0,1,wear=.7)
        d=unit(c-b); F.plate(c+d*.045+V(.012,0,.018),np.cross(d,V(.6,0,.8)),d,.07,.075,'iron',{'hand_l':1},.9,.004,7,4)
    else:
        for k,t in enumerate((.25,.5,.75)): limb(b,c,[t-.03,t-.02,t+.02,t+.03],.010,'leather',18,.1,0,1,wear=.4)
    # legs: hakama tucked in wraps
    h,k,f=B['thigh_'+sd],B['calf_'+sd],B['foot_'+sd]
    def off(t): return .018+.046*np.sin(np.clip(t,0,1)*np.pi*.62)**1.4
    pts=[h+(k-h)*t for t in np.linspace(.12,1,11)]+[k+(f-k)*t for t in np.linspace(.08,.34,5)]
    R=[]
    for i,p in enumerate(pts):
        t=i/(len(pts)-1); o=.016+.050*np.sin(t*np.pi*.8)**1.2 if i<len(pts)-1 else .010
        R.append(ring(p,V(1,0,0),V(0,1,0),(lambda th,o=o,i=i:o*(1+.22*np.sin(9*th+i*.35+s)+.12*np.sin(17*th-i*.8))),34,.15))
    F.loft(np.array(R),'hakama',lambda p,r,q:F.body_w(p,6,['thigh_twist_01_'+sd,'thigh_twist_02_'+sd,'calf_'+sd,'calf_twist_02_'+sd,'pelvis','thigh_'+sd]),True,0,6)
    limb(k,f,np.linspace(.26,1.0,12),.007,'wrap',20,.12,.001,5)
    for t in np.linspace(.32,.97,9):
        q=k+(f-k)*t; r=ring(q,V(1,0,.22*s),V(0,1,.12),.010,22,.12); F.tube(np.concatenate([r,r[:2]]),.0065,'wrap',lambda p,a,b_:F.body_w(p,4),6,.55,wear=.3)
    # sandal
    ft,bl=B['foot_'+sd],B['ball_'+sd]
    P=[];
    for t in np.linspace(0,2*np.pi,26,endpoint=False):
        y=-np.cos(t); x=np.sin(t); L=.135; W=.047+.010*(y>0)
        P.append(V((ft[0]+bl[0])/2+s*.004+x*W,(ft[1]+bl[1])/2-.012-(-y)*L*-1*-1,0))
    P=np.array(P); P[:,1]=(ft[1]+bl[1])/2-.02+(-np.cos(np.linspace(0,2*np.pi,26,endpoint=False)))*.142
    F.loft(np.array([P+V(0,0,.001),P*1+V(0,0,.016)]),'straw',lambda p,r,q:F.body_w(p,4,['foot','ball']),True,0,20,cap=True)
    r=ring((ft+bl)/2+V(0,-.02,.03),V(1,0,0),V(0,.25,1),.005,18,.12); F.tube(np.concatenate([r,r[:2]]),.006,'rope',lambda p,a,b_:F.body_w(p,3,['foot','ball']),6)
F.shell(['pelvis','thigh','spine_01'],.024,'hakama',.5,16,zmin=.78,zmax=1.05,fold=.002,fold_f=12)
# collar bands
def front(x,z,off): 
    h=F.bvh.ray_cast(Vector((x,-.4,z)),Vector((0,1,0)),.6); return V(x,(h[0].y if h[0] is not None else -.08)-off,z)
for s,o,tm in ((1,.030,.52),(-1,.037,1)):
    P=[front(s*.066-s*.150*t**1.15,1.505-.42*t,o) for t in np.linspace(0,tm,14)]; P=[V(s*.085,.055,1.535),V(s*.092,-.005,1.535)]+P
    P=np.array(P); T=unit(np.gradient(P,axis=0)); N=V(0,-1,0); side=unit(np.cross(T,N)); g=np.stack([P-side*.022,P+N*.007,P+side*.022],1)
    F.loft(g,'collar',lambda p,r,q:F.body_w(p,6,['spine','neck','clavicle']),False,.006,6)
# obi, rope, pouch
def tor(z,off,n=40): 
    return np.array([V(math.sin(t)*(r:=min(F.body_r(z,t),.2)+off),-math.cos(t)*r,z) for t in np.linspace(0,2*np.pi,n,endpoint=False)])
wW=lambda p,r,s:F.body_w(p,5,['pelvis','spine_01','spine_02'])
F.loft(np.array([tor(z,o) for z,o in ((1.115,.018),(1.108,.030),(1.075,.036),(1.045,.036),(1.012,.031),(1.004,.018))]),'obi',wW,True,0,6)
for z,o in ((1.085,.042),(1.040,.044)):
    r=tor(z,o); F.tube(np.concatenate([r,r[:2]]),.0085,'rope',wW,7,1,18)
F.plate(V(-.02,.158,1.03),V(1,0,0),V(0,0,1),.15,.085,'leather',{'pelvis':1},.8,.045,9,4)
for z,r0 in ((.955,.043),(1.018,.026)):    # gourd
    c=V(-.178,-.035,z); g=[[c+r0*V(math.sin(a)*math.cos(t),math.sin(a)*math.sin(t),math.cos(a)) for t in np.linspace(0,2*np.pi,14,endpoint=False)] for a in np.linspace(.05,np.pi-.05,10)]; F.loft(np.array(g),'gourd',{'pelvis':1},True,0,6,cap=True)
F.tube([V(-.178,-.035,1.04),V(-.176,-.032,1.066)],[.011,.013],'rope',{'pelvis':1},8)
# coat tails
base={}
def coat(u,v):
    th=lerp(math.radians(38),math.radians(322),u); k=round(th,4)
    if k not in base: base[k]=min(F.body_r(1.01,th),.2)
    r=base[k]+.034+.17*v**1.15+.010*v*math.sin(th*13)+.006*v*math.sin(th*29+1); return V(math.sin(th)*r,-math.cos(th)*r*(1+.10*v),1.035-.60*v-.03*v*math.cos(th*5))
curtain(F,'p_coat','pelvis',coat,8,4,84,18,'coat',0,0,{'pelvis':1},False,.005,.22)
# shoulder guard (left)
u,l=B['upperarm_l'],B['lowerarm_l']; d=unit(l-u); out=unit(V(.8,0,.62))
for k in range(4): F.plate(u+d*(.005+.043*k)+out*(.066+.006*k),V(0,1,0),-d,.150+.008*k,.056,'iron',{'upperarm_twist_01_l':.45,'clavicle_l':.35,'upperarm_twist_02_l':.2},1.25,.005,11,3,.004,1.02)
# scarf
wN=lambda p,r,s:F.body_w(p,8,['neck','spine_05','spine_04','clavicle'])
for k,(z,r,rr) in enumerate(((1.485,.098,.030),(1.515,.090,.031),(1.548,.080,.027))):
    P=[V(math.sin(t)*r*(1+.10*math.sin(3*t+k)),-math.cos(t)*r*1.02-.004+.01*math.sin(2*t+k),z+.016*math.sin(2*t+k*2)-.016*math.cos(t)) for t in np.linspace(0,2*np.pi,30)]
    F.tube(P,[rr*(1+.18*math.sin(5*i*.21+k)) for i in range(30)],'scarf',wN,10,.8,wear=.1)
for i,(x,L,sw) in enumerate(((.045,.86,.05),(-.035,.70,-.05))):
    fn=lambda u,v,x=x,L=L,sw=sw:V(x+sw*v+(u-.5)*(.075+.075*v**.7),.115+.035*math.sin(v*5)+.012*math.sin(u*9+v*6)+.03*(1-v),1.50-L*v)
    curtain(F,f'p_scarf{i}','spine_05',fn,1,7,12,34,'scarf',0,0,{'spine_05':1},False,.004,.16)
# head
F.shell(['head','neck'],.004,'cloth_dark',.5,2,zmin=1.50)
F.shell(['head'],.0062,'skin',.6,3,keep=lambda p:(p[:,1]<-.055)&(p[:,2]>1.676)&(p[:,2]<1.725))
for s in (1,-1):
    e=V(s*.031,0,1.700); h=F.bvh.ray_cast(Vector((e[0],-.4,e[2])),Vector((0,1,0)),.6); e[1]=h[0].y-.0075
    F.plate(e,V(1,s*.25,s*.10),V(0,0,1),.024,.0060,'eye',{'head':1},.5,.002,7,3)
    F.plate(e+V(0,-.001,.013),V(1,s*.25,-s*.12*-1),V(0,0,1),.038,.007,'hair',{'head':1},.5,.003,7,3)
prof=[(.004,1.905),(.03,1.893),(.09,1.858),(.16,1.818),(.225,1.784),(.268,1.764),(.274,1.757)]
n=72; R=[[V(math.sin(t)*r*(1+.006*math.sin(24*t)),-math.cos(t)*r-.004,z+.0025*math.sin(24*t)*r/.27+.006*math.sin(3*t)*r/.27) for t in np.linspace(0,2*np.pi,n,endpoint=False)] for r,z in prof]
R2=[]
for a,b in zip(R,R[1:]): R2+= [np.array(a),lerp(np.array(a),np.array(b),.5)]
R2.append(np.array(R[-1])); nr=len(R2)
F.loft(np.array(R2),'straw',{'head':1},True,.006,14,True,lambda r,s:.9 if r>=nr-2 else .15,cut=lambda r,s:(r>=nr-3 and s in (47,48,49,50)) or (r>=nr-2 and s in (12,46,51,52)))
rim=[V(math.sin(t)*.272,-math.cos(t)*.272-.004,1.758+.006*math.sin(3*t)) for t in np.linspace(0,2*np.pi,49)]; 
F.tube(rim[:30],.0055,'straw',{'head':1},6); F.tube(rim[36:],.0055,'straw',{'head':1},6)
for s in (1,-1): F.tube([V(s*.112,-.01,1.80),V(s*.104,-.03,1.70),V(s*.080,-.085,1.60),V(0,-.150,1.560)],.0045,'scarf',{'head':1},6)
# ponytail
P0=[V(0,.085,1.70),V(0,.125,1.66),V(.005,.14,1.58),V(.01,.145,1.50),V(.012,.14,1.42)]; hc=F.chain('p_hair_0','head',P0)
def hw(p,r,s,n=12): 
    x=max(r/(n-1)*4-.5,0); j=min(int(x),3); g=x-j; return norm_w({hc[j]:1-g,hc[min(j+1,3)]:g})
for k in range(16):
    j=F.rng.normal(size=3)*[.016,.014,.012]; f=np.linspace(0,1,12); base_p=np.array([[np.interp(t*4,range(5),[q[a] for q in P0]) for a in range(3)] for t in f]); L=F.rng.uniform(.75,1.05)
    F.tube(base_p*1+j*(.3+1.3*f[:,None])+np.stack([.008*np.sin(f*6+k),.006*np.cos(f*7+k),0*f],1),.0085*(1-f**2.2)+.0008,'hair',hw,5,.6)
# scabbard
S=[V(.165,-.235,1.115),V(.178,-.10,1.085),V(.192,.05,1.045),V(.203,.22,.990),V(.210,.40,.925),V(.214,.56,.858)]; t=np.linspace(0,5,26); S=np.array([[np.interp(x,range(6),[q[a] for q in S]) for a in range(3)] for x in t])
F.tube(S,.0205,'lacquer',{'pelvis':1},12,.62,6); 
for i in (0,5,9,25): F.tube([S[i]-unit(S[min(i+1,25)]-S[max(i-1,0)])*.008,S[i]+unit(S[min(i+1,25)]-S[max(i-1,0)])*.008],.0235,'gold',{'pelvis':1},12,.66,wear=.8)
F.build('player',dict(undersuit=((.03,.032,.04),.9,0),leather=((.10,.055,.03),.6,0),tabi=((.05,.05,.06),.9,0),kimono=((.055,.065,.095),.9,0),wrap=((.30,.26,.20),.95,0),iron=((.32,.32,.34),.42,1),
 hakama=((.045,.045,.055),.92,0),straw=((.42,.29,.13),.85,0),rope=((.40,.30,.17),.9,0),collar=((.42,.38,.31),.9,0),obi=((.20,.035,.03),.85,0),gourd=((.42,.17,.05),.35,0),coat=((.12,.085,.06),.95,0),
 scarf=((.42,.022,.02),.9,0),cloth_dark=((.04,.04,.05),.9,0),skin=((.45,.27,.18),.55,0),eye=((.10,.07,.05),.15,0),hair=((.02,.018,.02),.45,0),lacquer=((.012,.010,.012),.15,0),gold=((.75,.5,.2),.35,1)))
export(F,'player')
if '--render' in sys.argv:
    c=setup_render(); [shoot(c,f"K:/art/data/r_player_{n}.png",f,at,l) for n,f,at,l in (('f',(0,-5.2,1.1),(0,0,.95),75),('b',(1.6,4.9,1.5),(0,0,.95),75),('s',(-4.8,-1.9,1.2),(0,0,.95),75),('h',(.75,-1.7,1.62),(0,0,1.62),75))]
