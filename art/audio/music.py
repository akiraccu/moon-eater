import sys; from dsp import *
from functools import lru_cache
def mf(m): return 440*2**((m-69)/12)
# ---------------- instruments (mono) ----------------
@lru_cache(None)
def taiko(kind,v,seed):
    r=rng(seed+hash(kind)%997 if False else seed); f0,d={'o':(56,1.5),'c':(84,.8),'s':(182,.26),'k':(420,.10)}[kind]; n=int(d*1.6*SR); t=np.arange(n)/SR; b=.6+.8*v
    x=np.zeros(n)
    for m,a,dc in ((1,1.,1.),(1.59,.55,.6),(2.14,.38,.45),(2.30,.3,.4),(2.65,.24,.33),(2.92,.2,.3),(3.5,.14,.24)):
        f=f0*m*r.uniform(.99,1.01); x+=a*np.sin(TAU*(f*t+f*.55*b*.028*(1-np.exp(-t/.028)))+r.uniform(0,.4))*np.exp(-6.9*t/(d*dc))
    x+=bp(noise(n,r),f0*3,min(f0*26,9000))*env(n,.0005,.022 if kind!='s' else .035)*(1.1+b)+bp(noise(n,r),160,900)*env(n,.0008,.06)*.8
    return sat(x*(.6+v),1.4)*v
def rim(v,seed): r=rng(seed); n=int(.2*SR); return (modes(n,np.array([880,1410,2230,3120])*r.uniform(.98,1.02),[1,.7,.5,.3],[.05,.04,.03,.02],r)+hp(noise(n,r),2000)*env(n,.0003,.008))*v
@lru_cache(None)
def pluck(m,d,br,seed,buzz=.5):
    """shamisen / biwa: string loop with a hard bachi strike on the skin and a rattling sawari"""
    r=rng(seed); f=mf(m); n=int(d*SR); N=SR/f; k=int(N-.5); fr=N-.5-k; ex=np.zeros(n); L=int(N)+1; e=noise(L,r); e=lfilter([1-br*.0+0,-(.82*(1-br))],[1],e); pos=int(L*.12)+1; ex[:L]=e; ex[pos:pos+L]-=e*.9
    g=.9968 if m>60 else .9975; s=.5-.32*br; a=np.zeros(k+3); a[0]=1; a[k]=-g*(1-s)*(1-fr); a[k+1]=-g*((1-s)*fr+s*(1-fr)); a[k+2]=-g*s*fr
    y=lfilter([1],a,ex); y/=np.abs(y).max()+1e-9; t=np.arange(n)/SR
    bz=np.tanh(y*9)*np.exp(-t*5.5); y=y*np.exp(-t*2.6)+buzz*hp(bz,1700)*.42; body=bp(y,260,720)*.9+bp(y,1100,2300)*.55; sk=modes(n,np.array([228,345,512]),[1,.6,.4],[.09,.07,.05],r)*.55+bp(noise(n,r),700,5200)*env(n,.0003,.010)*1.1
    return fade(y*.75+body+sk,0,.03)
def shaku(notes,total,seed=1,gain=1.):
    """notes: (t, midi, dur, vel). breathy bamboo flute with scoops, falling releases and widening vibrato"""
    r=rng(seed); n=int(total*SR); p=np.zeros(n); a=np.zeros(n); t=np.arange(n)/SR; vb=np.zeros(n)
    for (s,m,d,v) in notes:
        i,j=int(s*SR),min(int((s+d)*SR),n); q=np.arange(j-i)/SR; u=q/max(d,.01); sc=-1.1*np.exp(-q/.055)+.35*np.exp(-((q-.10)/.05)**2); rel=-1.3*np.clip((u-.86)/.14,0,1)**2; p[i:j]=m+sc+rel; vb[i:j]=np.clip((q-.35)/1.1,0,1)*np.minimum(d/1.5,1)*.42*np.sin(TAU*np.cumsum(4.1+1.5*u)/SR); at=.10 if d>.4 else .035; a[i:j]=np.maximum(a[i:j],v*np.minimum(1,q/at)*np.clip((1-u)/.16,0,1)**.7*(.72+.42*np.sin(np.pi*np.clip(u*1.05,0,1))))
    k=p>0; idx=np.where(k,np.arange(n),0); np.maximum.accumulate(idx,out=idx); p=p[idx]; p[p==0]=62; p=lp(p-62,38,1)+62; a=lp(a,22,1); f=mf(p+vb); ph=TAU*np.cumsum(f)/SR; am=1+.22*vb/.42*0+.16*vb
    y=(np.sin(ph)+.36*a*np.sin(2*ph+.4)+.22*a**2*np.sin(3*ph+1.)+.07*a**2*np.sin(4*ph))*a*am
    br=noise(n,r); y+=(svf(br,f*1.0,14.)*1.6+svf(br,f*2.02,9.)*.8+bp(br,1800,7500)*.10)*a*(.35+.35*(1-a)); return y*gain
