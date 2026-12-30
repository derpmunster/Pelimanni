# Fits the slot of a reed (ReedVoice.h) to measured overtones, together with one body curve for all keys.
import numpy as np,sys
from scipy.optimize import least_squares
from multiprocessing import Pool
d=np.load(sys.argv[1]); m,dy,DB=d['midi'],d['dyn'],d['db']; HZ=440*2**((m-69)/12)
P=1024; ph=np.arange(P)*2*np.pi/P; S,C=np.sin(ph),np.cos(ph)
def spec(q,h):
    e,off,B,dead,rnd=np.exp(q[0]),q[1],q[2],np.exp(q[3]),0
    x=off+S; f=.5*(1+x/np.sqrt(x*x+e*e)); y=-x-dead; g=.5*(1+y/np.sqrt(y*y+e*e))
    u=C*(f-B*g); return 20*np.log10(np.abs(np.fft.rfft(u))[1:h+1]+1e-7)
pts=120*1.5**np.arange(-3,13)
def body(b,hz): return np.interp(np.log(hz),np.log(pts),b)
def fit1(a):
    i,b,q0=a; h=int(min(60,14000/HZ[i])); t=DB[i][:h]; w=np.clip((t-t.max()+55)/30,0.05,1)
    def r(q): s=spec(q,h)+body(b,HZ[i]*np.arange(1,h+1)); z=s-t; z=z-np.sum(z*w)/np.sum(w); return np.concatenate([w*np.clip(z,-15,15),[.3*(q[1])**2,.3*q[2]]])
    best=None
    for q in q0:
        o=least_squares(r,q,bounds=([-6,-1.2,-1.5,-6],[0.5,1.2,1.5,0.7]),max_nfev=40)
        if best is None or o.cost<best.cost: best=o
    s=spec(best.x,h); z=t-s; z=z-np.average(z-body(b,HZ[i]*np.arange(1,h+1)),weights=w)
    return best.x,np.sqrt(np.average((z-body(b,HZ[i]*np.arange(1,h+1)))**2,weights=w)),z,w,h
if __name__=='__main__':
    idx=[i for i in range(len(m)) if m[i]<104]; b=np.zeros(len(pts)); st=[[-2,o,B,dd] for o in(-.5,0,.4) for B in(-.6,.6) for dd in(-2,)]
    q={i:st for i in idx}
    with Pool(4) as pool:
        for it in range(5):
            R=pool.map(fit1,[(i,b,q[i]) for i in idx],8); q={i:[r[0]] if it>1 else [r[0]]+st[::3] for i,r in zip(idx,R)}
            A=[];y=[];W=[]
            for i,r in zip(idx,R):
                hz=HZ[i]*np.arange(1,r[4]+1)
                for h,v,w in zip(hz,r[2],r[3]): A.append(np.array([np.interp(np.log(h),np.log(pts),np.eye(len(pts))[j]) for j in range(len(pts))]) ); y.append(v); W.append(w)
            A=np.array(A);y=np.array(y);W=np.array(W); Rg=np.diff(np.eye(len(pts)),2,axis=0)*6
            b=np.linalg.lstsq(np.vstack([A*W[:,None],Rg]),np.concatenate([y*W,np.zeros(len(Rg))]),rcond=None)[0]; b-=b[6]
            print(it,'rms %.2f dB'%np.mean([r[1] for r in R]),np.round(b,1))
    Q=np.array([r[0] for r in R]); E=np.array([r[1] for r in R]); np.savez(sys.argv[2],idx=idx,q=Q,b=b,e=E)
    mi=m[idx];di=dy[idx]
    for k in range(28,104,8):
        for y in range(3):
            s=(mi>=k)&(mi<k+8)&(di==y)
            if s.any(): print(k,y,'soft %.3f rest %.2f B %.2f dead %.2f'%(np.exp(np.median(Q[s,0])),np.median(Q[s,1]),np.median(Q[s,2]),np.exp(np.median(Q[s,3]))),'err %.1f'%np.mean(E[s]))
