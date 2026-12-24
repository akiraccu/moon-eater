import sys; sys.path.insert(0,"K:/art/bl")
import bpy,bmesh,math,random
import numpy as np
from mathutils import Vector,Matrix,noise
bpy.ops.wm.read_factory_settings(use_empty=True)
rng=np.random.default_rng(5); random.seed(5); OBS={}
V=lambda *a:np.array(a,float); unit=lambda v:np.asarray(v,float)/max(np.linalg.norm(v),1e-9)
class M:
    def __init__(s): s.co=[];s.f=[];s.m=[];s.sm=[];s.uv={};s.mats=[];s.col=[]
    def mi(s,n):
        if n not in s.mats:s.mats.append(n)
        return s.mats.index(n)
    def grid(s,R,mat,closed=True,cap=False,uvs=1.0,smooth=True,col=(1,0,0),uvbox=None):
        R=np.asarray(R,float); nr,ns,_=R.shape; b=len(s.co); 
        for r in range(nr):
            for q in range(ns): s.co.append(R[r,q]); s.col.append(col(r/(nr-1),q/max(ns-1,1)) if callable(col) else col)
        L=np.linalg.norm(np.diff(R,axis=0),axis=2).mean(1); v=np.concatenate([[0],np.cumsum(L)]); per=np.linalg.norm(np.roll(R,-1,1)-R,axis=2).mean(0); u=np.concatenate([[0],np.cumsum(per)])
        cen=R.mean(1); acc=sum(float(np.einsum('ij,ij->',np.cross(np.roll(R[r],-1,0)-R[r],R[r+1]-R[r]),R[r]-cen[r])) for r in range(nr-1)) if closed else 1
        for r in range(nr-1):
            for q in range(ns if closed else ns-1):
                q1=(q+1)%ns; f=[b+r*ns+q,b+r*ns+q1,b+(r+1)*ns+q1,b+(r+1)*ns+q]
                if uvbox: x0,y0,x1,y1=uvbox; U=[(x0+(x1-x0)*a/(ns-1),y0+(y1-y0)*c/(nr-1)) for a,c in ((q,r),(q+1,r),(q+1,r+1),(q,r+1))]
                else: U=[(u[q]*uvs,v[r]*uvs),(u[q+1]*uvs,v[r]*uvs),(u[q+1]*uvs,v[r+1]*uvs),(u[q]*uvs,v[r+1]*uvs)]
                if acc<0: f=f[::-1];U=U[::-1]
                s.uv[len(s.f)]=U; s.f.append(f); s.m.append(s.mi(mat)); s.sm.append(smooth)
        if cap:
            for r,fl in ((0,acc>=0),(nr-1,acc<0)):
                f=[b+r*ns+q for q in range(ns)]; f=f[::-1] if fl else f; s.uv[len(s.f)]=[(s.co[i][0]*uvs,s.co[i][1]*uvs+s.co[i][2]*uvs) for i in f]; s.f.append(f); s.m.append(s.mi(mat)); s.sm.append(False)
    def tube(s,P,r,mat,ns=10,flat=1,uvs=1,cap=True,smooth=True,col=(1,0,0),up=(0.1,.2,.97)):
        P=np.asarray(P,float); r=np.broadcast_to(r,len(P)); T=np.gradient(P,axis=0); R=[]
        for i,p in enumerate(P):
            t=unit(T[i]); a=unit(np.cross(t,up)); b=np.cross(a,t); th=np.linspace(0,2*np.pi,ns,endpoint=False); R.append(p+r[i]*(np.cos(th)[:,None]*a+np.sin(th)[:,None]*b*flat))
        s.grid(R,mat,True,cap,uvs,smooth,col)
    def box(s,c,h,mat,uvs=1,R=None,bev=.0):
        c=np.asarray(c,float); h=np.asarray(h,float); R=np.eye(3) if R is None else R
        a=bev; ring=lambda z,k:[(-h[0]+k,-h[1],z),(h[0]-k,-h[1],z),(h[0],-h[1]+k,z),(h[0],h[1]-k,z),(h[0]-k,h[1],z),(-h[0]+k,h[1],z),(-h[0],h[1]-k,z),(-h[0],-h[1]+k,z)]
        k=max(bev,1e-4); g=[ring(-h[2],k),ring(h[2],k)]; s.grid([[c+R@np.array(p) for p in q] for q in g],mat,True,True,uvs,False)
    def finish(s,name):
        me=bpy.data.meshes.new(name); me.from_pydata([tuple(c) for c in s.co],[],[tuple(f) for f in s.f]); 
        for m in s.mats: me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
        me.polygons.foreach_set("material_index",s.m); me.polygons.foreach_set("use_smooth",s.sm); ul=me.uv_layers.new(name="UVMap"); ca=me.color_attributes.new("Col",'BYTE_COLOR','CORNER')
        for p in me.polygons:
            for k,l in enumerate(p.loop_indices): ul.data[l].uv=s.uv[p.index][k]; ca.data[l].color=(*s.col[me.loops[l].vertex_index],1)
        me.update(); o=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(o); OBS[name]=o; return o