def strings(m,d,v=1.,seed=1,voices=7,bright=2600,att=.35,rel=.5,trem=0.,wide=.07):
    n=int((d+rel)*SR); t=np.arange(n)/SR; r=rng(seed*131+int(m)); o=np.zeros((n,2)); e=np.minimum(1,t/att)**1.3*np.clip((d+rel-t)/rel,0,1)**1.5
    for k in range(voices):
        f=mf(m)*2**(r.normal(0,wide)/12); vib=.0032*np.sin(TAU*r.uniform(4.8,6.1)*t+r.uniform(0,6))*np.clip(t/.8,0,1); ph=np.cumsum(f*(1+vib))/SR+r.random(); q=ph%1; dt=f/SR; saw=2*q-1; b=np.where(q<dt,(2*q/dt-(q/dt)**2-1),0)+np.where(q>1-dt,(((q-1)/dt)**2+2*(q-1)/dt+1),0); saw-=b; pn=r.uniform(.15,.85); a=1.
        if trem: a=.45+.55*np.abs(np.sin(TAU*trem*t*.5+r.uniform(0,3)+.8*np.sin(TAU*.7*t+k)))
        o[:,0]+=saw*(1-pn)*a; o[:,1]+=saw*pn*a
    o/=voices**.5; 
    for c in range(2):
        x=o[:,c]; o[:,c]=lp(x,bright*(.6+.5*v),2)*.8+bp(x,280,520)*.5+bp(x,1050,1500)*.4+.02*bp(noise(n,r),1800,6000)
    return o*e[:,None]*v
def spic(m,v=1.,seed=1,d=.13): return strings(m,d,v,seed,5,3800,.006,.09,0,.05)*1.35
def choir(m,d,v=1.,seed=1,vowel='a',voices=8,att=.7,rel=1.):
    F={'a':((700,1.,90),(1150,.6,110),(2700,.22,160),(3500,.12,200)),'o':((420,1.,70),(800,.5,90),(2550,.10,160),(3300,.06,200)),'u':((320,1.,60),(700,.25,90),(2400,.05,160),(3200,.03,200))}[vowel]
    n=int((d+rel)*SR); t=np.arange(n)/SR; r=rng(seed*17+int(m)*3); o=np.zeros((n,2)); e=np.minimum(1,t/att)**1.5*np.clip((d+rel-t)/rel,0,1)**1.4
    for k in range(voices):
        f=mf(m)*2**(r.normal(0,.09)/12); j=lp(r.standard_normal(n),6,1); j/=j.std()+1e-9; ph=np.cumsum(f*(1+.0045*np.sin(TAU*r.uniform(4.6,5.8)*t+r.uniform(0,6))+.0016*j))/SR+r.random(); q=ph%1; g=np.where(q<.6,.5*(1-np.cos(np.pi*q/.6)),np.cos(np.pi*(q-.6)/.8)*(q<1)); g=np.diff(g,prepend=g[0])*SR/f*.22+.05*noise(n,r); pn=r.uniform(.1,.9); o[:,0]+=g*(1-pn); o[:,1]+=g*pn
    o/=voices**.5; y=np.zeros_like(o)
    for f,a,bw in F: y+=np.stack([bp(o[:,c],f-bw,f+bw,1) for c in range(2)],1)*a*1.5
    return y*e[:,None]*v
