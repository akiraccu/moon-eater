import sys; from dsp import *
P0=np.array([2500,3100,3650,3850,4250,4900,5100,5800,6900,8300.])
def clang(seed,pitch=1.,ring=1.,bright=1.,body=1.,dur=1.9,chat=1.):
    """two hardened blades meeting: contact noise, chatter, dense inharmonic ring with beating, blade body"""
    r=rng(seed); n=int(dur*SR); y=np.zeros(n); f=P0*pitch*(1+r.normal(0,.028,10)); a=np.array([.8,1.,.95,.7,.85,.7,.6,.55,.34,.30])*r.uniform(.5,1.15,10); a[5:]*=bright; d=ring*np.array([1.5,1.35,1.15,1.05,1.0,.85,.8,.66,.5,.42])*r.uniform(.75,1.25,10)
    hit=modes(n,f,a,d,r,beat=11)
    hit+=modes(n,f*r.uniform(1.31,1.37),a*.35*bright,d*.35,r)                                             # early high shimmer
    hit+=body*modes(n,np.array([310,455,820,1240,1710])*pitch*(1+r.normal(0,.03,5)),[.9,.8,.9,.8,.8],np.array([.12,.14,.17,.22,.30]),r)
    hit+=modes(n,r.uniform(6200,12500,9)*pitch,r.uniform(.10,.30,9)*bright,r.uniform(.25,.7,9)*ring**.5,r,beat=23)
    air=noise(n,r); hit+=bright*(hp(air,5200)*env(n,.0004,.30*ring**.5)*1.25+bp(air,1100,5200)*env(n,.0004,.17)*1.15)+body*bp(air,220,1000)*env(n,.0005,.07)*1.7
    c=noise(n,r); ct=hp(c,3200)*env(n,.0002,.016)*3.2*bright+bp(c,900,3400)*env(n,.0002,.010)*2.2
    scr=bp(noise(n,r),4200*pitch,11000)*(.55+.45*np.sin(TAU*r.uniform(120,210)*np.arange(n)/SR))*ar(n,[(0,0),(.004,1),(.03,.55),(.13,0)])*.95*bright     # edge grinding along edge
    one=hit*np.minimum(np.arange(n)/SR/.0006,1)+ct+scr; y+=one
    for k in range(2): add(y,one,r.uniform(.007,.016)*(k+1),(.42,.2)[k]*chat)                                 # chatter
    t=np.arange(n)/SR; y+=body*2.6*np.sin(TAU*(62*t+(150*pitch-62)*.03*(1-np.exp(-t/.03))))*env(n,.001,.12)
    return y
def fin(x,wet=.16,kind='hall',g=1.6,seed=1,pk=.89): x=norm(sat(norm(x,1.),g),1.); return mono(verb(x,kind,wet,seed))
def deflects():
    for i in range(8):
        r=rng(900+i); x=clang(100+i,pitch=r.uniform(.93,1.10),ring=r.uniform(.95,1.3),bright=1.25,body=1.9,dur=2.0); y=fin(x,.20,g=2.3,seed=i%3+1); save(f'deflect_{i}',y)
    for i in range(4):
        x=clang(200+i,pitch=.80+.04*i,ring=1.6,bright=1.15,body=2.3,dur=2.6); n=len(x); t=T(2.6); x+=2.4*np.sin(TAU*(41*t+3.0*(1-np.exp(-t/.05))))*env(n,.002,.5); x+=lp(noise(n,rng(i)),420)*env(n,.001,.12)*2.2
        save(f'deflect_big_{i}',fin(x,.30,g=2.6,seed=i%3+1))
    for i in range(6):
        x=clang(300+i,pitch=.70+.025*i,ring=.34,bright=.42,body=2.3,dur=1.1,chat=.7); x=lp(x,6200); save(f'block_{i}',fin(x,.12,'room',2.2))
    for i in range(5):                                                                                       # the boss's blade answers lower and cleaner
        x=clang(400+i,pitch=.86+.035*i,ring=1.1,bright=.9,body=1.3,dur=1.9); save(f'bossdeflect_{i}',fin(x,.18,g=2.,seed=2))
    for i in range(5):                                                                                       # lacquered scabbard: wood knock + tube + iron fitting
        r=rng(500+i); n=int(.9*SR); w=modes(n,np.array([205,412,690,1080,1630,2280])*r.uniform(.94,1.06),[1.2,1.1,1,.8,.6,.4],[.13,.12,.09,.07,.05,.035],r); w+=bp(noise(n,r),500,4200)*env(n,.0003,.018)*2.4; y=w+.38*clang(520+i,pitch=1.02,ring=.55,bright=.8,body=.3,dur=.9); t=T(.9); y+=1.4*np.sin(TAU*(70*t+2.*(1-np.exp(-t/.03))))*env(n,.001,.13)
        save(f'saya_{i}',fin(y,.17,g=2.2))
    for i in range(4):                                                                                       # moon echo: a clash heard under water, then arriving
        x=clang(560+i,pitch=1.18+.05*i,ring=2.4,bright=.6,body=.4,dur=2.6); w=verb(hp(x,900),'void',.8,i+1,.35); w=mono(w)[:int(3.2*SR)]; rv=w[::-1][-int(.16*SR):]*np.linspace(0,1,int(.16*SR))**2*.5; save(f'echo_{i}',norm(np.concatenate([w]),1.))