# ---------- swords: +X blade, +Z edge ----------
def sword(name,L,hf,hb,w,sori,mats,guard):
    m=M(); n=48; R=[]
    for i in range(n):
        t=i/(n-1); x=hf+.012+L*t; z=-sori*t*t; ww=w*(1-.22*t); k=1
        if t>.93: k=max(1-((t-.93)/.07)**1.5,.012)
        e=z+ww*.5*(2*k-1) if t>.93 else z+ww*.5; b=z-ww*.5; th=.0036*(1-.3*t)*(1 if t<.95 else .6)*(w/.031)**.5; mid=b+(e-b)*.36
        R.append([(x,0,e),(x,-th*.55,b+(e-b)*.66),(x,-th,mid),(x,-th*.75,b),(x,th*.75,b),(x,th,mid),(x,th*.55,b+(e-b)*.66)])
    V0=lambda t,q:(1,1.0 if q==0 else 0,t); m.grid(R,mats[0],True,True,1,False,V0)
    m.tube([(hf-.004,0,0),(hf+.030,0,0)],[w*.56,w*.52],mats[2],12,.34); 
    th=np.linspace(0,2*np.pi,28,endpoint=False); g=lambda x,r:[(x,math.sin(a)*r*(1+.05*math.cos(4*a)),math.cos(a)*r*(1+.05*math.cos(4*a))) for a in th]
    m.grid([g(hf-.007,guard*.94),g(hf-.005,guard),g(hf+.001,guard),g(hf+.003,guard*.94)],mats[2],True,True,4)
    X=np.linspace(-hb,hf-.007,26); m.tube([(x,0,.0015*math.sin((x+hb)/(hf+hb)*3)) for x in X],[w*.50*(1+.06*abs(2*(i/25)-1)**2) for i in range(26)],mats[1],12,.72,8)
    for s in (1,-1):       # diamond wrap
        P=[(x,s*math.cos((x+hb)*math.pi/.026)*w*.37,math.sin((x+hb)*math.pi/.026)*w*.52) for x in np.linspace(-hb+.012,hf-.014,150)]; m.tube(P,.0026*(w/.031),mats[3],5,1,8)
    m.tube([(-hb-.012,0,0),(-hb+.012,0,0)],[w*.50,w*.56],mats[2],12,.78); return m.finish(name)
sword('SM_Katana',.72,.060,.205,.031,.026,('blade','grip','brass','wrap_dark'),.040)
sword('SM_Odachi',1.26,.075,.36,.042,.072,('blade_boss','grip_boss','silver','wrap_white'),.054)
m=M(); P=[(-.16+1.36*t,0,-.075*t*t) for t in np.linspace(0,1,30)]; m.tube(P,.031,'lacquer_boss',14,.62,4); 
for a,b in ((-.165,-.12),(-.03,-.005),(.12,.145),(1.13,1.205)): 
    z=lambda x:-.075*((x+.16)/1.36)**2; m.tube([(a,0,z(a)),(b,0,z(b))],.0345,'silver',14,.66)