def bass(m,d,v=1.,seed=1): 
    n=int((d+.2)*SR); t=np.arange(n)/SR; f=mf(m); q=(f*t)%1; x=lp(2*q-1,420)*.9+np.sin(TAU*f*t)*.8; return x*np.minimum(1,t/.008)*np.clip((d+.2-t)/.2,0,1)*np.exp(-t*.9)*v
def kane(v=1,seed=1): r=rng(seed); n=int(1.6*SR); return modes(n,np.array([1310,2110,2790,3620,4710])*r.uniform(.995,1.005),[1,.7,.5,.4,.25],[1.3,.9,.7,.5,.35],r,beat=5)*np.minimum(1,T(1.6)/.001)*v
# ---------------- mixer ----------------
class Mix:
    def __init__(s,d,tail=6.): s.n=int(d*SR); s.d=d; s.N=s.n+int(tail*SR); s.b={}
    def put(s,bus,x,t,g=1.,pan=0.):
        b=s.b.setdefault(bus,np.zeros((s.N,2))); 
        if x.ndim==1: x=np.stack([x*np.cos((pan+1)*np.pi/4),x*np.sin((pan+1)*np.pi/4)],1)*1.2
        i=int(round(t*SR)); 
        if i<0 or i>=s.N: return
        k=min(len(x),s.N-i); b[i:i+k]+=x[:k]*g
    def out(s,sends,name,loop=True,pk=.86,drive=1.5):
        Y=np.zeros((s.N,2))
        for k,(g,kind,w) in sends.items():
            if k not in s.b: continue
            x=s.b[k]; x=x/(np.sqrt((x**2).mean())+1e-9)*.1*g; Y+=verb(x,kind,w)[:s.N] if w>0 else x
        if loop: Y[:s.N-s.n]+=Y[s.n:]; Y=Y[:s.n]
        Z=np.concatenate([Y[-SR:],Y]) if loop else Y; Z=Z+hp(Z,2300,1)*1.5-lp(Z,95,1)*.35; Y=Z[SR:] if loop else hp(Z,28,1); m=np.quantile(np.abs(Y),.9995); Y=np.tanh(Y/m*drive)/np.tanh(drive); 
        if not loop: Y=fade(Y,.002,min(2.5,s.d*.2))
        wavfile.write(f'K:/art/data/wav/{name}.wav',SR,(norm(Y,pk)*32767).astype('<i2')); return Y
D=38   # D2
# In-sen on D: D Eb G A C ; brighter answers borrow Bb and F
def hum(r,a=.006): return r.normal(0,a)
def perc(M,b0,bars,bt,dens,seed=1,phase=1):
    r=rng(seed); st=bt/4
    A={0:"O...c.c.O..cc.c.",1:"O..cO.c.c.O.c.cc",2:"O.ccc.O.ccO.c.O.",3:"OccOccOcO.O.cccc"}; S={0:"..s...s...s...s.",1:"..s.s.s...s.s.ss",2:"s.sss.sss.sss.ss",3:"ssssssssssssssss"}
    for b in range(bars):
        t0=(b0+b)*bt*4; fill=(b%4==3); p=A[min(dens+(1 if fill else 0),3)]; q=S[dens]
        for i in range(16):
            if p[i]=='O': M.put('taiko',taiko('o',round(.85+.15*(i==0),2),1+i%3),t0+i*st+hum(r,.003),1.,-.05)
            if p[i]=='c': M.put('taiko',taiko('c',round(.55+.1*(i%3),2),4+i%4),t0+i*st+hum(r,.004),.8,.25*(-1)**i)
            if q[i]=='s': M.put('shime',taiko('s',round(.35+.25*(i%4==2)+.1*(i%2==0),2),8+i%5),t0+i*st+hum(r,.004),.7,-.35)
            if dens>=2 and i in (4,12): M.put('shime',rim(.7,20+i),t0+i*st+hum(r,.003),.8,.45)
        if fill and dens>=1:
            for i in range(6): M.put('taiko',taiko('c',round(.5+.08*i,2),30+i),t0+bt*3+i*bt/6,.9,-.5+.2*i)
