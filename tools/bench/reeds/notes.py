# Finds single steady notes in recordings of anything and measures their overtones. notes.py <freesound folder> <word in title or q> <out.npz>
import sys,os,json,re,numpy as np,subprocess
from multiprocessing import Pool
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from measure import partials
SR=44100
def load(p): return np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',p,'-ac','1','-ar',str(SR),'-f','f32le','-'],capture_output=True).stdout,np.float32).astype(float)
def pitch(x):
    """autocorrelation, normalised: (hz, how periodic)"""
    n=len(x); x=x-x.mean(); F=np.fft.rfft(x*np.hanning(n),2*n); r=np.fft.irfft(np.abs(F)**2)[:n]; w=np.fft.irfft(np.abs(np.fft.rfft(np.hanning(n),2*n))**2)[:n]; r=r/(w+1e-3*w[0]); r/=r[0]+1e-12
    lo,hi=int(SR/2500),int(SR/45); hi=min(hi,n//2); a=r[lo:hi]
    if len(a)<5: return 0,0
    top=a.max(); c=[i for i in range(1,len(a)-1) if a[i]>a[i-1] and a[i]>=a[i+1] and a[i]>.9*top]
    if not c: return 0,0
    i=c[0]; p=a[i-1],a[i],a[i+1]; d=.5*(p[0]-p[2])/(p[0]-2*p[1]+p[2]+1e-12); return SR/(lo+i+d),a[i]
def one(a):
    i,v,p=a; x=load(p); 
    if len(x)<SR*.2: return []
    W=2048;hop=512; fr=[pitch(x[k:k+W]) for k in range(0,len(x)-W,hop)]; f=np.array([a[0] for a in fr]); c=np.array([a[1] for a in fr]); e=np.array([np.sqrt(np.mean(x[k:k+W]**2)) for k in range(0,len(x)-W,hop)]); pk=e.max()
    mid=69+12*np.log2(np.maximum(f,1)/440); out=[]; k=0
    while k<len(f):
        j=k
        while j<len(f) and c[j]>.9 and e[j]>.03*pk and abs(mid[j]-np.median(mid[k:j+1]))<.35: j+=1
        if (j-k)*hop>.11*SR:
            s,t=k*hop+int(.02*SR),j*hop+W//2; t=min(t,s+int(.5*SR)); seg=x[s:t]; g,db=partials(seg,SR,np.median(f[k:j])); noise=0
            out.append((int(i),69+12*np.log2(g/440),20*np.log10(np.sqrt(np.mean(seg**2))/ (pk+1e-9)),(t-s)/SR,s/SR,db))
        k=max(j,k+1)
    return out
if __name__=='__main__':
    fo=sys.argv[1]; d=json.load(open(fo+'/index.json')); rx=re.compile(sys.argv[2],re.I); no=re.compile(sys.argv[4] if len(sys.argv)>4 else '^$',re.I)
    L=[(i,v,fo+'/%s.mp3'%i) for i,v in d.items() if 'lic' in v and 'nc' not in v['lic'] and rx.search(v['title']+' '+v['q']) and not no.search(v['title']+v['user']) and os.path.exists(fo+'/%s.mp3'%i)]
    with Pool(4) as pool: R=pool.map(one,L,2)
    for (i,v,p),r in zip(L,R): print(i,v['user'][:12],v['title'][:36],len(r),'notes:',' '.join('%.1f'%a[1] for a in r[:14]))
    A=[a for r in R for a in r]; np.savez(sys.argv[3],src=[a[0] for a in A],midi=[a[1] for a in A],lev=[a[2] for a in A],dur=[a[3] for a in A],at=[a[4] for a in A],db=np.array([a[5] for a in A])); print(len(A),'notes')
