# Can a program tell held notes of two accordions (or harmonicas) apart? tell.py <name=folder-or-.f32> <name=...> ...
# Balanced per cent put to the right one, always on recordings it has not met: 50 is a guess. What two recorded players give is what is to be reached.
# A folder of recordings: every steady stretch of a single note is taken. A .f32 file: notes of 2 s one after the other, one channel, 48 kHz (ren.cpp).
# The microphone and the room are not judged: each side's average color over frequency (a smooth curve) is taken out first.
import os,sys
for v in ("OMP_NUM_THREADS","OPENBLAS_NUM_THREADS"): os.environ.setdefault(v,"1")
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import glob,json,re,warnings,numpy as np
from multiprocessing import Pool
from notes import load,pitch
warnings.filterwarnings("ignore"); SR=44100; K=16
def tracks(x,f):
    """amplitudes of the first overtones and the pitch, every 5 ms; noise between them"""
    win=int(max(.03*SR,5*SR/f)); hop=int(.005*SR); w=np.hanning(win); w/=w.sum(); n=(len(x)-win)//hop; ks=[k for k in range(1,K+1) if k*f<9000]; t=np.arange(len(x)); fr=np.lib.stride_tricks.sliding_window_view(x,win)[::hop][:n]; tt=t[:n*hop:hop]
    Z=np.stack([2*(fr@(w*np.exp(-2j*np.pi*f*k*np.arange(win)/SR)))*np.exp(-2j*np.pi*f*k*tt/SR) for k in ks]); return Z,ks
def split(y,dt=.005):
    n=len(y); u=np.arange(n)-(n-1)/2; y=y-y.mean(); tr=(y*u).sum()/(u**2).sum(); y=y-tr*u; P=np.abs(np.fft.rfft(y*np.hanning(n)*1.63))**2*2/n**2; q=np.fft.rfftfreq(n,dt); return [np.sqrt(P[(q>=a)&(q<b)].sum()) for a,b in((0,2.5),(2.5,9),(9,40))]
def held(x,f):
    Z,ks=tracks(x,f); A=20*np.log10(np.abs(Z)+1e-7); tot=10*np.log10((np.abs(Z)**2).sum(0)+1e-14); L=A-tot; m=L.mean(1); out={}
    ph=np.unwrap(np.angle(Z[int(np.argmax(m))])); k0=ks[int(np.argmax(m))]; c=np.diff(ph)/(2*np.pi*.005)/(k0*f)*1731; c=np.convolve(c,np.ones(6)/6,'valid')
    for n,v in zip(("slow","vib","fast"),split(c)): out["pitch "+n]=np.log(v+.02)
    for n,v in zip(("slow","vib","fast"),split(tot)): out["level "+n]=np.log(v+.02)
    for g,a,b in(("low",0,4),("mid",4,9),("high",9,16)):
        u=[i for i in range(a,min(b,len(ks))) if m[i]>-45]
        for j,n in enumerate(("slow","vib","fast")): out[f"{g} {n}"]=np.log(np.mean([split(L[i])[j] for i in u])+.02) if u else np.nan
    s=x*np.blackman(len(x)); X=np.abs(np.fft.rfft(s))**2; hz=np.arange(len(X))*SR/len(s); r=hz/f; mid=(np.abs(r-np.round(r))>.3)&(r>.5); ref=X.sum()
    for lo,hi in((300,1000),(1000,3000),(3000,8000)): b=(hz>lo)&(hz<hi); out[f"noise {lo}"]=10*np.log10(X[b&mid].mean()*b.sum()/ref+1e-12) if (b&mid).sum()>5 else np.nan
    return out,np.pad(m,(0,K-len(m)),constant_values=np.nan)
def file_notes(p):
    x=load(p); W=2048;h=512
    if len(x)<SR*.4: return []
    fr=[pitch(x[k:k+W]) for k in range(0,len(x)-W,h)]; f=np.array([a[0] for a in fr]); c=np.array([a[1] for a in fr]); e=np.array([np.sqrt(np.mean(x[k:k+W]**2)) for k in range(0,len(x)-W,h)]); mid=69+12*np.log2(np.maximum(f,1)/440); out=[]; k=0; pk=e.max()
    while k<len(f):
        j=k
        while j<len(f) and c[j]>.9 and e[j]>.05*pk and abs(mid[j]-np.median(mid[k:j+1]))<.3: j+=1
        a,b=k*h+int(.08*SR),j*h
        if b-a>.4*SR: b=a+int(.4*SR); out.append((os.path.basename(p),float(np.median(mid[k:j])),x[a:b]))
        k=max(j,k+1)
    return out[:12]
def one(a):
    g,m,x=a; f=440*2**((m-69)/12); n=len(x); w=np.blackman(n); X=np.abs(np.fft.rfft(x*w,4*n)); hz=SR/(4*n); q=np.arange(f*.96,f*1.04,f*.0005); v=[sum(np.log(X[int(round(k*z/hz))]+1e-9) for k in range(1,7) if k*z<SR*.45) for z in q]; f=q[int(np.argmax(v))]
    return g,m,*held(x,f)
