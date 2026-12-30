# How held reeds live, start and end: per overtone wander, pitch wander, noise beside the overtones, order of the start. life.py <folder> <out.npz>
import sys,os,re,glob,numpy as np,soundfile as sf
from multiprocessing import Pool
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from measure import N,partials
def track(x,sr,f,k,hop,win):
    """amplitude and phase of overtone k over time (heterodyne)"""
    t=np.arange(len(x)); y=x*np.exp(-2j*np.pi*f*k*t/sr); w=np.hanning(win); w/=w.sum()
    n=(len(x)-win)//hop; return np.array([2*np.dot(w,y[i*hop:i*hop+win]) for i in range(n)])
def one(p):
    m=re.search(r'Acc-ord-([A-G]#?)(\d)-(pp|p|mf|ff)-',p); midi=N[m[1]]+12*(int(m[2])+1); dyn={'pp':0,'p':0,'mf':1,'ff':2}[m[3]]
    x,sr=sf.read(p); f0=440*2**((midi-69)/12); e=np.sqrt(np.convolve(x*x,np.ones(221)/221,'same')); top=np.percentile(e,90); on=np.argmax(e>0.1*top)
    a=on+int(.4*sr); f,db=partials(x[a:a+int(max(.4*sr,16*sr/f0))],sr,f0)
    win=int(max(.012*sr,3.0*sr/f)); hop=int(.004*sr); st=max(0,on-int(.05*sr)); seg=x[st:]; q={}
    ks=[1,2,3,5,8,12]; tr=[]
    for k in ks:
        tr.append(track(seg,sr,f,k,hop,win) if k*f<sr*.45 else None)
    hold=slice(int(.45/.004),int(1.6/.004)); wander=[];fast=[];tim=[]
    for z in tr:
        if z is None or len(z)<int(1.2/.004): wander.append(np.nan);fast.append(np.nan);tim.append([np.nan]*3);continue
        A=20*np.log10(np.abs(z)+1e-9); h=A[hold]; sm=np.convolve(h,np.ones(25)/25,'valid'); wander.append(sm.std()); fast.append((h[12:12+len(sm)]-sm).std())
        ref=np.median(h); i0=[np.argmax(A>ref-v) for v in (20,6,1.5)]; tim.append([(i-int(.05/.004))*4 for i in i0])
    z=tr[0]; ph=np.unwrap(np.angle(z[hold])); fr=np.diff(ph)/(2*np.pi*.004)/f*1731; fr=np.convolve(fr,np.ones(10)/10,'valid'); cents=fr.std() if len(fr) else np.nan
    # pitch at the start against the held one
    pa=np.unwrap(np.angle(z)); g=np.diff(pa)/(2*np.pi*.004)/f*1731; early=[np.median(g[int((.05+t)/.004):int((.05+t+.02)/.004)]) for t in (.03,.06,.1,.2)]
    # noise: power midway between overtones, bands
    n=int(.8*sr); s=x[a:a+n]; w=np.blackman(len(s)); X=np.abs(np.fft.rfft(s*w))**2; hz=np.arange(len(X))*sr/len(s); r=hz/f; mid=np.abs(r-np.round(r))>.3; ref=10*np.log10(X.sum()); nb=[]
    for lo,hi in((200,500),(500,1000),(1000,2000),(2000,4000),(4000,8000),(8000,14000)):
        b=(hz>lo)&(hz<hi)&mid&(r>.5); nb.append(10*np.log10(X[b].mean()*((hz>lo)&(hz<hi)).sum()+1e-20)-ref if b.sum()>5 else np.nan)
    # the end
    E=20*np.log10(e/top+1e-6); last=len(E)-1-np.argmax(E[::-1]>-3); fall=[np.argmax(E[last:]<-v)/sr*1e3 for v in(10,20,30,40)]
    return midi,dyn,wander,fast,tim,cents,early,nb,fall
if __name__=='__main__':
    ps=[p for p in sorted(glob.glob(sys.argv[1]+'/**/*-N-N.wav',recursive=True))]
    with Pool(4) as pool: R=pool.map(one,ps,8)
    col=lambda i:np.array([r[i] for r in R],float); m,dy=col(0),col(1); np.set_printoptions(precision=1,suppress=True,linewidth=200)
    for k in range(28,110,16):
        for y in range(3):
            s=(m>=k)&(m<k+16)&(dy==y)
            if s.sum()<2: continue
            M=lambda i:np.nanmedian(col(i)[s],0)
            print(k,y,s.sum(),'wander',M(2),'fast',M(3),'cents %.1f'%M(5),'early',M(6)); print('     start -20/-6/-1.5dB ms h1,h2,h3,h5,h8,h12:',' '.join('%d/%d/%d'%tuple(v) for v in np.nan_to_num(M(4)))); print('     noise',M(7),'fall10-40 ms',M(8))