for k in range(7): a=np.linspace(0,2*np.pi,16); m.tube([(-.095+k*.009,math.cos(q)*.024,math.sin(q)*.036-.001) for q in a],.0052,'cord_blue',6)
m.finish('SM_Saya')
m=M(); m.grid([[(x,-w,0),(x,0,-w*.35),(x,w,0),(x,0,w*.35)] for x,w in ((0,.004),(.02,.016),(.13,.0004))],'blade',True,True,1,False); m.tube([(-.085,0,0),(.004,0,0)],.0055,'wrap_dark',8); a=np.linspace(0,2*np.pi,14); m.tube([(-.100+.014*math.cos(q),.014*math.sin(q),0) for q in a],.0035,'brass',6); m.finish('SM_Kunai')
# ---------- torii ----------
def torii(name):
    m=M(); W=2.55; H=5.6
    for s in (1,-1):
        R=[]; 
        for t in np.linspace(0,1,14):
            z=-1.2+(H+1.0)*t; c=V(s*(W+.16*(1-t)),0,z); r=.27-.05*t; R.append([c+r*(1+.018*math.sin(a*5+z*2.2)+.012*math.sin(a*11-z))*V(math.cos(a),math.sin(a),0) for a in np.linspace(0,2*np.pi,22,endpoint=False)])
        m.grid(R,'torii',True,True,.45); 
        m.grid([[V(s*(W+.13),0,z)+r*V(math.cos(a),math.sin(a),0) for a in np.linspace(0,2*np.pi,22,endpoint=False)] for z,r in ((-1.2,.40),(.30,.38),(.42,.33))],'torii_black',True,True,.45)
    def beam(z0,hw,hh,hd,mat,rise,over=0,n=25):
        R=[]
        for t in np.linspace(-1,1,n):
            z=z0+rise*abs(t)**2.4; x=t*hw; k=1+.10*abs(t)**3; R.append([(x,-hd*k,z-hh),(x+over*np.sign(t)*abs(t)**6,-hd*k*1.06,z+hh),(x+over*np.sign(t)*abs(t)**6,hd*k*1.06,z+hh),(x,hd*k,z-hh)])
        m.grid(R,mat,True,True,.45,False)
    beam(4.25,3.15,.17,.13,'torii',0); beam(5.42,3.75,.17,.22,'torii',.26,.06); beam(5.72,4.02,.13,.30,'torii_black',.33,.14)
    m.box((0,0,4.83),(.16,.10,.42),'torii',.45,bev=.01); m.box((0,-.13,4.85),(.26,.03,.36),'torii_black',.45,bev=.01)
    for s in (1,-1): m.box((s*2.62,0,4.25),(.05,.20,.24),'torii_black',.45)
    P=[(x,0,3.75-.42*(1-(x/2.45)**2)) for x in np.linspace(-2.42,2.42,60)]
    for ph in (0,np.pi): m.tube([(p[0],.075*math.cos(i*.55+ph),p[2]+.075*math.sin(i*.55+ph)) for i,p in enumerate(P)],[.085*(1-.35*abs(p[0]/2.45)**2) for p in P],'rope',8,1,3)
    for x in (-1.5,-.5,.5,1.5):
        z=3.72-.42*(1-(x/2.45)**2); R=[]
        for k in range(9): R.append([(x-.11+(.10 if k%4>1 else 0),-.02,z-.115*k),(x+.09+(.10 if k%4>1 else 0),.02,z-.115*k)])
        m.grid(R,'paper',False,False,1,False)
    return m.finish(name)
T=torii('SM_Torii')
pn=Vector((.50,0,1)).normalized(); pc=Vector((0,0,2.75))      # diagonal cut plane
for nm,inner in (('SM_ToriiLower',False),('SM_ToriiUpper',True)):
    o=T.copy(); o.data=T.data.copy(); o.name=nm; bpy.context.scene.collection.objects.link(o); o.data.materials.append(bpy.data.materials.new('cut_glow') if 'cut_glow' not in bpy.data.materials else bpy.data.materials['cut_glow']); ci=len(o.data.materials)-1
    bm=bmesh.new(); bm.from_mesh(o.data); g=bm.verts[:]+bm.edges[:]+bm.faces[:]; r=bmesh.ops.bisect_plane(bm,geom=g,plane_co=pc,plane_no=pn,clear_inner=inner,clear_outer=not inner)
    ed=[e for e in r['geom_cut'] if isinstance(e,bmesh.types.BMEdge)]; f=bmesh.ops.holes_fill(bm,edges=ed,sides=0)
    for q in f['faces']: q.material_index=ci
    bm.to_mesh(o.data); bm.free(); OBS[nm]=o
