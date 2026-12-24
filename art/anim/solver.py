"""Batch pose solver. Authoring space (F,R,U) cm, F forward, R right, U up. Component space X=-R, Y=F, Z=U (UE mannequin faces +Y)."""
import numpy as np, json
from scipy.ndimage import gaussian_filter1d
REF=json.load(open("K:/art/data/refpose.json")); PAR=json.load(open("K:/art/data/parents.json"))
NAMES=[n for n in REF["names"]]; parent={n:PAR.get(n) for n in NAMES}
for n in NAMES:
    if n!="root" and parent.get(n) is None: parent[n]="root"
parent["wpn_r"]="hand_r"; parent["wpn_l"]="hand_l"
RP={n:np.array(REF["world"][n][:3]) for n in NAMES}; RQ={n:np.array(REF["world"][n][3:7]) for n in NAMES}
rad=np.pi/180
def unit(v): return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)
def qmul(a,b):
    ax,ay,az,aw=np.moveaxis(np.asarray(a),-1,0); bx,by,bz,bw=np.moveaxis(np.asarray(b),-1,0)
    return np.stack([aw*bx+ax*bw+ay*bz-az*by,aw*by-ax*bz+ay*bw+az*bx,aw*bz+ax*by-ay*bx+az*bw,aw*bw-ax*bx-ay*by-az*bz],-1)
def qinv(q): return np.asarray(q)*np.array([-1,-1,-1,1])
def qrot(q,v):
    q=np.asarray(q); v=np.broadcast_to(v,q.shape[:-1]+(3,)); u=q[...,:3]; t=2*np.cross(u,v); return v+q[...,3:]*t+np.cross(u,t)
def qaxis(ax,a):
    a=np.asarray(a,float)[...,None]/2; ax=unit(np.asarray(ax,float)); return np.concatenate(np.broadcast_arrays(ax*np.sin(a),np.cos(a)[...,:1]) if False else [np.broadcast_to(ax,a.shape[:-1]+(3,))*np.sin(a),np.cos(a)],-1)
def qnlerp(a,b,t):
    t=np.asarray(t,float); t=t[...,None] if t.ndim else t; s=np.sign((a*b).sum(-1,keepdims=True)); s=np.where(s==0,1,s); return unit(a*(1-t)+b*s*t)
def qmat(X,Y,Z):
    m=np.stack([X,Y,Z],-1); t=np.trace(m,axis1=-2,axis2=-1); q=np.empty(m.shape[:-2]+(4,))
    K=np.empty(m.shape[:-2]+(4,4)); xx,yy,zz=m[...,0,0],m[...,1,1],m[...,2,2]
    K[...,0,0]=xx-yy-zz;K[...,1,1]=yy-xx-zz;K[...,2,2]=zz-xx-yy;K[...,3,3]=t
    K[...,0,1]=K[...,1,0]=m[...,0,1]+m[...,1,0];K[...,0,2]=K[...,2,0]=m[...,0,2]+m[...,2,0];K[...,1,2]=K[...,2,1]=m[...,1,2]+m[...,2,1]
    K[...,0,3]=K[...,3,0]=m[...,2,1]-m[...,1,2];K[...,1,3]=K[...,3,1]=m[...,0,2]-m[...,2,0];K[...,2,3]=K[...,3,2]=m[...,1,0]-m[...,0,1]
    w,v=np.linalg.eigh(K/3); q=v[...,:,3]; return cont(q)
def cont(q):
    q=q.copy()
    if q.ndim==2:
        d=(q[1:]*q[:-1]).sum(-1); s=np.cumprod(np.where(d<0,-1,1)); q[1:]*=s[:,None]
        if q[0,3]<0: q=-q
    return q
def twist_of(q,ax):
    p=(q[...,:3]*ax).sum(-1); t=2*np.arctan2(p,q[...,3]); return (t+np.pi)%(2*np.pi)-np.pi
