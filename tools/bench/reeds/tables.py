# Writes Source/DSP/ReedTones.h: how loud each overtone of each reed is, from measured recordings. tables.py <acc.npz> <harp.npz> <ReedTones.h> <melo.npz>
# An accordion has several reeds for every key, each filed by hand and uneven in its own way. Three of them are kept for every key,
# each as it is soft, middle and loud: the rows of a register play different ones. Harmonicas come from many players, each with a
# microphone of their own, so there the common shape is taken, with part of each hole's own unevenness.
import sys,numpy as np
from itertools import permutations
H=96; LOW,HIGH=28,109
def unit(d): return d-10*np.log10(np.sum(10**(d/10),-1,keepdims=True))
def smooth_keys(T,w):                       # over neighbors, in dB
    n=len(T); k=np.arange(n); W=np.exp(-.5*((k[:,None]-k[None])/w)**2); W/=W.sum(1,keepdims=True); return np.tensordot(W,T,1)
def accordion(p):
    d=np.load(p); m,y,D=d['midi'],d['dyn'],unit(np.maximum(d['db'],-110))[:,:H]; S=[[None]*3 for _ in range(3)]
    A=np.full((3,HIGH-LOW+1,3,H),np.nan); got=0
    for k in range(LOW,HIGH+1):
        t=[D[(m==k)&(y==q)] for q in range(3)]
        if not all(len(a) for a in t): continue
        n=min(16,H); far=lambda a,b: np.mean(np.abs(a[:n]-b[:n]))
        # one reed at three loudnesses: the takes that are most alike belong together
        free=[list(range(len(a))) for a in t]; sets=[]
        for f in range(len(t[2])):
            if not free[1] or not free[0]: break
            i=min(free[1],key=lambda i:far(t[1][i],t[2][f])); j=min(free[0],key=lambda j:far(t[0][j],t[1][i])); free[1].remove(i)
            if len(free[0])>1: free[0].remove(j)
            sets.append(np.stack([t[0][j],t[1][i],t[2][f]]))
        for v in range(3): A[v,k-LOW]=sets[v] if v<len(sets) else np.nan
        got+=len(sets)
    # A key with fewer reeds than three borrows those of its neighbors.
    for v in range(3):
        for k in range(A.shape[1]):
            if np.isnan(A[v,k,0,0]):
                for s in ((0,0),(-1,0),(1,0),(-2,0),(2,0),(-3,0),(3,0)):
                    q=k+s[0]*(1 if v!=2 else -1); u=0 if v and s[0] else v
                    if 0<=q<A.shape[1] and not np.isnan(A[u,q,0,0]) and (u,q)!=(v,k): A[v,k]=A[u,q]; break
    print('accordion:',got,'reeds'); assert not np.isnan(A).any(); return A
def harmonica(p,name='harmonica',wide=2.2):
    d=np.load(p); m,src,D,l=d['midi'],d['src'],unit(np.maximum(d['db'],-100))[:,:H],d['lev']; ok=(m>57)&(m<97)&(D[:,0]>-22)&(np.abs(m-np.round(m))<.45); m,src,D,l=m[ok],src[ok],D[ok],l[ok]
    K=np.arange(48,97); F=440*2**((m-69)/12); wt=np.array([1/np.sqrt(np.sum(src==s)) for s in src])
    # How overtones rise with loudness cannot be told from these (a loud note is also a high one, and every microphone
    # compresses): it is taken from what the accordion's reeds do on average, a little less.
    G=np.minimum(.5,.13*np.log2(np.arange(1,H+1)))
    # The common color (smooth over frequency), and on it the unevenness of one recorded hole at or beside this key: an average would be smoother than any reed.
    x=np.log2(np.arange(1,H+1)); L=np.exp(-.5*((x[:,None]-x[None])/.45)**2); L/=L.sum(1,keepdims=True); soft=lambda v: L@np.maximum(v,-75); C=np.zeros((len(K),H)); used={}
    for i,k in enumerate(K):
        w=wt*np.exp(-.5*((m-k)/wide)**2)+1e-9; mid=np.zeros(H)
        for h in range(H): o=np.argsort(D[:,h]); c=np.cumsum(w[o]); mid[h]=np.interp(.5,c/c[-1],D[o,h])
        near=np.abs(m-np.clip(k,m.min()+1,m.max()-1))+.7*np.array([used.get(n,0) for n in range(len(m))]); j=int(np.argmin(near)); used[j]=used.get(j,0)+1
        C[i]=soft(mid)+np.clip(1.3*(D[j]-soft(D[j])),-32,18)-2*(x<.5)
    print(name+':',len(m),'notes of',len(set(src)),'recordings'); return unit(np.stack([C-10*G,C,C+9*G],1)),K
def tail(T,low):
    """What a recording could not tell (its own noise) goes on as steeply as the overtones before it."""
    out=T.copy()
    for k in range(T.shape[0]):
        f=440*2**((low+k-69)/12)
        for q in range(3):
            v=T[k,q]; top=int(min(H,15000/f)); good=[h for h in range(top) if v[h]>-78]; last=max(good) if good else 0
            x=np.log2(np.arange(1,H+1)); a=max(0,last-24); s=np.polyfit(x[a:last+1],v[a:last+1],1)[0] if last>8 else -14; s=min(-9,max(-26,s))
            base=np.mean(v[max(0,last-4):last+1]); out[k,q,last+1:]=base+s*(x[last+1:]-x[last])
    return out
def write(f,name,T):
    f.write('inline constexpr signed char %s[%d][3][kReedOvertones] {\n'%(name,len(T)))
    for k in T: f.write('{'+','.join('{'+','.join(str(int(max(-120,min(0,round(v))))) for v in q)+'}' for q in k)+'},\n')
    f.write('};\n')
if __name__=='__main__':
    A=accordion(sys.argv[1]); B,K=harmonica(sys.argv[2]); M,_=harmonica(sys.argv[4],'melodica',3.)
    with open(sys.argv[3],'w') as f:
        f.write('''/*
  ==============================================================================
    Pelimanni - ReedTones.h

    WHAT RECORDED REEDS SOUND LIKE: for every key, soft, middle and loud, how
    many dB each overtone is under the whole tone. No recording is in here, only
    these figures. Accordions: TinySOL (CC BY 4.0, zenodo.org/records/3685367),
    three reeds for every key. Harmonicas and melodicas: many players on freesound.org.
    Written by tools/bench/reeds/tables.py: never edit it by hand.
  ==============================================================================
*/
#pragma once

namespace pelimanni::dsp
{
inline constexpr int kReedOvertones = %d, kAccordionLow = %d, kHarmonicaLow = %d;

'''%(H,LOW,K[0]))
        for v in range(3): write(f,'kAccordionReeds%s'%'ABC'[v],tail(A[v],LOW))
        write(f,'kHarmonicaReeds',tail(B,K[0])); write(f,'kMelodicaReeds',tail(M,K[0])); f.write('\n} // namespace pelimanni::dsp\n')
    np.savez('/tmp/tab.npz',A=A,B=B)