# ---------- stone lantern, paper lantern ----------
m=M(); poly=lambda r,z,n=6,tw=0:[(r*math.cos(a+tw),r*math.sin(a+tw),z) for a in np.linspace(0,2*np.pi,n,endpoint=False)]
m.grid([poly(.42,-.6),poly(.42,.10),poly(.34,.18)],'stone',True,True,1,False); m.grid([poly(.17,.18,16),poly(.14,.5,16),poly(.16,.62,16),poly(.14,.74,16),poly(.17,1.05,16)],'stone',True,False,1); m.grid([poly(.18,1.05),poly(.37,1.17),poly(.37,1.25)],'stone',True,True,1,False)
for k in range(6): a=k*math.pi/3; m.box((.24*math.cos(a),.24*math.sin(a),1.43),(.035,.035,.18),'stone',1)
m.grid([poly(.19,1.27),poly(.19,1.59)],'lantern_glow',True,True,1,False); m.grid([poly(.30,1.60),poly(.58,1.63),poly(.55,1.70),poly(.26,1.88),poly(.10,1.95)],'stone',True,True,1,False); m.grid([poly(.10,1.95,12),poly(.14,2.03,12),poly(.10,2.12,12),poly(.01,2.21,12)],'stone',True,True,1); m.finish('SM_StoneLantern')
m=M(); m.box((0,0,.02),(.17,.17,.022),'wood',2); m.grid([[(x*s,y*s,z) for x,y in ((-1,-1),(1,-1),(1,1),(-1,1))] for z,s in ((.045,.125),(.36,.140))],'paper_glow',True,False,3,False)
for x in (-1,1):
    for y in (-1,1): m.box((x*.135,y*.135,.20),(.009,.009,.17),'wood',2)
m.finish('SM_FloatLantern')
# ---------- rocks ----------
for k in range(3):
    bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=5,radius=1); o=Vector((k*7.3,k*3.1,1)); sc=((1.25,.9,.7),(.9,1.0,1.35),(1.6,1.1,.5))[k]
    for v in bm.verts:
        p=v.co.copy(); d=noise.fractal(p*1.1+o,1,2.1,5)*.30; c=noise.cell(p*1.7+o)*.16; r=noise.ridged_multi_fractal(p*2.3+o,1,2.2,4,1,2)*.05; v.co=p*(1+d+c+r-.05); v.co=Vector((v.co.x*sc[0],v.co.y*sc[1],v.co.z*sc[2]))
    me=bpy.data.meshes.new(f'SM_Rock{k}'); bm.normal_update(); uvl=bm.loops.layers.uv.new('UVMap')
    for f in bm.faces:
        f.smooth=True; n=[abs(a) for a in f.normal]; ax=n.index(max(n))
        for l in f.loops: c=l.vert.co; l[uvl].uv=((c.y,c.z),(c.x,c.z),(c.x,c.y))[ax]
    bm.to_mesh(me); bm.free(); me.materials.append(bpy.data.materials.new('rock') if 'rock' not in bpy.data.materials else bpy.data.materials['rock']); ob=bpy.data.objects.new(f'SM_Rock{k}',me); bpy.context.scene.collection.objects.link(ob); OBS[ob.name]=ob
# ---------- the old cherry ----------
m=M(); tips=[]
def branch(p,d,r,L,dep):
    n=max(int(L/.28),4); P=[p]; R=[r]; d=unit(d)
    for i in range(n):
        d=unit(d+rng.normal(size=3)*(.16 if dep else .10)+V(0,0,.05 if dep<3 else -.05)); P.append(P[-1]+d*L/n); R.append(r*(1-.42*(i+1)/n)); 
        if dep>=3: tips.append((P[-1].copy(),d.copy(),dep))
    R=np.array(R)*(1+.07*np.sin(np.arange(len(R))*1.9+p[0]*3)); m.tube(P,R,'bark',max(14-dep*2,5),1,.6,cap=dep>2)
    if dep<5:
        for k in range((3,3,3,3,2)[dep]):
            j=int(rng.uniform(.45,1.0)*(len(P)-1)); a=unit(np.cross(d,rng.normal(size=3))); nd=unit(d*rng.uniform(.45,.9)+a*rng.uniform(.6,1.05)+V(0,0,.22 if dep<2 else .02)); branch(P[j],nd,R[j]*rng.uniform(.55,.72),L*rng.uniform(.62,.80),dep+1)
