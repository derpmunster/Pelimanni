"""The lowest octave and a half of the harmonicas (keys 48 to 65) in ReedTones.h, drawn again: the three recordings under it were thin ones, and the owner heard it
("Lower register needs work"). The color over frequency comes from the players who go down there (median, each normalized), the unevenness of the holes stays
in part, and loud differs from soft as it does an octave higher.    python3 low_harp.py Source/DSP/ReedTones.h     (run it once, after tables.py)"""
import re,sys,numpy as np
# Hz and dB: thirteen players between keys 54 and 65, less what the harp's body and hands add on the way out
PLAYERS=np.array([[170.0, -17.5], [230.0, -17.5], [320.0, -7.2], [440.0, -11.2], [600.0, -18.4], [820.0, -4.4], [1100.0, -4.1], [1500.0, -9.2], [2050.0, -20.2], [2800.0, -25.7], [3800.0, -27.5], [5200.0, -26.5], [7000.0, -39.8], [8800.0, -47.4]])
def smooth(f,y,w=.35):
    l=np.log2(f); return np.array([np.average(y,weights=np.exp(-.5*((l-c)/w)**2)) for c in l])
if __name__=='__main__':
    path=sys.argv[1]; P=PLAYERS; s=open(path).read(); a=s.index('kHarmonicaReeds['); i=s.index('{{',a); j=s.index('\n};',i); rows=s[i:j].split('\n')
    for key in range(48,66):
        T=np.array([[int(x) for x in p.split(',')] for p in re.findall(r'\{([-\d,]+)\}',rows[key-48])],float); f=440*2**((key-69)/12)*np.arange(1,97); own=T[1]
        goal=np.interp(np.log2(f),np.log2(P[:,0]),P[:,1],right=np.nan); last=np.where(np.isfinite(goal))[0][-1]; goal[last+1:]=goal[last]-14*np.log2(f[last+1:]/f[last])
        uneven=np.clip(.55*(own-smooth(f,own)),-8,5); mid=goal+uneven; keep=np.clip((key-63)/3,0,1); mid=(1-keep)*mid+keep*own                    # (into the keys above without a step)
        tilt=np.clip(np.log2(f/900),-1,2.5)
        out=[]
        for t,old in zip((-3.2,0,3.2),T):
            y=mid+t*tilt; y-=10*np.log10((10**(y/10)).sum()); y=(1-keep)*y+keep*old; out.append('{'+','.join(str(int(np.clip(round(v),-120,0))) for v in y)+'}')
        rows[key-48]='{'+','.join(out)+'}'+(',' if rows[key-48].rstrip().endswith(',') else '')
    open(path,'w').write(s[:i]+'\n'.join(rows)+s[j:])