def whoosh(seed,d,f0,f1,q=1.4,sing=.12,air=1.,peak=.55):
    r=rng(seed); n=int(d*SR); u=np.arange(n)/n; sp=np.exp(-((u-peak)/.17)**2)*(1+.0*u); sp=np.where(u<peak,np.exp(-((u-peak)/.20)**2),np.exp(-((u-peak)/.13)**2)); f=f0+(f1-f0)*sp
    x=svf(noise(n,r),f,q)*sp**1.5*2.; x+=svf(noise(n,r),f*2.3,q*1.6)*sp**2.2*.9*air; x+=svf(noise(n,r,1.),f*.33,1.)*sp**1.2*1.0
    fl=1+.35*np.sin(TAU*np.cumsum(38+60*sp)/SR+r.uniform(0,6)); x*=fl; ph=TAU*np.cumsum(f*1.7)/SR; x+=sing*np.sin(ph+1.4*np.sin(ph*.501))*sp**3
    return x*np.minimum(1,(1-u)*14)*np.minimum(1,u*30)
def swings():
    for i in range(6): save(f'swing_{i}',whoosh(600+i,.34+.02*i,420+40*i,2500+260*i,1.5,.10),.8)
    for i in range(6): x=whoosh(620+i,.52+.03*i,210+15*i,1500+130*i,1.2,.12,.8); x=sat(norm(x,1),1.6); save(f'swing_big_{i}',mono(verb(x,'room',.12)),.88)
    for i in range(3): save(f'swing_saya_{i}',whoosh(640+i,.36,170,900+90*i,1.,.0,.35),.8)
    for i in range(4): save(f'dodge_{i}',whoosh(650+i,.30,240,1000+120*i,.9,0,.5,.35)+.35*pad(cloth(660+i,.3),int(.30*SR)),.7)
    for i in range(3): x=whoosh(670+i,1.1,160,3600,1.6,.20,1.2,.62); save(f'wave_{i}',mono(verb(norm(x,1),'hall',.35,i+1)),.86)          # flying crescent
    x=whoosh(680,.95,120,5200,1.3,.16,1.4,.7); save('dash',mono(verb(sat(norm(x,1),2),'hall',.3)),.9)
    for i in range(3): save(f'throw_{i}',whoosh(690+i,.26,900,5200,2.4,.12,1.2,.4),.75)
def cloth(seed,d):
    r=rng(seed); n=int(d*SR); x=bp(noise(n,r),700,7000); g=np.zeros(n)
    for _ in range(int(26*d)+3): add(g,np.hanning(int(r.uniform(.012,.05)*SR)),r.uniform(0,d*.8),r.uniform(.2,1))
    return x*g*np.hanning(n)**.4
def cloths():
    for i in range(5): save(f'cloth_{i}',cloth(700+i,.42),.6)