def phase1(layer):
    bpm=126; bt=60/bpm; bars=32; M=Mix(bars*4*bt); r=rng(5); st=bt/4
    root=[0,0,0,0,1,1,0,0,-4,-4,-2,-2,0,0,1,0]*2                      # D D D D Eb Eb D D Bb Bb C C D D Eb D
    if layer=='base':
        rif=["0.0c0.7.0.0c1.0.","0.0c0.7.8.7.1.0.","0.0c0.7.0.0c1.0.","c.a.8.7.5.1.0.0."]; mp={'0':0,'1':1,'5':5,'7':7,'8':8,'a':10,'c':12}
        for b in range(bars):
            t0=b*4*bt; ro=root[b%32]; p=rif[b%4]
            for i,ch in enumerate(p):
                if ch!='.': n=D+24+mp[ch]+ro; M.put('sham',pluck(n,.9,.55+.1*(i%4==0),1+(i+b)%5),t0+i*st+hum(r,.005),(.95 if i%4==0 else .68)*r.uniform(.9,1.08),.18)
            for i in (0,6,12) if b%2==0 else (0,3,6,10,12): M.put('bass',bass(D-12+ro if ro>=0 else D-12+ro+12,.42,.95,1),t0+i*st,1.)
            if b%4==0: M.put('low',strings(D+root[b],bt*16-.1,.8,3+b,7,1100,.8,.9,0),t0,.8); M.put('low',strings(D+7+root[b],bt*16-.1,.6,4+b,6,1000,.9,.9,0),t0,.6)
        perc(M,0,8,bt,0,1); perc(M,8,8,bt,1,2); perc(M,16,8,bt,1,3); perc(M,24,8,bt,2,4)
        M.put('kane',kane(.8,1),0,.8,-.4); M.put('kane',kane(.8,2),16*4*bt,.8,.4)
        ph=[(8,74,1.5),(9.5,75,.5),(10,74,1.),(11,69,2.6),(16,69,.5),(16.5,72,.5),(17,74,1.),(18,75,.5),(18.5,74,.5),(19,72,1.),(20,69,3.),(24,67,.5),(24.5,69,1.5),(26,63,1.),(27,62,3.4)]
        notes=[(16*4*bt+a*bt,m,d*bt*.98,.85) for a,m,d in ph]+[(24*4*bt+a*bt,m+(0 if a<24 else 12),d*bt*.98,.95) for a,m,d in ph]
        M.put('shaku',shaku(notes,M.N/SR,3),0,1.,-.15)
        return M.out(dict(taiko=(1.55,'hall',.16),shime=(.55,'hall',.14),sham=(.95,'hall',.16),bass=(.75,'hall',0),low=(.62,'hall',.25),kane=(.22,'hall',.3),shaku=(.85,'lake',.38)),'mus_p1',drive=1.55)
    # intensity layer: ostinato strings, choir, extra drums (same length, sample-locked)
    os_="0070107001705070"; mp={'0':0,'1':1,'5':5,'7':7}
    for b in range(bars):
        t0=b*4*bt; ro=root[b%32]
        for i,ch in enumerate(os_):
            M.put('spic',spic(D+24+mp[ch]+ro,.75+.35*(i%4==0),1+i%4),t0+i*st+hum(r,.003),1.)
            if i%4==0: M.put('spic',spic(D+12+ro,1.,9),t0+i*st,.9)
        if b%4==0: M.put('choir',choir(D+24+root[b],bt*16-.3,.9,2+b,'o',8,.5,.8),t0,.9); M.put('choir',choir(D+31+root[b]+(1 if b%8==4 else 0),bt*16-.3,.7,3+b,'a',8,.7,.8),t0,.7)
        if b%2==1: M.put('brass',strings(D+12+ro,.34,1.,5,8,1900,.02,.16),t0+3*bt,1.); M.put('brass',strings(D+13+ro if b%4==3 else D+12+ro,.5,1.,6,8,2100,.02,.2),t0+3.5*bt,1.)
    perc(M,0,32,bt,2,7)
    return M.out(dict(spic=(1.,'hall',.2),choir=(1.05,'hall',.35),brass=(.7,'hall',.25),taiko=(1.0,'hall',.16),shime=(.5,'hall',.14)),'mus_p1x',drive=1.5)