def c(v): v=np.asarray(v,float); return np.stack([-v[...,1],v[...,0],v[...,2]],-1)      # (F,R,U)->component
def sst(x): x=np.clip(x,0,1); return x*x*(3-2*x)
# --- body rotations. yaw + = turn right, pitch + = lean forward, roll + = lean right ---
def ypr(y,p,r):
    y,p,r=(np.asarray(a,float)*rad for a in (y,p,r))
    return qmul(qaxis([0,0,1.],y),qmul(qaxis([1.,0,0],-p),qaxis([0,1.,0],-r)))
def merge(keys):
    d={}
    for k in keys: d[round(k[0],4)]=k       # a later key at the same time replaces the earlier one
    return [d[x] for x in sorted(d)]
def curve(keys,T,dim,per=False):
    """keys: [(t,(v..),flag)] flag: ''=smooth, 'h'=extreme (zero velocity). Hermite."""
    ks=merge(keys); t=np.array([k[0] for k in ks],float); v=np.array([np.broadcast_to(k[1],dim) for k in ks],float); fl=[k[2] if len(k)>2 else '' for k in ks]; n=len(t)
    if n==1: return np.repeat(v,len(T),0)
    m=np.zeros_like(v)
    for i in range(n):
        if per and i in (0,n-1): m[i]=(v[1]-v[n-2])/((t[1]-t[0])+(t[n-1]-t[n-2]))
        elif 0<i<n-1 and 'h' not in fl[i]:
            a=(v[i]-v[i-1])/(t[i]-t[i-1]); b=(v[i+1]-v[i])/(t[i+1]-t[i]); w1,w2=t[i+1]-t[i],t[i]-t[i-1]; k=(a*w1+b*w2)/(w1+w2)
            m[i]=np.where(a*b<=0,k*.35,np.sign(k)*np.minimum(np.abs(k),2.6*np.minimum(np.abs(a),np.abs(b))+.25*np.maximum(np.abs(a),np.abs(b))))
    i=np.clip(np.searchsorted(t,T,'right')-1,0,n-2); h=(t[i+1]-t[i])[:,None]; u=np.clip((T-t[i])[:,None]/h,0,1); u2,u3=u*u,u**3
    return (2*u3-3*u2+1)*v[i]+(u3-2*u2+u)*h*m[i]+(-2*u3+3*u2)*v[i+1]+(u3-u2)*h*m[i+1]
def sword_frame(az,el,roll):
    az,el,roll=(np.asarray(a,float)*rad for a in (az,el,roll)); ca,sa,ce,se=np.cos(az),np.sin(az),np.cos(el),np.sin(el)
    B=np.stack([ce*ca,ce*sa,se],-1); E0=np.stack([se*ca,se*sa,-ce],-1); L=np.stack([sa,-ca,0*sa],-1); E=np.cos(roll)[...,None]*E0+np.sin(roll)[...,None]*L
    B,E=c(B),c(E); return qmat(B,np.cross(E,B),E)
def qcurve(keys,T,per=False):
    """smooth quaternion path through keyed frames"""
    keys=merge(keys); q=cont(np.array([k[1] for k in keys])); ks=[(k[0],q[i],k[2] if len(k)>2 else '') for i,k in enumerate(keys)]; return unit(curve(ks,T,4,per))
# --- hand constants -------------------------------------------------------------------------------
HAND={}
for s in 'lr':
    h=RP['hand_'+s]; f=unit(RP['middle_01_'+s]-h); t=RP['index_01_'+s]-RP['pinky_01_'+s]; t=unit(t-f*(t@f)); n=np.cross(f,t); cu=RP['middle_03_'+s]-RP['middle_01_'+s]; cu=cu-f*(cu@f)-t*(cu@t); n=n if n@cu>0 else -n
    HAND[s]=dict(f=f,t=t,n=n,palm=f*8.2+n*3.4,sg=np.sign(np.cross(f,t)@n))