def drop(r,f=None):
    d=r.uniform(.03,.09); n=int(d*SR); t=np.arange(n)/SR; f=f or r.uniform(500,2600); return np.sin(TAU*(f*t+f*r.uniform(1.5,6)*t*t))*np.exp(-t*r.uniform(35,90))*np.minimum(1,t/.001)
def splash(seed,d,amt,lo=1.):
    r=rng(seed); n=int(d*SR); y=np.zeros(n); b=noise(n,r); y+=svf(b,ar(n,[(0,5200),(.05,2600),(d,700)]),.6)*ar(n,[(0,0),(.006,1),(.06,.45),(d*.5,.10),(d,0)])*1.5*amt; y+=lp(noise(n,r),240)*env(n,.002,.10)*3.*lo; t=np.arange(n)/SR; y+=lo*1.2*np.sin(TAU*(58*t+2.4*(1-np.exp(-t/.025))))*env(n,.002,.16)
    for _ in range(int(60*amt*d)): add(y,drop(r),r.exponential(d*.28)+.01,r.uniform(.05,.30))
    return fade(y,0,min(.3,d*.3))
def water():
    for i in range(8): save(f'step_{i}',splash(720+i,.42,.42+.04*(i%3),.42),.62)
    for i in range(4): save(f'splash_{i}',mono(verb(splash(740+i,1.5,1.3,1.6),'hall',.14)),.88)
    for i in range(4): x=splash(750+i,.9,.8,1.1); save(f'land_{i}',x,.8)
    for i in range(6): r=rng(760+i); x=np.zeros(int(1.4*SR)); add(x,drop(r,900+260*i),.0,1.); add(x,drop(r,1500+200*i),.055,.4); save(f'drip_{i}',mono(verb(x,'lake',.5)),.6)
    # the single ripple: a perfect drop, then the lake answers
    x=np.zeros(int(3*SR)); r=rng(770); add(x,drop(r,720),0,1.); t=T(2.8); 
    for f,a in ((587.3,.30),(880,.22),(1174.7,.14),(1760,.07)): x[:len(t)]+=a*np.sin(TAU*f*t)*np.exp(-t*2.3)*np.minimum(1,t/.004)
    save('ripple',verb(x,'void',.55),.8)
    r=rng(771); n=int(2.4*SR); x=svf(noise(n,r,.6),ar(n,[(0,400),(1.2,900),(2.1,250)]),.8)*ar(n,[(0,0),(.5,.5),(1.6,1),(2.4,0)]); 
    for k in range(120): add(x,drop(r,r.uniform(160,600)),r.uniform(.2,2.1),r.uniform(.05,.3))
    save('sink',mono(verb(x,'lake',.4)),.8)
    n=int(2.6*SR); t=T(2.6); x=splash(772,2.6,2.2,2.4)+2.2*np.sin(TAU*(38*t+4.6*(1-np.exp(-t/.06))))*env(n,.002,.9); save('erupt',excite(mono(verb(sat(norm(x,1),2.2),'hall',.22)),0.4),.95)
def flesh():
    for i in range(6):
        r=rng(800+i); n=int(.6*SR); t=T(.6); x=2.2*np.sin(TAU*(64*t+2.6*(1-np.exp(-t/.02))))*env(n,.001,.13); x+=bp(noise(n,r),300,1500)*env(n,.001,.05)*2.4; x+=hp(noise(n,r),3500)*env(n,.0004,.03)*1.3
        wet=svf(noise(n,r),900+700*np.abs(np.sin(TAU*r.uniform(5,9)*t+r.uniform(0,3))),4.)*ar(n,[(0,0),(.03,1),(.16,.3),(.34,0)])*2.; g=np.zeros(n); [add(g,np.hanning(int(.012*SR)),r.uniform(.02,.26),r.uniform(.3,1)) for _ in range(16)]; x+=wet*(.4+g); save(f'flesh_{i}',fin(x,.07,'room',2.))
    for i in range(3):                                                                                       # armour hit: plates + flesh
        r=rng(820+i); n=int(.8*SR); x=.45*clang(830+i,.62,.22,.5,1.4,.8)+2.*modes(n,np.array([140,233,390,610])*r.uniform(.95,1.05),[1.4,1,.8,.5],[.16,.12,.08,.06],r); x+=bp(noise(n,r),200,2600)*env(n,.0006,.045)*3.; 
        for k in range(9): add(x,modes(int(.05*SR),r.uniform(1500,4200,3),[.3,.2,.2],[.04,.03,.03],r),r.uniform(.01,.16),r.uniform(.2,.7))
        save(f'armor_{i}',fin(x,.12,'room',2.2))