def phase2(layer):
    bpm=144; bt=60/bpm; bars=32; M=Mix(bars*4*bt); r=rng(6); st=bt/4; root=[0,0,1,1,-2,-2,1,0,3,3,1,1,-4,-4,-1,0]*2; mn=[0,3,7]
    if layer=='base':
        rif=["0c0c1c0c0c0c7c8c","0c0c1c0c3c1c0c1c","cfcfdfcfafaf8f7f","c.a.8a8.7.878.1."]; mp={'0':0,'1':1,'3':3,'7':7,'8':8,'a':10,'c':12,'d':13,'f':15}
        for b in range(bars):
            t0=b*4*bt; ro=root[b]; p=rif[b%4]
            for i,ch in enumerate(p):
                if ch!='.': M.put('sham',pluck(D+24+mp[ch]+ro,.6,.62+.12*(i%4==0),1+(i+b)%5,.7),t0+i*st+hum(r,.004),(1. if i%4==0 else .62)*r.uniform(.92,1.08),.2)
            for i in range(0,16,2): M.put('bass',bass(D-12+(ro if ro>=0 else ro+12),.2,1. if i%4==0 else .75,1),t0+i*st,1.)
            for i in range(16): M.put('spic',spic(D+12+ro+(0,12,0,7,0,12,1,0,0,12,0,7,3,1,0,1)[i],.75+.35*(i%4==0),1+i%4),t0+i*st+hum(r,.003),1.)
            if b%2==0:
                for k,iv in enumerate((0,7,12,13 if b%8==2 else 15)): M.put('high',strings(D+24+ro+iv,bt*8-.1,.8-.1*k,3+b+k,5,2600,.25,.5,11.),t0,.7)
        perc(M,0,8,bt,2,11); perc(M,8,8,bt,2,12); perc(M,16,16,bt,3,13)
        for b in (0,8,16,24): M.put('kane',kane(1.,b+1),b*4*bt,1.,-.3)
        ph=[(0,74,1.5),(1.5,75,.5),(2,81,2),(4,79,.75),(4.75,78 if False else 77,.25),(5,75,1),(6,74,2),(8,72,.5),(8.5,74,.5),(9,75,1),(10,79,1),(11,75,1),(12,74,3.6)]
        notes=[(o*4*bt+a*bt,m,d*bt*.98,.95) for o in (8,12,24,28) for a,m,d in ph]; M.put('shaku',shaku(notes,M.N/SR,4),0,1.,-.1)
        return M.out(dict(taiko=(1.6,'hall',.15),shime=(.6,'hall',.12),sham=(.85,'hall',.14),bass=(.8,'hall',0),spic=(.75,'hall',.18),high=(.6,'hall',.3),kane=(.25,'hall',.3),shaku=(.85,'lake',.32)),'mus_p2',drive=1.7)
    for b in range(0,bars,2):
        t0=b*4*bt; ro=root[b]
        for k,(iv,v) in enumerate(((0,'o'),(7,'a'),(12,'a'),(15 if b%8 else 13,'a'))): M.put('choir',choir(D+24+ro+iv,bt*8-.2,1.-.1*k,2+b+k,v,7,.10,.5),t0,.9)
        for a,iv in ((0,0),(1.5,1),(3,0),(4,3),(5.5,1),(7,-2)): M.put('brass',strings(D+12+ro+iv,.55*bt,1.,5+int(a),8,2300,.015,.2),t0+a*bt,1.); M.put('brass',strings(D+ro+iv+0,.55*bt,1.,6+int(a),8,1500,.015,.2),t0+a*bt,1.)
    perc(M,0,32,bt,3,17)
    return M.out(dict(choir=(1.3,'hall',.35),brass=(.95,'hall',.25),taiko=(.95,'hall',.15),shime=(.45,'hall',.12)),'mus_p2x',drive=1.6)
