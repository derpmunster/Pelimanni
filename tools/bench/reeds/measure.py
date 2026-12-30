# What recorded reeds do: overtones, noise, starts, pitch and beats of every note of a folder. measure.py <folder> <out.npz>
import sys,os,re,glob,numpy as np,soundfile as sf
from multiprocessing import Pool
N={'C':0,'C#':1,'D':2,'D#':3,'E':4,'F':5,'F#':6,'G':7,'G#':8,'A':9,'A#':10,'B':11}
H=120
def partials(x,sr,f0,h=H):
    """Levels of the overtones (dB) and the exact pitch, by a window over a steady stretch."""
    n=len(x); w=np.blackman(n); X=np.abs(np.fft.rfft(x*w,4*n)); hz=sr/(4*n)
    # pitch: the comb that gathers most
    best=(-1,f0)
    for c in np.linspace(-60,60,241):
        f=f0*2**(c/1200); k=np.round(np.arange(1,9)*f/hz).astype(int); k=k[k<len(X)]; v=np.sum(np.log(X[k]+1e-9))
        if v>best[0] or best[0]==-1: best=(v,f)
    f=best[1]; out=np.full(h,-120.)
    for i in range(1,h+1):
        c=i*f/hz
        if c>len(X)*0.97: break
        r=max(3,int(0.004*c),int(4*2.2)); a=X[max(0,int(c)-r):int(c)+r+1]; out[i-1]=20*np.log10(a.max()/(w.sum()/2)+1e-9)
    return f,out
def one(p):
    m=re.search(r'Acc-ord-([A-G]#?)(\d)-(pp|p|mf|ff)-',p); midi=N[m[1]]+12*(int(m[2])+1); dyn=m[3]
    x,sr=sf.read(p); x=x if x.ndim==1 else x.mean(1)
    f0=440*2**((midi-69)/12); e=np.sqrt(np.convolve(x*x,np.ones(441)/441,'same')); top=np.percentile(e,90)
    on=np.argmax(e>0.1*top); hi=np.argmax(e>0.9*top)
    L=int(max(0.35*sr,14*sr/f0)); mid=on+int(0.35*sr)
    if mid+L>len(x): mid=max(0,len(x)-L-int(.3*sr))
    seg=x[mid:mid+L]; f,db=partials(seg,sr,f0)
    env=e[on+int(.3*sr):on+int(1.8*sr)]
    return midi,{'pp':0,'p':0,'mf':1,'ff':2}[dyn],1200*np.log2(f/f0),20*np.log10(np.sqrt(np.mean(seg**2))+1e-9),(hi-on)/sr,20*np.log10((np.percentile(env,95)+1e-9)/(np.percentile(env,5)+1e-9)) if len(env) else 0,db
if __name__=='__main__':
    ps=sorted(glob.glob(sys.argv[1]+'/**/*.wav',recursive=True))
    with Pool(4) as pool: r=pool.map(one,ps,8)
    np.savez(sys.argv[2],midi=[a[0] for a in r],dyn=[a[1] for a in r],cents=[a[2] for a in r],rms=[a[3] for a in r],rise=[a[4] for a in r],beat=[a[5] for a in r],db=np.array([a[6] for a in r]))