def hand_from_handle(s,Q,G,tilt,rho):
    """hand world rot+pos so that the palm wraps the handle at G. Q sword frame. tilt: blade leaning toward the fingers (deg)."""
    H=HAND[s]; B=qrot(Q,[1,0,0]); E=qrot(Q,[0,0,1]); sd=np.cross(B,E); rho=np.asarray(rho)[...,None]; e=np.cos(rho)*E+np.sin(rho)*sd; a=np.asarray(tilt)[...,None]
    f=np.cos(a)*e+np.sin(a)*B; t=np.cos(a)*B-np.sin(a)*e; n=np.cross(f,t)*H['sg']
    R0=np.stack([H['f'],H['t'],H['n']],-1); R1=np.stack([f,t,n],-1); D=R1@R0.T; Dq=qmat(D[...,:,0],D[...,:,1],D[...,:,2]); return Dq,G-qrot(Dq,H['palm'])
FING=[f"{f}_{i}" for f in ('index','middle','ring','pinky') for i in ('01','02','03')]+['thumb_01','thumb_02','thumb_03']
def finger_axis(s):
    H=HAND[s]; return unit(np.cross(H['f'],H['n']))
def solve(P,who='player'):
    """P: dict of dense channels (N x k). returns {bone: (pos N3, quat N4)} world, component space"""
    N=len(P['hip']); W={}; D={}
    hp=P['hip']; pel=RP['pelvis']+c(hp[:,:3]); D['pelvis']=ypr(hp[:,3],hp[:,4],hp[:,5]); ch=P['chest']; Dc=ypr(ch[:,0],ch[:,1],ch[:,2]); hd=P['head']; Dh=ypr(hd[:,0],hd[:,1],hd[:,2])
    legs={}
    for s,sg in (('l',-1),('r',1)):      # sg: + right
        F=P['foot_'+s]; b0=RP['ball_'+s]; yaw0=np.arctan2(sg*(b0-RP['foot_'+s])[0]*-1,(b0-RP['foot_'+s])[1])/rad*1.0
        Dy=ypr(F[:,3]-yaw0*0-(6.5*sg),0*F[:,3],0*F[:,3]); Df=qmul(Dy,ypr(0*F[:,3],F[:,4],0*F[:,3])); ball=c(F[:,:3])+np.array([0,0,b0[2]]); ank=ball+qrot(Df,RP['foot_'+s]-b0); legs[s]=(Dy,Df,ank)
    la=np.linalg.norm(RP['calf_l']-RP['thigh_l']); lb=np.linalg.norm(RP['foot_l']-RP['calf_l']); Lm=(la+lb)*.990
    for _ in range(2):                   # drop the pelvis until both feet reach
        dz=np.zeros(N)
        for s in 'lr':
            hip=pel+qrot(D['pelvis'],RP['thigh_'+s]-RP['pelvis']); a=legs[s][2]; h2=((hip-a)[:,:2]**2).sum(1); mz=a[:,2]+np.sqrt(np.maximum(Lm*Lm-h2,1)); w=P['plant_'+s][:,0]; dz=np.minimum(dz,(mz-hip[:,2])*w)
        floor=np.minimum(64.-pel[:,2],-5.); dz=np.maximum(dz,floor)          # a lunge never sinks past this; the trailing foot drags instead
        pel=pel+np.stack([0*dz,0*dz,gaussian_filter1d(dz,2.2,mode='nearest') if N>12 else dz],-1)
    for s in 'lr':
        Dy,Df,ank=legs[s]; hip=pel+qrot(D['pelvis'],RP['thigh_'+s]-RP['pelvis']); hz=ank-hip; h=np.linalg.norm(hz[:,:2],axis=-1); hm=np.sqrt(np.maximum((Lm*1.004)**2-hz[:,2]**2,1)); k=np.where(h>hm,hm/np.maximum(h,1e-3),1.); ank=ank.copy(); ank[:,:2]=hip[:,:2]+hz[:,:2]*k[:,None]; legs[s]=(Dy,Df,ank)
    W['pelvis']=pel
    prev='pelvis'
    for b,fr in (('spine_01',.10),('spine_02',.26),('spine_03',.46),('spine_04',.72),('spine_05',1.)):
        D[b]=qnlerp(D['pelvis'],Dc,np.full(N,fr)); W[b]=W[prev]+qrot(D[prev],RP[b]-RP[prev]); prev=b
    for b,fr in (('neck_01',.30),('neck_02',.62),('head',1.)):
        D[b]=qnlerp(Dc,Dh,np.full(N,fr)); W[b]=W[prev]+qrot(D[prev],RP[b]-RP[prev]); prev=b
    SQ=P['sq']; SG=c(P['sg']); items={'r':(SQ,SG)}
    for ps in range(3):
        pull=np.zeros((N,3))
        hand={}
        for s,sg in (('r',1),('l',-1)):
            H=HAND[s]; cl='clavicle_'+s; ua,lo,ha='upperarm_'+s,'lowerarm_'+s,'hand_'+s; W[cl]=W['spine_05']+qrot(Dc,RP[cl]-RP['spine_05'])
            A,Bl=np.linalg.norm(RP[lo]-RP[ua]),np.linalg.norm(RP[ha]-RP[lo]); rho=np.zeros(N); tilt=np.full(N,24*rad)
            if s=='r': Q,G,wh=SQ,SG,np.ones(N)
            else:
                off=P['lgrip'][:,0]; Q=SQ; G=SG+qrot(SQ,np.stack([-off,0*off,0*off],-1)); wh=P['lh_w'][:,0]
            wf=np.zeros(N)
            fw=P['rh_free_w'][:,0] if s=='r' else (P['l2_w'][:,0] if 'l2_w' in P else np.zeros(N))
            for it in range(4):
                Dq,Hp=hand_from_handle(s,Q,G,tilt,rho)
                if s=='l':
                    if 'l2q' in P:           # second item (scabbard)
                        Dq2,Hp2=hand_from_handle(s,P['l2q'],c(P['l2g']),tilt*0+18*rad,rho*0); 
                    else: Dq2,Hp2=Dq,Hp
                    free=c(P['lhand'][:,:3]); m2=P['l2_w'][:,0] if 'l2_w' in P else np.zeros(N)
                    tgt=Hp*wh[:,None]+(Hp2*m2[:,None]+free*(1-m2)[:,None])*(1-wh)[:,None]
                else: 
                    fr=c(P['rhand'][:,:3]); tgt=Hp*(1-fw)[:,None]+fr*fw[:,None]
                # clavicle follows the reach
                sh0=W[cl]+qrot(Dc,RP[ua]-RP[cl]); v=qrot(qinv(Dc),tgt-sh0); el=np.clip((v[:,2]+8)/42,-.35,1.); fo=np.clip(v[:,1]/55,-.5,1.); ac=np.clip(v[:,0]*(1 if s=='r' else -1)/45,-.5,1.)
                Dcl=qmul(Dc,qmul(qaxis([0,1.,0],(13*el*sg)*rad*1.0),qaxis([0,0,1.],-sg*(9*fo+7*ac)*rad))); D[cl]=Dcl; S=W[cl]+qrot(Dcl,RP[ua]-RP[cl]); W[ua]=S
                d=tgt-S; L=np.linalg.norm(d,axis=-1); Lc=np.clip(L,abs(A-Bl)+4,(A+Bl)*.996); u=unit(d); T2=S+u*Lc[:,None]
                if ps<2 and it==3: pull=pull-u*(np.maximum(L-(A+Bl)*.985,0)*(wh*.999 if s=='l' else 1-fw))[:,None]
                vl=qrot(qinv(Dc),u); up=np.clip(vl[:,2],-1,1); pol=np.stack([-sg*(.70+.35*np.maximum(up,0)),-.55+.15*up,-.85+1.05*np.maximum(up,0)],-1); pol=qrot(Dc,pol)+c(P['elb_'+s])
                pol=unit(pol-u*(pol*u).sum(-1,keepdims=True)); ca=np.clip((A*A+Lc*Lc-Bl*Bl)/(2*A*Lc),-1,1); El=S+u*(A*ca)[:,None]+pol*(A*np.sqrt(1-ca*ca))[:,None]
                W[lo]=El; W[ha]=T2; nn=unit(np.cross(El-S,T2-El)); r0u,r0l=unit(RP[lo]-RP[ua]),unit(RP[ha]-RP[lo]); rn=unit(np.cross(r0u,r0l))
                def al(d0,n0,d1,n1): 
                    R0=np.stack([d0,n0,np.cross(d0,n0)],-1); R1=np.stack([d1,n1,np.cross(d1,n1)],-1); M=R1@R0.T; return qmat(M[...,:,0],M[...,:,1],M[...,:,2])
                D[ua]=al(r0u,rn,unit(El-S),nn); D[lo]=al(r0l,rn,unit(T2-El),nn)
                # relax the wrist: slide the grip so the hand leans toward the forearm line
                fa=unit(T2-El); Bv,Ev=qrot(Q,[1,0,0]),qrot(Q,[0,0,1]); sd=np.cross(Bv,Ev); fe,fs,fb=(fa*Ev).sum(-1),(fa*sd).sum(-1),(fa*Bv).sum(-1)
                r_t=np.clip(np.arctan2(fs,np.maximum(fe,.15)),-48*rad,48*rad); t_t=np.clip(np.arctan2(fb,np.sqrt(fe*fe+fs*fs)+.15),-14*rad,52*rad)
                sm=(lambda x:gaussian_filter1d(x,2.5,mode='nearest')) if N>14 else (lambda x:x); rho=sm(r_t*.75); tilt=sm(24*rad*.35+t_t*.65)
            neutral=qmul(D[lo],qaxis(unit(RP[ha]-RP[lo]),(P['lroll'][:,0] if s=='l' else P['rroll'][:,0])*rad))
            if s=='l': Dm=qnlerp(neutral,Dq2,m2); D[ha]=cont(qnlerp(Dm,Dq,wh))
            else: D[ha]=cont(qnlerp(Dq,neutral,fw))
            ax=unit(RP[ha]-RP[lo]); tw=np.unwrap(twist_of(qmul(qinv(D[lo]),D[ha]),ax)); tw=tw-2*np.pi*round(float(np.mean(tw))/(2*np.pi))
            for b,fr in (('lowerarm_twist_02_'+s,.34),('lowerarm_twist_01_'+s,.70)): D[b]=qmul(D[lo],qaxis(ax,tw*fr)); W[b]=W[lo]+qrot(D[lo],RP[b]-RP[lo])
            ax=unit(RP[lo]-RP[ua]); tw=np.unwrap(twist_of(qmul(qinv(D[cl]),D[ua]),ax)); tw=tw-2*np.pi*round(float(np.mean(tw))/(2*np.pi))
            for b,fr in (('upperarm_twist_01_'+s,-.62),('upperarm_twist_02_'+s,-.28)): D[b]=qmul(D[ua],qaxis(ax,tw*fr)); W[b]=W[ua]+qrot(D[ua],RP[b]-RP[ua])
            # fingers
            cv=P['fist_'+s][:,0]; fx=finger_axis(s); sgn=1 if np.dot(qrot(qaxis(fx,np.array(.5)),HAND[s]['f']),HAND[s]['n'])>0 else -1
            for f in ('index','middle','ring','pinky'):
                m=f+'_metacarpal_'+s; D[m]=D[ha]; W[m]=W[ha]+qrot(D[ha],RP[m]-RP[ha]); pb,ang=m,0
                for j,amp in (('01',58),('02',72),('03',46)):
                    b=f'{f}_{j}_{s}'; ang=ang+amp*cv-(1-cv)*0; D[b]=qmul(D[ha],qaxis(fx,sgn*ang*rad)); W[b]=W[pb]+qrot(D[pb],RP[b]-RP[pb]); pb=b
            pb=ha; tx=unit(HAND[s]['t']); 
            for j,a1,a2 in (('01',18,26),('02',26,30),('03',36,34)):
                b=f'thumb_{j}_{s}'; D[b]=qmul(D[ha],qmul(qaxis(tx,-HAND[s]['sg']*0*rad*cv),qaxis(fx,sgn*a2*rad*cv*(1 if j!='01' else .6)))); W[b]=W[pb]+qrot(D[pb],RP[b]-RP[pb]); pb=b
            hand[s]=(Q,G)
        if ps<2: SG=SG+(gaussian_filter1d(pull,1.6,axis=0,mode='nearest') if N>12 else pull)
    # legs
    for s,sg in (('l',-1),('r',1)):
        Dy,Df,ank=legs[s]; th,ca_,fo='thigh_'+s,'calf_'+s,'foot_'+s; H=W['pelvis']+qrot(D['pelvis'],RP[th]-RP['pelvis']); W[th]=H; d=ank-H; L=np.linalg.norm(d,axis=-1); Lc=np.clip(L,18,(la+lb)*.998); u=unit(d); T2=H+u*Lc[:,None]
        py=P['foot_'+s][:,3]*.65+P['hip'][:,3]*.35+sg*9+P['knee_'+s][:,0]; pol=c(np.stack([np.cos(py*rad),np.sin(py*rad),0*py+.12],-1)); pol=unit(pol-u*(pol*u).sum(-1,keepdims=True)); cs=np.clip((la*la+Lc*Lc-lb*lb)/(2*la*Lc),-1,1); K=H+u*(la*cs)[:,None]+pol*(la*np.sqrt(1-cs*cs))[:,None]
        W[ca_]=K; W[fo]=T2; nn=unit(np.cross(pol,u)); r0u,r0l=unit(RP[ca_]-RP[th]),unit(RP[fo]-RP[ca_]); ru=unit(RP[fo]-RP[th]); rp=np.array([-sg*.16,1.,.0]); rp=unit(rp-ru*(rp@ru)); rn=unit(np.cross(rp,ru))
        def al2(d0,d1):
            n0=unit(rn-d0*(rn@d0)); n1=unit(nn-d1*(nn*d1).sum(-1,keepdims=True)); R0=np.stack([d0,n0,np.cross(d0,n0)],-1); R1=np.stack([d1,n1,np.cross(d1,n1)],-1); M=R1@R0.T; return qmat(M[...,:,0],M[...,:,1],M[...,:,2])
        D[th]=al2(r0u,unit(K-H)); D[ca_]=al2(r0l,unit(T2-K)); D[fo]=Df; b='ball_'+s; W[b]=W[fo]+qrot(Df,RP[b]-RP[fo]); D[b]=qnlerp(Df,Dy,np.clip(P['foot_'+s][:,4]/12,0,1)*.85)
        ax=unit(RP[ca_]-RP[th]); tw=np.unwrap(twist_of(qmul(qinv(D['pelvis']),D[th]),ax))
        for b,fr in (('thigh_twist_01_'+s,-.6),('thigh_twist_02_'+s,-.25)): D[b]=qmul(D[th],qaxis(ax,tw*fr)); W[b]=W[th]+qrot(D[th],RP[b]-RP[th])
        ax=unit(RP[fo]-RP[ca_]); tw=np.unwrap(twist_of(qmul(qinv(D[ca_]),D[fo]),ax))
        for b,fr in (('calf_twist_02_'+s,.3),('calf_twist_01_'+s,.62)): D[b]=qmul(D[ca_],qaxis(ax,tw*fr)); W[b]=W[ca_]+qrot(D[ca_],RP[b]-RP[ca_])
    out={b:(W[b],qmul(D[b],RQ[b])) for b in W}
    out['wpn_r']=(SG,SQ)
    if 'l2q' in P: out['wpn_l']=(c(P['l2g']),P['l2q'])
    return out