def title():
    bt=60/54; M=Mix(16*4*bt,8.); r=rng(8); L=M.d
    for k,(b,ns) in enumerate(((0,(38,45,50)),(4,(39,46,51)),(8,(34,41,50)),(12,(38,45,49)))):
        for j,m in enumerate(ns): M.put('pad',strings(m+12*(j>0),bt*16,.7,k*5+j,7,900,3.,3.),b*4*bt,.8); M.put('choir',choir(m+24,bt*16-1,.6,k*7+j,'u',6,3.,3.),b*4*bt,.6)
    ph=[(2,69,3),(5,74,1),(6,75,1.5),(7.5,74,4.4),(14,72,1),(15,69,1),(16,67,5.4),(26,74,1),(27,75,1),(28,79,2),(30,75,1),(31,74,5),(40,69,2),(42,67,1),(43,63,1),(44,62,7),(54,69,1),(55,67,1),(56,69,6)]
    M.put('shaku',shaku([(a*bt,m,d*bt,.8) for a,m,d in ph],M.N/SR,9),0)
    ko=[(0,50),(3,57),(3.5,58),(4,62),(8,51),(11,58),(11.5,62),(12,63),(16,46),(19,57),(19.5,58),(20,62),(24,50),(26,57),(27,61),(28,62),(32,50),(35,62),(35.5,63),(36,69),(40,51),(43,67),(43.5,63),(44,62),(48,46),(52,53),(56,50),(57,57),(58,61),(59,62)]
    for a,m in ko: M.put('koto',pluck(m+12,3.4,.30,3,.10),a*bt+hum(r,.01),.8,.3); 
    for b in range(0,16,2): M.put('drum',taiko('o',.45,2),b*4*bt,.6); M.put('drum',taiko('o',.3,3),b*4*bt+bt*.5,.5)
    for b in (0,8): M.put('bell',kane(.5,3+b),b*4*bt,.5,-.3)
    return M.out(dict(pad=(.9,'hall',.3),choir=(.6,'void',.35),shaku=(1.0,'lake',.45),koto=(.62,'lake',.35),drum=(.55,'lake',.4),bell=(.12,'void',.5)),'mus_title',drive=1.1,pk=.75)
def intro():
    # scored to the cutscene: drone 0s, first look 6s, rises 10s, falls 14s, lands 17.2s (silence), walk 20s, draw cut 27.5s, title 31s
    M=Mix(38.,4.); r=rng(10)
    for m,v in ((26,1.),(33,.7),(38,.6)): M.put('pad',strings(m,16.6,v,m,7,520,4.,.35),0.,1.)
    for m in (62,63): M.put('high',strings(m+12,7.4,.5,m,6,3000,4.5,.2,9.),9.4,.8)
    M.put('shaku',shaku([(2.2,69,1.9,.7),(4.1,74,.7,.8),(4.8,75,2.4,.9),(7.4,74,1.1,.7),(9.6,81,.4,.8),(10.0,79,.4,.8),(10.4,75,2.6,.95),(13.2,74,1.8,.7)],42,11),0)
    for t,v in ((0.4,.6),(6.0,.6),(6.35,.4),(10.0,.7),(10.35,.5),(13.6,.6)): M.put('drum',taiko('o',v,2),t,1.)
    M.put('choir',choir(50,2.6,.9,3,'o',8,2.2,.15),14.2,1.); M.put('choir',choir(57,2.6,.8,4,'a',8,2.2,.15),14.2,.9); M.put('choir',choir(63,2.6,.8,5,'a',8,2.4,.15),14.2,.8)
    bt=60/72
    for k in range(9):
        t=20.2+k*bt; M.put('drum',taiko('o',.7 if k%2==0 else .45,1+k%3),t,1.); M.put('drum',taiko('c',.35,5),t+bt*.75,.7,.3)
    for m,v in ((26,1.),(38,.8),(39,.4)): M.put('pad',strings(m,7.0,v,m+1,7,700,2.5,.15),20.2,1.1)
    for k,m in enumerate((62,63,67,69,74,75,79,81)): M.put('high',strings(m,.5+(27.3-(20.8+k*.8)),.45,m,4,3000,.6,.08,10.),20.8+k*.8,.5)
    for m,v in ((50,'o'),(57,'a'),(62,'a'),(63,'a'),(74,'a')): M.put('choir',choir(m,4.6,1.,m,v,8,.02,1.8),31.0,1.2)
    for m in (26,38,50): M.put('pad',strings(m,4.6,1.2,m+4,8,2200,.02,1.8),31.0,1.4)
    for i in range(3): M.put('drum',taiko('o',1.,1+i),31.0+.004*i,1.6)
    M.put('bell',kane(1.,4),31.,1.); M.put('drum',taiko('o',1.,2),32.7,1.2); M.put('drum',taiko('o',1.,3),33.05,1.2)
    for k in range(14): M.put('drum',taiko('c',round(.4+.04*k,2),1+k%4),34.6+k*.1*(1-.018*k)+0,1.,-.4+.06*k)
    M.put('shaku',shaku([(32.2,86,1.6,1.),(33.8,81,2.4,.9)],42,12),0,.9)
    return M.out(dict(pad=(.9,'hall',.3),high=(.42,'hall',.35),shaku=(.8,'lake',.5),drum=(1.25,'lake',.3),choir=(1.0,'void',.3),bell=(.15,'void',.5)),'mus_intro',loop=False,drive=1.3,pk=.88)