branch(V(0,0,-.7),V(.32,-.10,1),.62,3.6,0)
for a in np.linspace(0,2*np.pi,7,endpoint=False): m.tube([V(0,0,.55)+V(math.cos(a),math.sin(a),0)*.35,V(.9*math.cos(a+.2),.9*math.sin(a+.2),.08),V(1.9*math.cos(a+.35),1.9*math.sin(a+.35),-.32)],[.30,.20,.05],'bark',9,1,.6)
nb=0
for p,d,dep in tips:
    for k in range(3 if dep>3 else 2):
        c=p+rng.normal(size=3)*.20; u=unit(rng.normal(size=3)); w=unit(np.cross(u,rng.normal(size=3))); s=rng.uniform(.16,.30); ph=float(rng.random()); m.grid([[c-u*s-w*s,c+u*s-w*s],[c-u*s+w*s,c+u*s+w*s]],'blossom',False,False,1,False,(1,ph,1),uvbox=(0,0,1,1)); nb+=1
m.finish('SM_Cherry'); print("CHERRY tips",len(tips),"cards",nb,"faces",len(m.f))
# ---------- pampas reeds, spider lily ----------
m=M()
for k in range(46):
    a=rng.uniform(0,2*np.pi); r=rng.random()**.5*.45; b=V(math.cos(a)*r,math.sin(a)*r,-.15); h=rng.uniform(.75,1.55); ln=V(*(rng.normal(size=2)*.22),0); n=7; w=.011; sd=unit(V(rng.normal(),rng.normal(),0)); plume=k%3==0; h*=1.25 if plume else 1
    P=[b+V(0,0,h*t)+ln*t**2.2*h for t in np.linspace(0,1,n)]; ph=float(rng.random())
    m.grid([[p-sd*w*(1-t**2*.9)*(.5 if plume else 1),p+sd*w*(1-t**2*.9)*(.5 if plume else 1)] for p,t in zip(P,np.linspace(0,1,n))],'reed',False,False,1,True,lambda v,u,ph=ph:(1,ph,v),uvbox=(0,0,.45,1))
    if plume:
        e=P[-1]; dr=unit(P[-1]-P[-2]); q=[e-dr*.06+dr*.42*t+V(ln[0],ln[1],-.10)*t*t*1.2 for t in np.linspace(0,1,6)]
        for s2 in (sd,np.cross(sd,V(0,0,1))): m.grid([[p-s2*.050*math.sin(min(t*1.15+.12,1)*math.pi)**.7,p+s2*.050*math.sin(min(t*1.15+.12,1)*math.pi)**.7] for p,t in zip(q,np.linspace(0,1,6))],'plume',False,False,1,True,lambda v,u,ph=ph:(1,ph,1),uvbox=(0,0,1,1))
m.finish('SM_Reeds')
m=M()
for k in range(5):
    b=V(*(rng.normal(size=2)*.16),-.12); h=rng.uniform(.42,.66); ln=V(*(rng.normal(size=2)*.06),0); P=[b+V(0,0,h*t)+ln*t*t for t in np.linspace(0,1,6)]; ph=float(rng.random()); m.tube(P,.0055,'lily_stem',5,1,1,True,True,lambda v,u,ph=ph:(1,ph,v)); e=P[-1]
    for fl in range(6):
        a0=fl*math.pi/3+k; c=V(math.cos(a0),math.sin(a0),0)
        for j in range(5):
            a=a0+(j-2)*.42; d=V(math.cos(a),math.sin(a),0); q=[e+c*.012+d*(.085*math.sin(t*2.5))+V(0,0,.105*math.sin(t*1.9)-.02*t) for t in np.linspace(0,1,6)]; s2=unit(np.cross(d,V(0,0,1))); m.grid([[p-s2*.0055*(1-t*.6),p+s2*.0055*(1-t*.6)] for p,t in zip(q,np.linspace(0,1,6))],'lily',False,False,1,True,(1,ph,1))
        for j in range(3): d=unit(c+V(*(rng.normal(size=2)*.25),0)); q=[e+d*(.15*t)+V(0,0,.15*t**1.8) for t in np.linspace(0,1,5)]; s2=unit(np.cross(d,V(0,0,1))); m.grid([[p-s2*.0014,p+s2*.0014] for p in q],'lily',False,False,1,True,(1,ph,1))