def boom(seed,d,f0=48,f1=150,noisy=1.):
    r=rng(seed); n=int(d*SR); t=T(d); x=np.sin(TAU*(f0*t+(f1-f0)*.035*(1-np.exp(-t/.035))))*np.exp(-t*3.2/d*1.6)*np.minimum(1,t/.001)*1.6; x+=.7*np.sin(TAU*f0*.5*t)*np.exp(-t*2.2/d); x+=lp(noise(n,r,1.),260)*np.exp(-t*7/d)*noisy; x+=bp(noise(n,r),200,2400)*env(n,.0006,.05)*1.5*noisy; return fade(x,0,min(.6,d*.35))
def big():
    # posture break: a glass bell cracking, then everything drops out
    r=rng(840); n=int(3.2*SR); x=clang(841,1.42,2.2,1.2,1.0,3.2); g=np.zeros(n)
    for k in range(70): f=r.uniform(2600,9500); add(g,modes(int(.25*SR),[f,f*1.47,f*2.09],[.5,.3,.2],[r.uniform(.05,.22)]*3,r),r.exponential(.10)+.004,r.uniform(.1,.6)*np.exp(-k/70))
    x=x*.8+hp(g,1800)*1.6+pad(boom(842,2.,42,190),n)*1.7; save('posture_break',excite(verb(sat(norm(x,1),2.4),'hall',.32),0.5),.96)
    x=clang(843,.7,.9,.6,2.2,2.2)+pad(boom(844,1.6,50,130),int(2.2*SR))*1.2; save('guard_break',fin(x,.2,g=2.4),.93)
    # perilous: low taiko, dissonant bowed-bell cluster that swells and is cut
    n=int(1.9*SR); t=T(1.9); r=rng(850); x=np.zeros(n); e=ar(n,[(0,0),(.012,1),(.10,.55),(.42,.85),(.75,.35),(1.9,0)])
    for f,a in ((466.2,.8),(493.9,.8),(698.5,.6),(739.99,.7),(1108.7,.45),(1174.7,.4),(1864.7,.5),(1975.5,.45),(2793.8,.34),(2960,.3),(4186,.2),(5587,.12)): x+=a*np.sin(TAU*f*t*(1+0*t)+2.2*np.sin(TAU*f*1.414*t)*np.exp(-t*3.2)+r.uniform(0,6))
    x=x*e*.5+svf(noise(n,r),ar(n,[(0,7000),(.2,2600),(.7,900),(1.9,500)]),1.2)*ar(n,[(0,.9),(.05,.5),(.5,.18),(1.2,0)])*2.6+.55*pad(clang(852,.66,1.5,.8,.6,1.8),n)+pad(boom(851,1.6,44,170),n)*1.5; save('peril',excite(verb(sat(norm(x,1),2.),'hall',.30),0.3),.95)
    n=int(.9*SR); t=T(.9); x=sum(a*np.sin(TAU*f*t)*np.exp(-t*d) for f,a,d in ((3520,.7,6),(5274,.5,7),(7040,.3,9),(8372,.22,11),(2637,.3,5)))*np.minimum(1,t/.0015); save('glint',verb(x,'hall',.45),.7)
    for i in range(3): x=pad(boom(860+i,1.9,40+3*i,170,1.4),int(2.4*SR))*1.3+pad(splash(865+i,1.6,1.5,1.4),int(2.4*SR))*.7; r=rng(868+i); [add(x,modes(int(.05*SR),r.uniform(200,900,2),[.5,.4],[.04,.03],r),r.exponential(.2)+.02,r.uniform(.1,.5)) for _ in range(24)]; save(f'slam_{i}',excite(mono(verb(sat(norm(x,1),2.6),'hall',.2)),0.45),.96)
    n=int(3.4*SR); x=pad(boom(870,3.2,31,150,1.6),n)*1.8+pad(splash(871,2.6,2.,2.),n)*.6+.5*np.pad(clang(872,.36,3.,.35,1.,3.),(0,n))[:n]; save('shockwave',excite(verb(sat(norm(x,1),2.6),'lake',.3),0.6),.97)
    # gather: energy inhaled
    n=int(1.3*SR); r=rng(873); u=np.arange(n)/n; x=svf(noise(n,r),300+5200*u**2.4,2.)*u**2*1.6; ph=TAU*np.cumsum(110+660*u**2)/SR; x+=.35*u**1.5*(np.sin(ph)+.5*np.sin(ph*1.498)+.3*np.sin(ph*2.01)); x*=np.minimum(1,(1-u)*30); save('gather',mono(verb(x,'hall',.3)),.8)
    # sheathe: long steel hiss, habaki click
    n=int(1.0*SR); r=rng(874); u=np.arange(n)/SR; x=svf(noise(n,r),ar(n,[(0,3400),(.36,6400),(.4,5000),(1,4000)]),3.)*ar(n,[(0,0),(.05,.45),(.30,.8),(.37,0),(1,0)])*1.4; add(x,clang(875,1.25,.35,.9,.9,.6),.375,.55); add(x,modes(int(.1*SR),[520,1180,2140],[1,.8,.5],[.05,.04,.03],r),.372,1.2); save('sheathe',mono(verb(x,'hall',.22)),.8)
    x=np.zeros(int(1.6*SR)); u=T(.42); n=len(u); add(x,svf(noise(n,r),ar(n,[(0,4200),(.42,8200)]),3.)*ar(n,[(0,0),(.04,.5),(.3,1),(.42,0)]),0,1.2); add(x,clang(876,1.3,1.6,.7,.1,1.3)*np.minimum(1,T(1.3)/.03),.18,.42); save('draw',mono(verb(x,'hall',.3)),.8)
    # deathblow stab / rip
    n=int(1.6*SR); t=T(1.6); r=rng(880); x=pad(boom(881,1.3,46,210,1.3),n)*1.9; add(x,clang(882,.9,.5,.9,.6,.9),.0,.5); sq=svf(noise(n,r),ar(n,[(0,2600),(.08,700),(.3,1300),(.5,500),(1.6,300)]),3.2)*ar(n,[(0,0),(.015,1.),(.12,.35),(.24,.7),(.5,.12),(1.,0),(1.6,0)])*2.4; x+=sq; save('db_stab',excite(verb(sat(norm(x,1),2.6),'hall',.2),0.6),.97)
    n=int(2.4*SR); t=T(2.4); x=svf(noise(n,r),ar(n,[(0,1200),(.10,4600),(.4,1500),(2.4,400)]),1.4)*ar(n,[(0,0),(.05,1),(.14,.75),(.5,.2),(1.5,0),(2.4,0)])*2.; tear=noise(n,r)*(r.random(n)<.012); x+=bp(tear,500,5000)*ar(n,[(0,0),(.03,1),(.22,0),(2.4,0)])*9; add(x,boom(883,1.8,40,160,1.),.05,1.6)
    for k in range(90): add(x,drop(r,r.uniform(300,1500)),.12+r.exponential(.35),r.uniform(.05,.3))
    add(x,clang(884,1.12,1.4,.8,.2,1.6),.03,.35); save('db_rip',excite(verb(sat(norm(x,1),2.2),'hall',.28),0.35),.97)
