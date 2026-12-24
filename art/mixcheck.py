import sys,numpy as np,scipy.io.wavfile as w,scipy.signal as s
for f in sys.argv[1:]:
    r,x=w.read(f); x=x.astype(float)/(32768 if x.dtype==np.int16 else 1); x=x if x.ndim>1 else x[:,None]; m=x.mean(1)
    rms=lambda a:20*np.log10(np.sqrt((a**2).mean())+1e-9); n=int(r*.4); st=[rms(m[i:i+n]) for i in range(0,len(m)-n,n)]
    P=np.abs(np.fft.rfft(m))**2; q=np.fft.rfftfreq(len(m),1/r); T=P.sum(); b=[(20,120),(120,500),(500,2000),(2000,6000),(6000,16000)]
    print(f.split("/")[-1],f"{len(m)/r:.1f}s peak {20*np.log10(abs(x).max()+1e-9):.1f} dB rms {rms(m):.1f} clip {(abs(x)>=.999).mean()*100:.3f}%  bands "+" ".join(f"{10*np.log10(P[(q>=a)&(q<c)].sum()/T+1e-9):.0f}" for a,c in b)); print("  "+" ".join(f"{v:.0f}" for v in st))