m.finish('SM_Lily')
# ---------- mountains (ring silhouettes), petal, halo ----------
for k,(R0,H,sd) in enumerate(((300,46,3.),(420,92,9.))):
    m=M(); n=400; A=np.linspace(0,2*np.pi,n); R=[]
    hh=[H*(.25+.75*max(0,noise.fractal(Vector((math.cos(a)*2.2+sd,math.sin(a)*2.2,sd)),.9,2.05,8)*.9+.45)) for a in A]; hh[-1]=hh[0]
    for t in (0,.35,.7,1): R.append([(math.cos(a)*(R0+t*40),math.sin(a)*(R0+t*40),-6+h*t**.9) for a,h in zip(A,hh)])
    m.grid(R,'mountain',False,False,.01,True,lambda v,u:(1,0,v)); m.finish(f'SM_Mountain{k}')
m=M(); m.grid([[(-.5,0,-.5),(.5,0,-.5)],[(-.5,0,.5),(.5,0,.5)]],'petal',False,False,1,False,(1,0,0),uvbox=(0,0,1,1)); m.finish('SM_Card')
m=M(); m.grid([[(r*math.cos(a),0,r*math.sin(a)) for a in np.linspace(0,2*np.pi,96)] for r in (.80,1.0)],'halo',False,False,1,True,(1,0,0),uvbox=(0,0,1,1)); m.finish('SM_Halo')
import os; os.makedirs("K:/art/data/props",exist_ok=True)
for n,o in OBS.items():
    for q in bpy.data.objects:q.select_set(False)
    o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=f"K:/art/data/props/{n}.fbx",use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',bake_anim=False,colors_type='LINEAR'); print("PROP",n,len(o.data.vertices),[m.name for m in o.data.materials])
bpy.ops.wm.save_as_mainfile(filepath="K:/art/data/props.blend")
# preview
from flib import setup_render,shoot
cols=dict(torii=(.32,.045,.03),torii_black=(.02,.02,.022),rope=(.5,.4,.25),stone=(.22,.22,.22),rock=(.12,.12,.13),bark=(.05,.04,.04),blossom=(.75,.62,.66),reed=(.28,.24,.14),plume=(.7,.66,.58),lily=(.6,.02,.02),lily_stem=(.08,.18,.05),blade=(.7,.7,.72),blade_boss=(.1,.1,.12),silver=(.7,.72,.78),lantern_glow=(1,.5,.15),paper_glow=(1,.6,.25),paper=(.8,.8,.75),mountain=(.05,.06,.08))
for k,c in cols.items():
    mt=bpy.data.materials.get(k)
    if mt: mt.use_nodes=True; next(x for x in mt.node_tree.nodes if x.type=="BSDF_PRINCIPLED").inputs["Base Color"].default_value=(*c,1)
pos=dict(SM_Torii=(-4,3,0),SM_ToriiLower=(6,3,0),SM_ToriiUpper=(6.8,3,-.35),SM_StoneLantern=(-1.2,-4,0),SM_FloatLantern=(0,-6,0),SM_Rock0=(2.5,-3,0),SM_Rock1=(5,-3,0),SM_Rock2=(8,-3,0),SM_Cherry=(14,6,0),SM_Reeds=(-3,-5,0),SM_Lily=(-.9,-7,0),SM_Odachi=(-.6,-8.6,1.5),SM_Saya=(-.6,-8.6,1.32),SM_Katana=(-.6,-8.6,1.14),SM_Kunai=(-.6,-8.6,1.03))
for n,o in OBS.items():
    if n in pos:o.location=pos[n]
    else:o.hide_render=True
c=setup_render(); sc=bpy.context.scene; sc.render.resolution_x=1500; sc.render.resolution_y=640
for l in bpy.data.lights: l.energy*=14; l.size=6
for o in bpy.data.objects:
    if o.type=='LIGHT': o.location*=3.2
shoot(c,"K:/art/data/r_props.png",(2.5,-19,3.6),(4.2,0,2.6),38)
for l in bpy.data.lights: l.energy/=30
shoot(c,"K:/art/data/r_swords.png",(0,-11.2,1.3),(0,-8.6,1.28),48)