def cues():
    # death, resurrection, UI and world one-shots (stereo)
    n=int(6*SR); t=T(6); r=rng(890); gong=modes(n,np.array([58,87.5,116,151,207,263,331,418,561,733])*1.,[1.6,1,.9,.8,.7,.55,.45,.4,.3,.2],np.array([6,5,4.6,4,3.4,3,2.6,2.2,1.6,1.2])*1.1,r,beat=1.4)*np.minimum(1,t/.012); gong+=pad(boom(891,2.5,36,120,.6),n)*1.2; x=gong; hb=np.zeros(n)
    for k,(tt,a) in enumerate(((.9,1.),(1.18,.7),(2.2,.8),(2.48,.55),(3.8,.5),(4.1,.35))): add(hb,boom(892+k,.35,44,80,.1),tt,a)
    save('death',excite(verb(x+hb*.9,'void',.35),0.7),.93)
    n=int(4.6*SR); t=T(4.6); x=np.zeros((n,2)); scale=[293.7,311.1,392,440,466.2,587.3,622.3,784,880,932.3,1174.7,1244.5,1568,1760]; r=rng(895)
    swell=ar(n,[(0,0),(1.15,1),(1.22,.35),(2.4,.5),(4.6,0)])
    for f in (146.8,220,293.7,440,587.3): 
        for c in range(2): x[:,c]+=.16*swell*np.sin(TAU*f*t*(1+.0009*(c*2-1))+.6*np.sin(TAU*5*t)*.2)
    w=svf(noise(n,r),ar(n,[(0,300),(1.15,6500),(1.3,1500),(4.6,500)]),1.1)*ar(n,[(0,0),(1.12,1.),(1.2,.25),(3,.08),(4.6,0)]); x+=w[:,None]*.7; b=pad(boom(896,2.,40,170,.7),n-int(1.15*SR)); x[int(1.15*SR):]+=b[:,None]*.45
    for k in range(34): f=scale[int(r.integers(4,14))]; g=modes(int(1.6*SR),[f,f*2.76,f*5.4],[.5,.2,.08],[1.5,.7,.3],r)*np.minimum(1,T(1.6)/.002); p=r.random(); s=int((1.15+r.exponential(.7))*SR); m=min(len(g),n-s); 
    
    for k in range(40):
        f=scale[int(r.integers(3,14))]; g=modes(int(1.5*SR),[f,f*2.76,f*5.4],[.5,.2,.08],[1.5,.7,.3],r); s=int(min(1.15+r.exponential(.7),3.6)*SR); m=min(len(g),n-s); p=r.random(); a=r.uniform(.1,.34); x[s:s+m,0]+=g[:m]*a*(1-p); x[s:s+m,1]+=g[:m]*a*p
    save('resurrect',excite(verb(x,'void',.35),0.5),.93)
    def wood(f,d=.09,s=1): r=rng(s); n=int(.5*SR); return modes(n,np.array([1,2.42,3.9,5.1])*f,[1,.55,.3,.18],[d,d*.6,d*.4,d*.3],r)+hp(noise(n,r),2500)*env(n,.0002,.006)*.8
    def brush(s,d,f): r=rng(s); n=int(d*SR); return svf(noise(n,r),ar(n,[(0,f*.6),(d*.4,f),(d,f*.5)]),1.1)*np.hanning(n)**1.3*(.7+.3*np.sin(TAU*37*np.arange(n)/SR+noise(n,r)*.2))
    x=np.zeros(int(.35*SR)); add(x,brush(1,.16,3800),0,.7); add(x,wood(980,.03),.0,.22); save('ui_move',verb(x,'plate',.10),.42)
    x=np.zeros(int(1.2*SR)); add(x,wood(620,.10),0,1.); add(x,wood(930,.08,2),.055,.5); add(x,brush(2,.5,2600),.0,.5); add(x,modes(int(1.*SR),[587.3,1174.7,1762],[.3,.16,.08],[1.1,.8,.5],rng(3)),.0,.5); save('ui_ok',verb(x,'hall',.16),.62)
    x=np.zeros(int(.7*SR)); add(x,wood(410,.09),0,1.); add(x,brush(4,.28,1500),0,.5); save('ui_back',verb(x,'hall',.12),.55)
    x=np.zeros(int(1.0*SR)); add(x,brush(5,.55,3200),0,1.); add(x,wood(300,.12,7),.02,.5); save('ui_open',verb(x,'hall',.14),.55)
    x=np.zeros(int(.6*SR)); add(x,wood(170,.10),0,1.); add(x,wood(178,.10,9),.05,.6); save('ui_no',x,.5)
    # gourd: cork, three swallows, warmth
    x=np.zeros(int(1.9*SR)); r=rng(900); n=int(.09*SR); t=np.arange(n)/SR; add(x,np.sin(TAU*(340*t+3800*t*t))*np.exp(-t*45),.05,1.); add(x,bp(noise(n,r),600,3500)*env(n,.0005,.01),.05,.8)
    for k in range(3): n=int(.16*SR); t=np.arange(n)/SR; add(x,(np.sin(TAU*(190*t+r.uniform(900,1300)*t*t))*np.hanning(n)*.7+lp(noise(n,r),500)*np.hanning(n)*.4),.42+.24*k,.9)
    save('gourd',mono(verb(x,'room',.12)),.6)
    n=int(2.2*SR); t=T(2.2); x=np.zeros((n,2)); 
    for k,f in enumerate((440,587.3,659.3,880,1174.7,1318.5)): a=.2*np.exp(-t*1.7)*np.minimum(1,np.maximum(t-.05*k,0)/.12); x+=np.stack([a*np.sin(TAU*f*t),a*np.sin(TAU*f*1.002*t+1)],1)
    save('heal',verb(x,'hall',.4),.55)
    # torii cut: a breath of nothing, crack, stone-heavy timber sliding, collapse in water
    n=int(6.5*SR); r=rng(905); x=np.zeros(n); add(x,clang(906,1.5,2.4,1.,.1,2.2),0,.5)
    for k in range(18): add(x,modes(int(.12*SR),r.uniform(180,1400,4),[1,.7,.5,.3],[.08,.06,.05,.03],r)+bp(noise(int(.12*SR),r),300,4000)*env(int(.12*SR),.0004,.02),.55+r.exponential(.25),r.uniform(.2,.9))
    m=int(1.9*SR); g=svf(noise(m,r,1.),ar(m,[(0,160),(1.9,420)]),1.)*(.6+.4*(noise(m,r)>0)); g*=ar(m,[(0,0),(.3,.6),(1.6,1),(1.9,0)]); add(x,lp(g,900),.7,2.); add(x,boom(907,2.6,34,160,2.),2.45,2.4); add(x,splash(908,2.8,2.4,2.4),2.5,1.5); add(x,boom(909,1.8,42,130,1.5),3.05,1.3); save('torii_fall',excite(verb(sat(norm(x,1),2.4),'lake',.3),0.4),.97)
    for i in range(3): r=rng(910+i); n=int(.7*SR); x=svf(noise(n,r),ar(n,[(0,1800),(.1,700),(.7,200)]),1.)*ar(n,[(0,0),(.02,1),(.12,.35),(.6,0)]); [add(x,modes(int(.03*SR),[r.uniform(1500,3500)],[.4],[.02],r),r.exponential(.08),.3) for _ in range(6)]; save(f'lantern_{i}',mono(verb(x,'lake',.35)),.5)
    # the moon is eaten: reversed choir-like swell collapsing into a sub drop
    n=int(4.2*SR); t=T(4.2); r=rng(915); x=np.zeros((n,2)); e=ar(n,[(0,0),(1.5,1.),(1.56,0),(4.2,0)])
    for f in (146.8,155.6,220,233.1,293.7,311.1,440,466.2): 
        for c in range(2): x[:,c]+=.13*e*np.sin(TAU*f*t*(1+r.normal(0,.0015))+1.2*np.sin(TAU*r.uniform(4,6)*t))
    s=int(1.56*SR); m=n-s; tt=np.arange(m)/SR; sub=np.sin(TAU*np.cumsum(26+95*np.exp(-tt*1.5))/SR)*np.exp(-tt*1.1)*1.6+pad(boom(916,2.4,30,190,1.8),m); x[s:]+=sub[:,None]*1.1; save('moon_eat',excite(verb(sat(norm(x,1),2.),'void',.3),0.9),.97)
    n=int(3.6*SR); x=pad(boom(917,3.4,28,240,2.),n)*1.8; x+=.7*np.pad(clang(918,.30,3.2,.4,1.,3.4),(0,n))[:n]; x+=svf(noise(n,rng(919)),ar(n,[(0,5000),(.4,1500),(3.6,200)]),.8)*ar(n,[(0,0),(.01,1),(.3,.4),(2.6,0),(3.6,0)])*1.3; save('burst',excite(verb(sat(norm(x,1),2.6),'void',.28),0.6),.98)
    # breath for exertion / boss presence
    for i in range(4): r=rng(930+i); n=int(.42*SR); t=T(.42); b=noise(n,r); x=sum(bp(b,f*.88,f*1.12)*a for f,a in ((620+30*i,1.),(1150+60*i,.8),(2600,.4),(3500,.25)))*ar(n,[(0,0),(.03,1),(.12,.7),(.42,0)]); save(f'breath_{i}',mono(verb(x,'room',.1)),.45)
    r=rng(940); n=int(3.*SR); t=T(3.); f0=52+3*np.sin(TAU*.9*t); ph=np.cumsum(f0)/SR; src=2*(ph%1)-1; src=src*(1+.5*np.sin(TAU*np.cumsum(f0*.5)/SR))+.5*noise(n,r); x=sum(bp(src,f*.86,f*1.14)*a for f,a in ((430,1.),(860,.7),(2300,.25),(3100,.15)))*ar(n,[(0,0),(.5,.6),(1.2,1),(3,0)]); save('growl',verb(sat(norm(x,1),2.5),'void',.35),.8)
