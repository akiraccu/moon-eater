import numpy as np
from scipy.signal import lfilter,butter,sosfilt,sosfiltfilt,fftconvolve,resample_poly
from scipy.io import wavfile
SR=48000; TAU=2*np.pi
def rng(s): return np.random.default_rng(s)
def T(d): return np.arange(int(d*SR))/SR
def pad(x,n): return x[:n] if len(x)>=n else np.concatenate([x,np.zeros((n-len(x),)+x.shape[1:])])
def add(buf,x,t,g=1.):
    i=int(t*SR); 
    if i>=len(buf): return buf
    if i<0: x=x[-i:]; i=0
    n=min(len(x),len(buf)-i); buf[i:i+n]+=x[:n]*g; return buf
def bp(x,lo,hi,o=2): return sosfilt(butter(o,[max(lo,10),min(hi,SR*.49)],'band',fs=SR,output='sos'),x,axis=0)
def lp(x,f,o=2): return sosfilt(butter(o,min(f,SR*.49),'low',fs=SR,output='sos'),x,axis=0)
def hp(x,f,o=2): return sosfilt(butter(o,f,'high',fs=SR,output='sos'),x,axis=0)
def env(n,a,d,curve=5.):
    t=np.arange(n)/SR; e=np.exp(-t*curve/max(d,1e-4)); at=np.clip(t/max(a,1e-5),0,1); return e*np.sin(at*np.pi/2)**1
def ar(n,pts):
    t=np.arange(n)/SR; return np.interp(t,[p[0] for p in pts],[p[1] for p in pts])
def sat(x,g=1.): return np.tanh(x*g)/np.tanh(g)
def norm(x,pk=.9): m=np.abs(x).max(); return x*(pk/m) if m>0 else x
def noise(n,r,color=0):
    x=r.standard_normal(n)
    if color:
        X=np.fft.rfft(x); f=np.fft.rfftfreq(n,1/SR); X*=np.maximum(f,20)**(-color/2.); x=np.fft.irfft(X,n); x/=x.std()+1e-9
    return x
def svf(x,f,q,mode='bp'):
    """time-varying filter: overlap-add spectral shaping, cheap and click free"""
    N=1024;H=N//4; w=np.hanning(N+1)[:-1]; n=len(x); y=np.zeros(n+N); fr=np.fft.rfftfreq(N,1/SR); xp=np.concatenate([np.zeros(N//2),x,np.zeros(N)]); f=np.broadcast_to(f,n) if np.ndim(f)==0 else f; q=np.broadcast_to(q,n)
    out=np.zeros(len(xp)+N)
    st=np.arange(0,n+N//2,H); idx=np.minimum(st,n-1); F=np.stack([xp[s:s+N] if s+N<=len(xp) else pad(xp[s:],N) for s in st])*w; S=np.fft.rfft(F,axis=1); fc=f[idx][:,None]; Q=q[idx][:,None]
    if mode=='bp': G=1/np.sqrt(1+(Q*(fr/fc-fc/np.maximum(fr,1)))**2)
    elif mode=='lp': G=1/np.sqrt(1+(fr/fc)**(2*Q))
    else: G=1/np.sqrt(1+(fc/np.maximum(fr,1))**(2*Q))
    R=np.fft.irfft(S*G,axis=1)*w
    for k,s in enumerate(st): out[s:s+N]+=R[k]
    return out[N//2:N//2+n]/1.5
_ir={}
def ir(kind,seed=1):
    if (kind,seed) in _ir: return _ir[(kind,seed)]
    r=rng(seed*77+len(kind)); d,pre,damp,er={'room':(.5,.004,5200,1.),'hall':(2.6,.018,3800,.6),'lake':(3.4,.035,3000,.5),'plate':(1.1,.002,8000,.3),'void':(6.0,.05,2200,.2)}[kind]
    n=int((d*1.1+pre)*SR); t=np.arange(n)/SR; o=np.zeros((n,2))
    for c in range(2):
        x=r.standard_normal(n); hi=x*np.exp(-6.9*t/(d*.38)); mid=x*np.exp(-6.9*t/d); lo=x*np.exp(-6.9*t/(d*1.15)); y=hp(hi,damp)+bp(mid,350,damp)+lp(lo,350)*.75; y[:int(pre*SR)]=0
        for k in range(9): j=int((pre+.003+r.random()*.055)*SR); y[j]+=er*r.choice([-1,1])*(7-.6*k)*r.uniform(.5,1)
        o[:,c]=y
    o/=np.sqrt((o**2).sum(0)).mean(); _ir[(kind,seed)]=o; return o
def verb(x,kind='hall',wet=.25,seed=1,dry=1.):
    """mono/stereo in -> stereo out with tail"""
    if x.ndim==1: x=np.stack([x,x],1)
    h=ir(kind,seed); w=np.stack([fftconvolve(x[:,c],h[:,c]) for c in range(2)],1); y=w*wet; y[:len(x)]+=x*dry; return y
def mono(x): return x.mean(1) if x.ndim==2 else x
def fade(x,i=.001,o=.02):
    x=x.copy(); a,b=int(i*SR),int(o*SR); s=(slice(None),)+(None,)*(x.ndim-1)
    if a: x[:a]*=np.linspace(0,1,a)[s]
    if b: x[-b:]*=np.linspace(1,0,b)[s]**2
    return x
def excite(x,k=1.,hi=1100):
    def f(m): l=lp(m,240,3); l=l/(np.abs(l).max()+1e-9); return bp(np.tanh(l*7)*np.abs(l)**.5,260,hi,2)
    y=np.stack([f(x[:,c]) for c in range(2)],1) if x.ndim==2 else f(x); return x+y*k*np.abs(x).max()
def trim(x,th=.0012):
    e=np.abs(x) if x.ndim==1 else np.abs(x).max(1); i=np.nonzero(e>th*e.max())[0]; return x[:i[-1]+1] if len(i) else x
def save(name,x,pk=.89,d='K:/art/data/wav/'):
    x=fade(trim(x)); x=norm(x,pk); wavfile.write(d+name+'.wav',SR,(np.clip(x,-1,1)*32767).astype('<i2')); return x
# ---- modal bank ------------------------------------------------------------------------------------
def modes(n,fs,am,dec,r,beat=0.,ph=True):
    t=np.arange(n)/SR; y=np.zeros(n)
    for f,a,d in zip(fs,am,dec):
        p=r.uniform(0,TAU) if ph else 0; e=np.exp(-6.9*t/d); y+=a*e*np.sin(TAU*f*t+p)
        if beat: y+=a*.7*e*np.sin(TAU*(f+r.uniform(.4,1)*beat)*t+p+r.uniform(-1,1))
    return y