def turn():
    # phase transition: 13 s. devour at 4.2, burst at 6.0, then launches into phase 2
    M=Mix(12.,3.)
    for m,v in ((26,1.),(27,.8),(38,.5)): M.put('pad',strings(m,3.9,v,m,7,600,2.,.12),0.,1.)
    M.put('choir',choir(62,3.6,.7,1,'u',8,3.2,.1),.4,1.); M.put('choir',choir(63,3.6,.7,2,'u',8,3.2,.1),.4,1.)
    for k in range(4): M.put('drum',taiko('o',.4+.1*k,1+k%3),.4+k*1.0,1.); M.put('drum',taiko('o',.3,2),.65+k*1.,.8)
    for m,v in ((38,'o'),(50,'o'),(57,'a'),(63,'a'),(74,'a'),(75,'a')): M.put('choir',choir(m,3.,1.,m,v,8,.02,1.4),6.0,1.5)
    for m in (26,27,38,50): M.put('pad',strings(m,3.,1.3,m+4,8,2600,.01,1.2),6.0,1.6)
    for i in range(3): M.put('drum',taiko('o',1.,1+i),6.0+.004*i,1.8)
    for k in range(20): M.put('drum',taiko('c' if k%4 else 'o',round(.45+.025*k,2),1+k%4),8.6+k*.14*(1-.012*k),1.,-.5+.05*k)
    return M.out(dict(pad=(.9,'hall',.3),drum=(1.3,'lake',.25),choir=(1.1,'void',.3)),'mus_turn',loop=False,drive=1.5,pk=.92)
def ends():
    M=Mix(15.,5.)
    for k,(t,ns) in enumerate(((0.,(38,50,57,62)),(4.,(34,50,58,62)),(8.,(38,50,57,66)))):
        for m in ns: M.put('pad',strings(m,4.2 if k<2 else 6.,.9,m+k,7,1500,.8 if k else .05,1.5),t,1.); M.put('choir',choir(m+12,4. if k<2 else 5.5,.8,m+k,'a',7,.9,1.8),t,.8)
    for i in range(2): M.put('drum',taiko('o',1.,1+i),.004*i,1.6)
    M.put('bell',kane(1.,6),0,1.); M.put('shaku',shaku([(1.,74,1.4,.8),(2.4,75,.5,.8),(2.9,81,2.,.9),(5.,79,1.,.8),(6.,77,1.,.8),(7.,74,5.,.85)],20,14),0)
    M.out(dict(pad=(.8,'hall',.35),choir=(.8,'void',.35),drum=(.8,'lake',.35),bell=(.16,'void',.5),shaku=(.95,'lake',.45)),'mus_victory',loop=False,drive=1.2,pk=.85)
    M=Mix(11.,5.)
    for m,v in ((26,1.),(38,.6),(39,.35)): M.put('pad',strings(m,8.,v,m,7,480,1.5,2.5),.0,1.)
    M.put('shaku',shaku([(1.4,69,1.8,.7),(3.2,67,.9,.65),(4.1,63,.9,.65),(5.,62,4.4,.7)],16,15),0); M.put('choir',choir(50,7.,.7,4,'u',8,2.,2.5),.5,1.); M.put('choir',choir(51,5.,.4,5,'u',8,3.,2.5),1.5,1.)
    M.out(dict(pad=(.8,'hall',.35),shaku=(.8,'void',.45),choir=(.6,'void',.4)),'mus_death',loop=False,drive=1.1,pk=.72)
if __name__=="__main__":
    import time; t0=time.time(); f,*a=sys.argv[1].split(':'); globals()[f](*a); print(sys.argv[1],round(time.time()-t0,1),'s')
