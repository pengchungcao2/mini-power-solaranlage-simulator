# Draws a cut through the parts of one scene: section.py dump.txt axis value u0 u1 v0 v1 out.png
# axis y: cut at Y=value, picture shows X (right) and Z (up). axis x: cut at X=value, shows Y and Z.
import sys,itertools
import numpy as np
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon
dump,axis,val,u0,u1,v0,v1,out=sys.argv[1],sys.argv[2],float(sys.argv[3]),*map(float,sys.argv[4:8]),sys.argv[8]
k={'x':0,'y':1}[axis]; iu=1 if k==0 else 0
fig,ax=plt.subplots(figsize=(15,15*(v1-v0)/(u1-u0)))
seen={}
for l in open(dump):
    t=l.split(); line=int(t[1]); tag=t[2]; tint=t[3]; shape=int(t[4]); f=list(map(float,t[5:]))
    c=np.array(f[0:3]); h=np.array(f[3:6]); A=np.array(f[6:15]).reshape(3,3)
    if shape>1: continue
    ext=np.abs(A.T)@h
    if abs(c[k]-val)>ext[k] or c[iu]+ext[iu]<u0 or c[iu]-ext[iu]>u1 or c[2]+ext[2]<v0 or c[2]-ext[2]>v1: continue
    corners=[c+sum(s*h[i]*A[i] for i,s in enumerate(sg)) for sg in itertools.product([-1,1],repeat=3)]
    pts=[]
    for a in range(8):
        for b in range(a+1,8):
            if bin(a^b).count('1')!=1: continue
            pa,pb=corners[a],corners[b]; da,db=pa[k]-val,pb[k]-val
            if da*db>0 or da==db: continue
            p=pa+(pb-pa)*(da/(da-db)); pts.append((p[iu],p[2]))
    if len(pts)<3: continue
    P=np.array(pts); m=P.mean(0); P=P[np.argsort(np.arctan2(P[:,1]-m[1],P[:,0]-m[0]))]
    ax.add_patch(Polygon(P,closed=True,facecolor='#'+tint,edgecolor='k',linewidth=.5,alpha=.55))
    key=(line,tag)
    if key not in seen and u0<m[0]<u1 and v0<m[1]<v1:
        seen[key]=1; ax.text(m[0],m[1],str(line),fontsize=6,ha='center',va='center')
ax.set_xlim(u0,u1); ax.set_ylim(v0,v1); ax.set_aspect('equal'); ax.grid(alpha=.3)
fig.savefig(out,dpi=110,bbox_inches='tight')