def amb():
    n=int(32*SR); r=rng(950); X=np.zeros((n+int(4*SR),2)); m=len(X); t=np.arange(m)/SR
    for c in range(2):
        g=.55+.25*np.sin(TAU*t/16+c)+.2*np.sin(TAU*t/10.6667+2*c); X[:,c]+=svf(noise(m,r,1.2),260+190*g,.9)*g*.55; X[:,c]+=bp(noise(m,r,.5),900,4200)*g**2*.035
    for k in range(95): d=drop(r,r.uniform(300,1300)); s=r.uniform(0,32); p=r.random(); [add(X[:,c],d,s,r.uniform(.01,.06)*(p if c else 1-p)) for c in range(2)]
    for k in range(9):                                                                                        # bell crickets, far away
        s=1.2+3.4*k+r.uniform(0,.8); q=int(1.5*SR); tt=np.arange(q)/SR; f=4150+r.uniform(-60,60); y=np.sin(TAU*f*tt)*(.5+.5*np.sin(TAU*31*tt))**2*np.hanning(q); p=r.random(); [add(X[:,c],y,s,.016*(p if c else 1-p)) for c in range(2)]
    def loop(X): X=X.copy(); k=m-n; w=np.linspace(0,1,k)[:,None]; X[:k]=X[:k]*np.sqrt(w)+X[n:]*np.sqrt(1-w); return X[:n]
    Y=loop(X); wavfile.write('K:/art/data/wav/amb_lake.wav',SR,(norm(Y,.6)*32767).astype('<i2'))
    X=np.zeros((m,2)); r=rng(951)
    for c in range(2): g=.6+.3*np.sin(TAU*t/8+c)+.1*np.sin(TAU*t/5.333); X[:,c]+=svf(noise(m,r,1.4),190+240*g,1.1)*g*.7; X[:,c]+=svf(noise(m,r,.8),700+600*g,3.)*g**2*.10; X[:,c]+=.10*np.sin(TAU*36.7*t+c)*(.7+.3*np.sin(TAU*t/4))
    Y=loop(X); wavfile.write('K:/art/data/wav/amb_eclipse.wav',SR,(norm(Y,.6)*32767).astype('<i2'))
if __name__=="__main__":
    import time; t0=time.time()
    for f in sys.argv[1:]: globals()[f]()
    print(sys.argv[1:],round(time.time()-t0,1),'s')
