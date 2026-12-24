import numpy as np, sys
from scipy.io import wavfile
from scipy.signal import stft
from PIL import Image,ImageDraw
S="./scratch/ref/"
def load(p):
    sr,x=wavfile.read(p); x=x.astype(float)/32768 if x.dtype==np.int16 else x.astype(float); return sr,(x.mean(1) if x.ndim>1 else x)
def feat(x,sr):
    i=np.argmax(np.abs(x)); s=x[max(0,i-200):i+int(.25*sr)]; X=np.abs(np.fft.rfft(s*np.hanning(len(s))))**2; f=np.fft.rfftfreq(len(s),1/sr); c=(X*f).sum()/X.sum()
    b=[10*np.log10(X[(f>=a)&(f<b_)].sum()/X.sum()+1e-9) for a,b_ in ((20,200),(200,1000),(1000,3000),(3000,6000),(6000,16000))]
    e=np.sqrt(np.convolve(x**2,np.ones(480)/480,'same')); pk=e.argmax(); dn=np.nonzero(e[pk:]<e[pk]*.1)[0]; return c,b,(dn[0]/sr if len(dn) else -1)
def spec(x,sr,w=330,h=180,dur=1.6):
    x=np.pad(x[:int(dur*sr)],(0,max(0,int(dur*sr)-len(x)))); f,t,Z=stft(x,sr,nperseg=1024,noverlap=768); D=20*np.log10(np.abs(Z)+1e-6); fi=np.geomspace(60,16000,h); ii=np.clip(np.searchsorted(f,fi),0,len(f)-1); D=D[ii][::-1]; D=(D-D.max()+75)/75; im=Image.fromarray((np.clip(D,0,1)*255).astype('u1')).resize((w,h)); return im
names=sys.argv[2:]; W=Image.new('L',(5*334,((len(names)+4)//5)*200)); d=ImageDraw.Draw(W)
for k,n in enumerate(names):
    if n.startswith('ref@'):
        sr,x=load(S+"clip.wav"); t=float(n[4:]); x=x[int(t*sr):int((t+1.6)*sr)]
    else: sr,x=load(f"K:/art/data/wav/{n}.wav")
    c,b,dt=feat(x,sr); print(f"{n:16s} centroid {c:6.0f}  bands<200|1k|3k|6k|16k {' '.join('%6.1f'%v for v in b)}  t20 {dt:.2f}  dur {len(x)/sr:.2f} peak {np.abs(x).max():.2f}")
    W.paste(spec(x,sr,dur=max(1.6,min(len(x)/sr,6)) if not n.startswith('ref') else 1.6),((k%5)*334,(k//5)*200+16)); d.text(((k%5)*334+4,(k//5)*200+2),n,fill=255)
W.save(sys.argv[1])