def side(spec,pool):
    if ".f32" in spec:                                                             # (x.f32:57 begins at key 57)
        spec,_,first=spec.partition(":"); first=int(first or 28)
        from scipy.signal import resample_poly
        X=np.fromfile(spec,np.float32).reshape(-1,96000); return pool.map(one,[(f"{i%9}",28+i//3,resample_poly(x[4800+24000:4800+24000+19200*2].astype(float),147,160)[:int(.4*SR)]) for i,x in enumerate(X) if first<=28+i//3<=104],8)
    path,_,only=spec.partition(":"); ps=sorted(glob.glob(path+"/**/*.wav",recursive=True)+glob.glob(path+"/*.mp3"))
    if only and os.path.exists(path+"/index.json"): d=json.load(open(path+"/index.json")); ps=[p for p in ps if re.search(only,d.get(os.path.basename(p)[:-4],{}).get("user","")+"/"+d.get(os.path.basename(p)[:-4],{}).get("title",""),re.I)]
    if "tinysol" in path: ps=[p for p in ps if "-N-N" in p or "alt1" in p]
    N=[a for r in pool.map(file_notes,ps,4) for a in r]
    if "tinysol" in path: N=[(a[0].split("-")[2],*a[1:]) for a in N]
    return pool.map(one,[a for a in N if 27<a[1]<105],8)
def table(R):
    M=np.array([r[1] for r in R]); T=np.array([r[3] for r in R]); F=440*2**((M[:,None]-69)/12)*np.arange(1,K+1); ok=np.isfinite(T)&(T>-60); u=np.log2(F[ok]/1000); D=T.copy()
    D[ok]-=np.polyval(np.polyfit(u,T[ok],4),u); D[~ok]=np.nan                     # the microphone's and the case's own color
    X=np.array([list(r[2].values()) for r in R]); step=np.abs(np.diff(D,axis=1)); extra=np.stack([np.nanmean(step[:,:5],1),np.nanmean(step[:,5:],1),np.nanmean(D[:,:4],1),np.nanmean(D[:,8:],1),np.nanmean(D[:,1::2],1)-np.nanmean(D[:,::2],1)],1)
    return np.hstack([X,extra]),np.array([r[0] for r in R]),M
NAMES=None
def judge(A,B,seed=0,names=()):
    from sklearn.linear_model import LogisticRegression
    from sklearn.ensemble import ExtraTreesClassifier
    from sklearn.model_selection import StratifiedGroupKFold
    lo,hi=max(A[2].min(),B[2].min())-1,min(A[2].max(),B[2].max())+1; A,B=([v[(q[2]>=lo)&(q[2]<=hi)] for v in q] for q in(A,B)); X=np.vstack([A[0],B[0]]); y=np.r_[np.zeros(len(A[0])),np.ones(len(B[0]))]; g=np.r_[["a"+s for s in A[1]],["b"+s for s in B[1]]]
    X=np.where(np.isfinite(X),X,np.nanmedian(X,0)); right=np.zeros((2,len(y)))
    for tr,te in StratifiedGroupKFold(5,shuffle=True,random_state=seed).split(X,y,g):
        mu,sd=X[tr].mean(0),X[tr].std(0)+1e-9; Z=(X-mu)/sd
        for i,c in enumerate((LogisticRegression(C=.05,class_weight="balanced",max_iter=2000),ExtraTreesClassifier(200,min_samples_leaf=4,class_weight="balanced",random_state=seed))): right[i,te]=c.fit(Z[tr],y[tr]).predict(Z[te])==y[te]
    a,b=X[y==0],X[y==1]; far=sorted(((abs(np.median(a[:,i])-np.median(b[:,i]))/(np.std(X[:,i])+1e-9),n,np.median(a[:,i]),np.median(b[:,i])) for i,n in enumerate(names)),reverse=True)
    return len(a),len(b),[50*(r[y==0].mean()+r[y==1].mean()) for r in right],far
if __name__=="__main__":
    import hashlib,pickle; S={}
    with Pool(4) as pool:
        for a in sys.argv[1:]:                                                    # (recordings are measured once and kept)
            n,p=a.split("=",1); kept="/tmp/tell_"+hashlib.md5(p.encode()).hexdigest()[:10]
            if ".f32" in p or not os.path.exists(kept): S[n]=side(p,pool); pickle.dump(S[n],open(kept,"wb"))
            else: S[n]=pickle.load(open(kept,"rb"))
    if len(S)<2: print({n:len(r) for n,r in S.items()}); sys.exit()
    names=list(next(iter(S.values()))[0][2])+["uneven low","uneven high","color low","color high","even/odd"]; T={n:table(R) for n,R in S.items()}; N=list(T)
    for i in range(len(N)):
        for j in range(i): a,b,(l,f),far=judge(T[N[j]],T[N[i]],names=names); print(f"{N[j]:>9} / {N[i]:9} {a:4} {b:4} notes: straight {l:3.0f}, forest {f:3.0f}   "+", ".join(f"{n} {u:.1f}/{v:.1f}" for d,n,u,v in far[:12 if len(N)<4 else 7]))
