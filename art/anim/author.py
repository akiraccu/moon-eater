import numpy as np, json, os
from solver import *
FPS=60; ALL={}
class Anim:
    def __init__(s,name,T,base,loop=False,lgrip=13.,**meta):
        s.name,s.T,s.loop,s.meta=name,T,loop,meta; s.k={}; s.ev=[]; s.lg=lgrip; s.base=base; s.f={'l':[],'r':[]}; s.airf=False; s.relf=False; s.noise=meta.pop('noise',0.); ALL[name]=s
        for ch in ('root','hip','ch','hd','sw','l2'): s.k[ch]=[]
        for ch,d in (('lw',1),('rf',0),('l2w',0),('fl',1),('fr',1)): s.k[ch]=[]
        for ch in ('lh','rh','el','er','lr','rr','kl','kr'): s.k[ch]=[]
        s.lead=(.030,.016,.0,.012)
    def K(s,t,_e='',**kw):
        for c_,v in kw.items(): s.k[c_].append((t,np.atleast_1d(np.array(v,float)),_e))
        return s
    def feet(s,l=None,r=None):
        if l: s.f['l']+=l
        if r: s.f['r']+=r
        return s
    def hit(s,t0,t1,**kw): s.ev.append(dict(e='hit',t=t0,t1=t1,**kw)); return s
    def E(s,e,t,**kw): s.ev.append(dict(e=e,t=t,**kw)); return s
    def begin(s,t=0,fl='h'):          # key the base stance
        for c_,v in s.base.items():
            if c_ in ('fl_','fr_'): s.f[c_[1]].append((t,)+tuple(v))
            else: s.k[c_].append((t,np.atleast_1d(np.array(v,float)),fl))
        return s
    def end(s,t=None,root=None,feet=True,fl='h'):
        """key the base stance again, feet planted relative to the final root"""
        t=s.T if t is None else t; rt=s.k['root'][-1][1] if s.k['root'] else np.zeros(3)
        for c_,v in s.base.items():
            if c_ in ('fl_','fr_'):
                if feet:
                    y=rt[2]*rad; f=np.array(v,float); s.f[c_[1]].append((t,rt[0]+f[0]*np.cos(y)-f[1]*np.sin(y),rt[1]+f[0]*np.sin(y)+f[1]*np.cos(y),f[2]+rt[2],f[3]))
            elif c_=='root': s.k[c_].append((t,np.array(rt,float),fl))
            else: s.k[c_].append((t,np.atleast_1d(np.array(v,float)),fl))
        return s
    def dense(s):
        N=int(round(s.T*FPS))+1; T=np.linspace(0,s.T,N); s.N=N; per=s.loop
        def C(ch,dim,dflt,sh=0.):
            ks=s.k[ch]; 
            if not ks: return np.broadcast_to(np.array(dflt,float),(N,dim)).copy()
            tt=(T+sh)%s.T if per else np.clip(T+sh,0,s.T); 
            if per and abs(sh)<1e-9: tt=T
            return curve(ks,tt,dim,per)
        P={}; L=s.lead; rt=C('root',3,(0,0,0)); s.rootc=rt; P['hip']=C('hip',6,(0,)*6,L[0]); P['chest']=C('ch',3,(0,0,0),L[1]); P['head']=C('hd',3,(0,0,0),L[2]); 
        sw=s.k['sw']; tt=T if per else np.clip(T-L[3],0,s.T); P['sg']=C('sw',6,(30,0,100,0,40,0))[:,:3]
        P['sq']=qcurve([(k[0],sword_frame(*k[1][3:6]),k[2]) for k in sw],tt,per) if sw else np.repeat(sword_frame(0,40,0)[None],N,0)
        if s.k['l2']: P['l2g']=C('l2',6,None)[:,:3]; P['l2q']=qcurve([(k[0],sword_frame(*k[1][3:6]),k[2]) for k in s.k['l2']],tt,per); P['l2_w']=np.clip(C('l2w',1,1),0,1)
        P['lh_w']=np.clip(C('lw',1,1),0,1); P['rh_free_w']=np.clip(C('rf',1,0),0,1); P['fist_l']=C('fl',1,1); P['fist_r']=C('fr',1,1); P['lgrip']=np.full((N,1),s.lg)
        P['lhand']=C('lh',3,(12,-34,92)); P['rhand']=C('rh',3,(6,34,90)); P['elb_l']=C('el',3,(0,0,0))*.02; P['elb_r']=C('er',3,(0,0,0))*.02; P['lroll']=C('lr',1,0); P['rroll']=C('rr',1,0); P['knee_l']=C('kl',1,0); P['knee_r']=C('kr',1,0)
        cy,sy=np.cos(rt[:,2]*rad),np.sin(rt[:,2]*rad)
        for q in 'lr':
            ks=merge(s.f[q]); o=np.zeros((N,5)); pl=np.ones(N)
            if s.airf or any(len(k)>5 for k in ks):
                d=curve([(k[0],np.array([k[1],k[2],k[5] if len(k)>5 else 0,k[3],k[4]]),'h' if i in (0,len(ks)-1) else '') for i,k in enumerate(ks)],T,5); o=d; pl=np.clip(1-d[:,2]/6,0,1)
            else:
                tk=np.array([k[0] for k in ks]); i=np.clip(np.searchsorted(tk,T,'right')-1,0,max(len(ks)-2,0))
                for n in range(N):
                    a=ks[i[n]]; b=ks[min(i[n]+1,len(ks)-1)]; h=b[0]-a[0]; u=np.clip((T[n]-a[0])/h,0,1) if h>0 else 1; dist=np.hypot(b[1]-a[1],b[2]-a[2]); w=sst(u); lift=min(3+dist*.13,15)*np.sin(np.pi*u)**.9 if dist>2.5 else 0
                    o[n]=[a[1]+(b[1]-a[1])*w,a[2]+(b[2]-a[2])*w,lift,a[3]+(b[3]-a[3])*w,a[4]+(b[4]-a[4])*w+(min(dist*.5,24)*np.sin(np.pi*min(u*1.35,1))*(1 if u<.74 else 0) if dist>2.5 else 0)]; pl[n]=1-.75*np.sin(np.pi*u) if dist>2.5 else 1
            x,y=o[:,0]-rt[:,0],o[:,1]-rt[:,1]
            if not s.relf: o[:,0],o[:,1]=x*cy+y*sy,-x*sy+y*cy; o[:,3]-=rt[:,2]
            P['foot_'+q]=o; P['plant_'+q]=pl[:,None]
        if s.noise:
            for ch,a in (('hip',(.5,.4,.6,.5,.5,.3)),('chest',(.8,.9,.4)),('head',(.7,.5,.4))): P[ch]=P[ch]+s.noise*np.array(a)*np.stack([np.sin(2*np.pi*T/s.T*(1+j%2)+j*1.7+len(ch)) for j in range(len(a))],1)
        return P
    def bake(s):
        P=s.dense(); W=solve(P); N=s.N; s.W=W; R=(c(np.concatenate([s.rootc[:,:2],0*s.rootc[:,:1]],1)),qaxis([0,0,1.],s.rootc[:,2]*rad)); s.R=R
        out={'root':(R[0],R[1])}
        for b,(p,q) in W.items():
            pa=parent[b]
            while pa!='root' and pa not in W: pa=parent[pa]
            if pa!=parent[b]: raise Exception((b,parent[b]))
            if pa=='root': out[b]=(p,cont(q))
            else: pp,pq=W[pa]; iq=qinv(pq); out[b]=(qrot(iq,p-pp),cont(unit(qmul(iq,q))))
        s.L=out; return out
def save(path,anims):
    os.makedirs(path,exist_ok=True); man=[]
    for a in anims:
        L=a.bake(); names=list(L); arr=np.concatenate([np.concatenate([np.broadcast_to(L[n][0],(a.N,3)),np.broadcast_to(L[n][1],(a.N,4))],1)[:,None] for n in names],1).astype('<f4'); assert np.isfinite(arr).all(),a.name
        arr.tofile(f"{path}/{a.name}.bin"); np.save(f"{path}/{a.name}_root.npy",a.rootc); man.append(dict(name=a.name,N=a.N,T=a.T,loop=a.loop,bones=names,ev=a.ev,meta=a.meta,root=[round(float(x),2) for x in a.rootc[-1]]))
    return man
