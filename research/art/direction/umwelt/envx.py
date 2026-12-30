# Environment sets A-E on top of build.py. exec'd inside build.py's globals.
# Finer trees: a grown skeleton with twig cards from the game's own leaf atlas,
# shaded with crown normals. Finer surroundings: kerbs, pavements, lamps,
# hedges, shrubs, meadow, fences, bins.
import math
mt.update(
 birch=M('birch','#d8d5cb',.8,noise=.3,nscale=7),
 hedgecore=M('hedgecore','#1d2915',.95),
 gravel=M('gravel','#b5ac99',.95,tex='public/grit.jpg',scale=.6,mix=.7,bump=.004,coord='obj'),
 straw=M('straw','#c8ab60',.9,noise=.2,nscale=30),
 kerb=M('kerb','#a9a69e',.8,tex='public/grit.jpg',scale=2,mix=.5,bump=.002,coord='obj'),
 bin=M('bin','#2a2e31',.5),binb=M('binb','#2f5d8a',.5),biny=M('biny','#c9a227',.5),
 gab=M('gab','#8e8a82',.95,tex='public/grit.jpg',scale=3,mix=.9,bump=.02,coord='obj',noise=.25,nscale=14),
 leafl=leafmat('leafl','#c4c690'),leafm=leafmat('leafm','#aab08a'),leafd=leafmat('leafd','#8d9b7c'),leafa=leafmat('leafa','#b9b77f'),
)
CELL={'b0':(0,.5),'b1':(.5,.5),'c0':(0,0),'c1':(.5,0)}
def _unit(v):
    n=np.linalg.norm(v);return v/n if n>1e-9 else np.array([0,0,1.])
def _perp(d):
    s=np.cross(d,[0,0,1.] if abs(d[2])<.92 else [1.,0,0]);return _unit(s)
class Grow:
    # collects wood segments and twig cards for one plant
    def __init__(s,seed): s.r=np.random.default_rng(seed);s.seg=[];s.card=[]
    def limb(s,p,d,L,r0,r1,wob=.08,up=0.,n=None,keep=.012):
        n=n or max(2,int(L/.55));pts=[np.array(p,float)];d=_unit(np.array(d,float))
        for i in range(n):
            d=_unit(d+s.r.normal(0,wob,3)+np.array([0,0,up]));pts.append(pts[-1]+d*L/n)
        rr=np.linspace(r0,r1,n+1)
        if r0>=keep: s.seg.append((np.array(pts),rr))
        return np.array(pts),rr,d
    def twig(s,p,d,size,cell,droop=0.,cross=.6):
        d=_unit(np.array(d,float)+np.array([0,0,-droop]));s.card.append((np.array(p,float),d,size,cell,s.r.random()*6.283))
        if s.r.random()<cross: s.card.append((np.array(p,float),d,size*.92,cell,s.card[-1][4]+1.5708))
    def build(s,name,bark='bark',leaf='leaf',centre=None,dark=.5):
        V=[];F=[];U=[];q=0;seg=7
        for pts,rr in s.seg:
            a=np.linspace(0,2*np.pi,seg+1);n=len(pts);acc=0
            for i in range(n):
                d=_unit(pts[min(i+1,n-1)]-pts[max(i-1,0)]);sd=_perp(d);u=np.cross(sd,d)
                V.append(pts[i]+rr[i]*(np.cos(a)[:,None]*sd+np.sin(a)[:,None]*u))
                if i: acc+=np.linalg.norm(pts[i]-pts[i-1])
                U.append(np.stack([a/(2*np.pi)*max(1,round(rr[0]*9)),np.full(seg+1,acc*.6)],1))
            for i in range(n-1):
                for j in range(seg): k=q+i*(seg+1)+j;F.append([k,k+1,k+seg+2,k+seg+1])
            q+=n*(seg+1)
        wood=mesh(name+'W',np.concatenate(V),F,bark,uv=np.concatenate(U),smooth=True,link=False) if V else None
        P=np.array([c[0] for c in s.card]);c0=np.array(centre) if centre is not None else P.mean(0);R=np.percentile(np.linalg.norm(P-c0,axis=1),92)+1e-6
        V=[];F=[];U=[];C=[];N=[]
        for i,(p,d,size,cell,roll) in enumerate(s.card):
            sd=_perp(d);u=np.cross(sd,d);w=(math.cos(roll)*sd+math.sin(roll)*u)*size*.5
            v=[p-w,p+w,p+d*size+w,p+d*size-w];V+=v;F.append([4*i,4*i+1,4*i+2,4*i+3])
            u0,v0=CELL[cell];U+=[[u0+.01,v0+.01],[u0+.49,v0+.01],[u0+.49,v0+.49],[u0+.01,v0+.49]]
            mid=p+d*size*.5;rho=np.clip(np.linalg.norm(mid-c0)/R,0,1.15);sh=(dark+(1.12-dark)*rho**1.6)*(.86+.28*s.r.random())*(.9+.12*np.clip((mid[2]-c0[2])/R,-1,1))
            tint=np.array([1+.08*s.r.normal(),1,1+.05*s.r.normal()])
            C+=[sh*tint]*4
            for x in v: N.append(_unit(_unit(x-c0)*.8+np.array([0,0,.35])))
        leaves=mesh(name+'L',np.array(V),F,leaf,col_=np.array(C),uv=np.array(U),normals=np.array(N,'f4'),link=False)
        return [o for o in (wood,leaves) if o is not None]
def broadleaf(seed,H=15,clear=3.2,crown=4.6,trunk=.26,leaf='leafm',bark='bark',size=1.15,droop=0.,dens=1.,lean=.0,form='round'):
    g=Grow(seed);r=g.r
    pts,rr,d=g.limb((0,0,0),(lean*r.normal(),lean*r.normal(),1),clear,trunk,trunk*.82,wob=.03)
    top=H-clear;lead,lr,_=g.limb(pts[-1],d,top*.86,trunk*.8,.03,wob=.05,up=.25,n=10)
    # scaffold branches spiral up the leader
    nb=int(9*dens)+int(top*.9);ga=2.39996
    for i in range(nb):
        t=(i+.6)/nb;k=min(int(t*(len(lead)-1)),len(lead)-2);p=lead[k]+(lead[k+1]-lead[k])*((t*(len(lead)-1))%1)
        az=i*ga+r.normal(0,.25)
        prof={'round':math.sin(math.pi*(.12+.82*t))**.8,'wide':math.sin(math.pi*(.06+.8*t))**.5,'narrow':.55*math.sin(math.pi*(.1+.85*t))**.7,'weep':math.sin(math.pi*(.15+.8*t))**.9}[form]
        L=crown*prof*(.8+.4*r.random());el=(.95-.75*t)+r.normal(0,.12)+(.25 if form=='narrow' else 0)
        dr=np.array([math.cos(az)*math.cos(el),math.sin(az)*math.cos(el),math.sin(el)])
        b,br,bd=g.limb(p,dr,L,max(lr[k]*.55,.03),.012,wob=.1,up=.05 if form!='weep' else -.03,n=max(3,int(L/.6)))
        # secondary boughs
        for j in range(1,len(b)):
            if r.random()<.75*dens:
                a2=r.random()*6.283;sd=_perp(bd);u=np.cross(sd,bd);d2=_unit(bd*.55+(math.cos(a2)*sd+math.sin(a2)*u)*.85+np.array([0,0,.15]))
                L2=L*.42*(1-.5*j/len(b))*(.7+.6*r.random())+.5
                c,cr,cd=g.limb(b[j],d2,L2,br[j]*.6,.008,wob=.14,n=max(2,int(L2/.5)))
                for q in range(1,len(c)):
                    g.twig(c[q],_unit(cd+r.normal(0,.5,3)),size*(.75+.5*r.random()),'b%d'%r.integers(2),droop)
                    if r.random()<.6*dens: g.twig(c[q],_unit(r.normal(0,1,3)+np.array([0,0,.3])),size*(.7+.4*r.random()),'b%d'%r.integers(2),droop)
            g.twig(b[j],_unit(bd+r.normal(0,.6,3)),size*(.8+.4*r.random()),'b%d'%r.integers(2),droop)
        g.twig(b[-1],bd,size*1.1,'b%d'%r.integers(2),droop)
    for q in range(len(lead)//2,len(lead)): g.twig(lead[q],_unit(r.normal(0,.6,3)+np.array([0,0,.8])),size,'b%d'%r.integers(2),droop)
    return g.build('T%d'%seed,bark,leaf,centre=(0,0,clear+top*.52))
def conifer(seed,H=20,base=3.6,trunk=.3,leaf='leafp',size=1.5,clear=1.6):
    g=Grow(seed);r=g.r
    pts,rr,d=g.limb((0,0,0),(0,0,1),H,trunk,.02,wob=.012,n=24)
    z=clear
    while z<H-.4:
        t=(z-clear)/(H-clear);R=base*(1-t)**.85+.25;nb=int(5+3*(1-t))
        for i in range(nb):
            az=i/nb*6.283+r.random()*.9+z*1.7;el=-.12-.3*(1-t)+r.normal(0,.08)
            dr=np.array([math.cos(az)*math.cos(el),math.sin(az)*math.cos(el),math.sin(el)]);p=np.array([pts[0][0],pts[0][1],z+r.normal(0,.08)])
            L=R*(.75+.4*r.random());b,br,bd=g.limb(p,dr,L,.02+.05*(1-t),.008,wob=.05,up=.02,n=max(2,int(L/.7)),keep=.03)
            for j in range(len(b)-1):
                s_=size*(.6+.5*(1-t))*(.8+.4*r.random());g.twig(b[j]+(b[j+1]-b[j])*.2,_unit(bd+np.array([0,0,-.25])+r.normal(0,.12,3)),s_,'c%d'%r.integers(2),.0,cross=.35)
                if j: g.twig(b[j],_unit(np.cross(bd,[0,0,1.])*(1 if r.random()<.5 else -1)+bd*.6+np.array([0,0,-.2])),s_*.8,'c%d'%r.integers(2),0,cross=.2)
        z+=.38+.5*t*r.random()+.12
    g.twig(np.array([0,0,H-1.1]),(0,0,1),1.4,'c0',0,cross=1)
    return g.build('C%d'%seed,'bark',leaf,centre=(0,0,H*.45),dark=.42)
def shrub(seed,H=1.6,W=1.2,leaf='leafm',size=.55):
    g=Grow(seed);r=g.r
    for i in range(int(7+W*4)):
        az=r.random()*6.283;el=.6+.8*r.random();dr=np.array([math.cos(az)*math.cos(el),math.sin(az)*math.cos(el),math.sin(el)])
        b,br,bd=g.limb((r.normal(0,.08),r.normal(0,.08),0),dr,H*(.6+.5*r.random()),.018,.006,wob=.12,n=4)
        for j in range(1,len(b)):
            g.twig(b[j],_unit(bd+r.normal(0,.6,3)),size*(.8+.5*r.random()),'b%d'%r.integers(2))
            g.twig(b[j],_unit(r.normal(0,1,3)+np.array([0,0,.4])),size*(.7+.4*r.random()),'b%d'%r.integers(2))
    return g.build('S%d'%seed,'bark',leaf,centre=(0,0,H*.45),dark=.45)
def hedgeseg(seed,L=2.,W=.7,H=1.4,leaf='leafd',size=.42,clipped=True):
    g=Grow(seed);r=g.r;n=int(34*(L*(2*H+W)))
    for i in range(n):
        f=r.random()*(2*H+W)
        x=(r.random()-.5)*L
        if f<H: p=np.array([x,-W/2,f]);nr=np.array([0,-1,.15])
        elif f<2*H: p=np.array([x,W/2,f-H]);nr=np.array([0,1,.15])
        else: p=np.array([x,(f-2*H)-W/2,H]);nr=np.array([0,0,1.])
        j=.25 if clipped else .7;d=_unit(nr+r.normal(0,j,3));s_=size*(.7+.6*r.random())*(1 if clipped else 1.5)
        g.twig(p-d*s_*.55,d,s_,'b%d'%r.integers(2),cross=.25)
    o=g.build('H%d'%seed,'bark',leaf,centre=(0,0,H*.5),dark=.62)
    B=Boxes();B.add('hedgecore',0,0,H/2-.02,L,W-.22,H-.2);B.flush('hc%d'%seed);core=[x for x in col.objects if x.name.startswith('hc%dhedgecore'%seed)][-1];col.objects.unlink(core)
    return o+[core]
def put(objs,x,y,z=0,rz=None,s=1.):
    rz=rng.random()*6.283 if rz is None else rz
    for o in objs: inst(o,(x,y,z),rz,s)
def ground_z(x,y):
    D=math.hypot(x,y-5);return float(np.clip((D-45)/200,0,1)**1.5*(9*math.sin(x/83+1.3)*math.cos(y/97)+6*math.sin(y/51+x/140))+np.clip((D-160)/700,0,1)*22-.02)
def hedge_line(lib,x0,y0,x1,y1,gap=()):
    L=math.hypot(x1-x0,y1-y0);n=max(1,int(round(L/2.)));rz=math.atan2(y1-y0,x1-x0)
    for i in range(n):
        t=(i+.5)/n;x,y=x0+(x1-x0)*t,y0+(y1-y0)*t
        if any(a<t*L<b for a,b in gap): continue
        put(lib[rng.integers(len(lib))],x,y,0,rz+(math.pi if rng.random()<.5 else 0),(L/n/2.,1,1+rng.normal(0,.025)))
def meadow(x0,x1,y0,y1,skip,hh=.38,flowers=True,step=1.0):
    def patch(nb,name):
        V=[];F=[];C=[]
        for i in range(nb):
            x,y=rng.random(2)*1.2-.6;a=rng.random()*6.28;h=hh*(.5+.9*rng.random());b=.3*h*rng.random()+.02;w_=.0045
            dx,dy=math.cos(a),math.sin(a);q=len(V)
            V+=[[x-dy*w_,y+dx*w_,0],[x+dy*w_,y-dx*w_,0],[x+dx*b*.4+dy*w_*.8,y+dy*b*.4-dx*w_*.8,h*.6],[x+dx*b*.4-dy*w_*.8,y+dy*b*.4+dx*w_*.8,h*.6],[x+dx*b,y+dy*b,h],[x+dx*b,y+dy*b,h]]
            c=np.array(lin(('#7b8a42','#8f9a4e','#6a7a38','#b3a862','#9c9a58')[rng.choice(5,p=[.34,.26,.2,.12,.08])])[:3])
            C+=[c*.45,c*.45,c*.9,c*.9,c*1.2,c*1.2];F+=[[q,q+1,q+2,q+3],[q+3,q+2,q+4,q+5]]
            if flowers and rng.random()<.045:
                fc=np.array(lin(('#f4f1e6','#f2d24a','#b58ad6','#e8e2c8','#d9534a')[rng.choice(5,p=[.42,.3,.12,.1,.06])])[:3])*1.25;q=len(V);hx,hy=x+dx*b,y+dy*b;e=.028
                V+=[[hx-e,hy,h+.01],[hx,hy-e,h+.012],[hx+e,hy,h+.01],[hx,hy+e,h+.012]];C+=[fc]*4;F+=[[q,q+1,q+2,q+3]]
        return mesh(name,V,F,'blade',col_=C,link=False)
    ps=[patch(1100,'mw%d%d'%(i,int(hh*100))) for i in range(4)]
    for x in np.arange(x0,x1,step):
        for y in np.arange(y0,y1,step):
            if skip(x,y): continue
            inst(ps[rng.integers(4)],(x+rng.normal(0,.1),y+rng.normal(0,.1),ground_z(x,y)),rng.random()*6.28,(1,1,.7+.6*rng.random()))
VERGE=[]
def street(y,lamps=True,verge=True,side=(1,-1)):
    B=Boxes()
    for sg in side:
        e=y+sg*2.6
        for x in np.arange(-90,90,1.0): B.add('kerb',x+.5,e+sg*.075,.085+rng.normal(0,.002),.985,.15,.17,bev=.012)
        w0=.9 if verge else 0
        if verge:
            B.add('lawn',0,e+sg*(.15+w0/2),.06,180,w0,.12);VERGE.append(e+sg*(.15+w0/2))
        for x in np.arange(-90,90,.5):
            for k in range(3):
                p=1+rng.normal(0,.05);B.add('paving',x+.25,e+sg*(.15+w0+.25+k*.5),.13+rng.normal(0,.0015),.49,.49,.08,c=(p,p,p*.98),bev=.004)
        B.add('kerb',0,e+sg*(.15+w0+1.56),.12,180,.08,.16)
        if lamps and sg==side[0]:
            for x in np.arange(-83,90,26.):
                px,py=x,e+sg*(.15+w0+1.3)
                tube('lp',[(px,py,0),(px,py,4.9),(px,py-sg*.25,5.25),(px,py-sg*1.0,5.35)],.05,'frame',10)
                B.add('frame',px,py-sg*1.15,5.33,.2,.55,.07,bev=.015);B.add('lamp',px,py-sg*1.15,5.29,.14,.42,.02)
                B.add('frame',px,py,.25,.16,.16,.5,bev=.01)
    # gullies and a worn centre seam
    for x in np.arange(-80,90,20.): B.add('frame',x,y-2.45,.035,.45,.3,.02)
    B.flush('st%d'%int(y))
def bins(x,y,rz=0):
    B=Boxes();c,s=math.cos(rz),math.sin(rz)
    for i,(m) in enumerate(('bin','binb','biny')):
        px,py=x+c*i*.64,y+s*i*.64
        B.add('bin',px,py,.52,.55,.6,.95,bev=.03);B.add(m,px,py,1.03,.6,.66,.07,bev=.02)
    B.flush('bins%d%d'%(int(x*10),int(y*10)))
def pasture(x0,y0,x1,y1):
    B=Boxes();L=math.hypot(x1-x0,y1-y0);n=int(L/2.4);rz=math.atan2(y1-y0,x1-x0);R=[[math.cos(rz),-math.sin(rz),0],[math.sin(rz),math.cos(rz),0],[0,0,1]]
    for i in range(n+1):
        t=i/n;B.add('wood',x0+(x1-x0)*t,y0+(y1-y0)*t,.62+rng.normal(0,.02),.11,.11,1.25,bev=.01)
    for h in(.45,.95): B.add('wood',0,0,0,L,.035,.11,R=R,o=np.array([(x0+x1)/2,(y0+y1)/2,h]))
    B.flush('pf%d%d'%(int(x0),int(y0)))
def bale(x,y,rz):
    a=np.linspace(0,2*np.pi,25);c,s=math.cos(rz),math.sin(rz);V=[];F=[]
    for k,w in enumerate((-.6,.6)):
        for t in a: V.append([x+c*w-s*math.cos(t)*.62,y+s*w+c*math.cos(t)*.62,.62+math.sin(t)*.62])
    V+=[[x-c*.6,y-s*.6,.62],[x+c*.6,y+s*.6,.62]]
    for j in range(24): F.append([j,j+1,25+j+1,25+j])
    mesh('bale',V,F,'straw',smooth=True)
    mesh('balec',V,[[50,j+1,j] for j in range(24)]+[[51,25+j,25+j+1] for j in range(24)],'straw')
def stake(x,y):
    B=Boxes()
    for sx in(-.35,.35): B.add('wood',x+sx,y,.8,.07,.07,1.7,bev=.008)
    B.add('wood',x,y,1.45,.8,.03,.06);B.flush('sk%d%d'%(int(x*10),int(y*10)))
def gabion(x0,y0,x1,y1,h=.9):
    L=math.hypot(x1-x0,y1-y0);rz=math.atan2(y1-y0,x1-x0);R=[[math.cos(rz),-math.sin(rz),0],[math.sin(rz),math.cos(rz),0],[0,0,1]];B=Boxes()
    B.add('gab',0,0,0,L,.5,h,R=R,o=np.array([(x0+x1)/2,(y0+y1)/2,h/2]),bev=.01);B.add('zinc',0,0,0,L+.02,.52,.03,R=R,o=np.array([(x0+x1)/2,(y0+y1)/2,h+.005]));B.flush('gb%d%d'%(int(x0),int(y0)))
def far_trees(lib,n=1500,thresh=.55,stray=.06,pine=lambda x,y:math.sin(x/61+y/77)>.1,scale=1.):
    for i in range(n):
        r=48+780*rng.random()**1.1;a=rng.uniform(-1.15,1.15);x,y=r*math.sin(a),5+r*math.cos(a)
        cl=math.sin(x/37+2)*math.cos(y/43)+.6*math.sin(x/19-y/31)
        if cl<thresh and rng.random()>stray: continue
        k='con' if pine(x,y) else 'broad';L=lib[k];put(L[rng.integers(len(L))],x,y,ground_z(x,y)-.3,None,scale*(.8+.5*rng.random()))
# German cues: a village church with an onion dome, a maypole, a raised hide
def church(x,y,rz=.25):
    z=ground_z(x,y)-.3;c,s=math.cos(rz),math.sin(rz);R=np.array([[c,-s,0],[s,c,0],[0,0,1]]);o=np.array([x,y,z])
    def tr(V): return np.array(V,float)@R.T+o
    B=Boxes();B.add('stucco',0,0,4.5,10,24,9,R=R,o=o);B.add('stucco',0,-14.5,13,5.6,5.6,26,R=R,o=o);B.add('stucco',0,13.5,3.5,7,5,7,R=R,o=o)
    for sy in(-6,0,6):
        for sx in(-5.02,5.02): B.add('frame',sx,sy,5.2,.06,1.3,4.2,R=R,o=o)
    for sx,sy in((0,-17.32),(2.82,-14.5),(-2.82,-14.5)): B.add('frame',sx,sy,21.5,1.5 if sx==0 else .06,.06 if sx==0 else 1.5,2.6,R=R,o=o)
    B.flush('ch%d'%int(x))
    V=tr([[-5.4,-12,9],[5.4,-12,9],[5.4,12,9],[-5.4,12,9],[0,-12,15.2],[0,12,15.2]]);mesh('chroof',V,[[0,1,4,4],[1,2,5,4],[2,3,5,5],[3,0,4,5]],'tile',col_=np.ones((6,3))*.9)
    prof=[(0,2.95),(.6,3.5),(1.6,4.0),(2.8,3.9),(4.0,3.0),(5.0,1.9),(6.0,1.0),(7.2,.5),(9.0,.22),(11.5,.05)];n=20;V=[];F=[]
    for h,r in prof:
        for i in range(n): a=i/n*2*math.pi;V.append([r*math.cos(a),-14.5+r*math.sin(a),26+h])
    for j in range(len(prof)-1):
        for i in range(n): F.append([j*n+i,j*n+(i+1)%n,(j+1)*n+(i+1)%n,(j+1)*n+i])
    mesh('onion',tr(V),F,'slate',col_=np.ones((len(V),3))*np.array([.75,1.0,.85]),smooth=True)
def maibaum(x,y):
    z=ground_z(x,y)
    tube('mb',[(x,y,z),(x,y,z+24)],.17,'white',12)
    for h in np.arange(1.2,23,1.6): tube('mbb',[(x,y,z+h),(x,y,z+h+.8)],.178,'binb',12)
    B=Boxes()
    for i,h in enumerate((8,10.5,13,15.5)):
        w=3.6-.55*i;B.add('wood',x,y,z+h,w,.06,.1)
        for sx in(-w/2+.3,-w/4,w/4,w/2-.3): B.add(('white','binb','biny','redbrick')[int(abs(sx*7+i))%3],x+sx,y,z+h+.42,.5,.04,.62)
    B.flush('mbs%d'%int(x))
    a=np.linspace(0,2*np.pi,25);tube('wr',[(x+1.3*math.cos(t),y+1.3*math.sin(t),z+19) for t in a],.16,'hedgecore',8)
    tube('wr2',[(x+.8*math.cos(t),y+.8*math.sin(t),z+20.6) for t in a],.12,'hedgecore',8)
def hochsitz(x,y,rz=0):
    z=ground_z(x,y);c,s=math.cos(rz),math.sin(rz);R=np.array([[c,-s,0],[s,c,0],[0,0,1]]);o=np.array([x,y,z]);B=Boxes()
    for sx in(-.75,.75):
        for sy in(-.75,.75): B.add('wood',sx,sy,2.1,.1,.1,4.2,R=R,o=o)
    B.add('wood',0,0,4.25,1.8,1.8,.08,R=R,o=o)
    for sx,sy,w,d in((0,-.86,1.72,.04),(0,.86,1.72,.04),(-.86,0,.04,1.72),(.86,0,.04,1.72)): B.add('wood',sx,sy,4.85,w,d,1.1,R=R,o=o)
    B.add('wood',0,0,6.05,2.1,2.1,.06,R=R,o=o)
    for sx in(-.3,.3): B.add('wood',sx,-1.6,2.1,.06,.06,4.6,R=R@np.array([[1,0,0],[0,.94,-.34],[0,.34,.94]]),o=o)
    B.flush('hs%d'%int(x))
def envx(S,k):
    mt['asphalt']=M('asphalt2','#77736a',.9,tex='public/grit.jpg',scale=3.5,mix=.22,bump=.0012,coord='obj',noise=.09,nscale=.3)
    env(near_grass=True)
    mountains()
    cx,cy=CAM[k][0][:2];air=k in('s4','s5')
    def seg(x,y):
        ax,ay=1.-cx,0.-cy;t=np.clip(((x-cx)*ax+(y-cy)*ay)/(ax*ax+ay*ay),0,1);return math.hypot(x-cx-ax*t,y-cy-ay*t)
    blk=lambda x,y:(air and -17<x<15 and y<-13) or math.hypot(x-cx,y-cy)<(9 if air else 6.5) or (not air and seg(x,y)<4.5)
    # prototypes
    lind=[broadleaf(100+i,H=16+2*i,clear=3.4,crown=5.2,trunk=.3,leaf='leafm',size=1.25,dens=1.1) for i in range(3)]
    oak=[broadleaf(120+i,H=14+i,clear=2.6,crown=6.0,trunk=.34,leaf='leafd',size=1.25,form='wide',dens=1.0) for i in range(2)]
    birch=[broadleaf(140+i,H=13+2*i,clear=3.,crown=2.9,trunk=.14,leaf='leafl',bark='birch',size=.85,droop=.55,form='weep',dens=.8,lean=.03) for i in range(3)]
    apple=[broadleaf(160+i,H=4.7+.4*i,clear=1.6,crown=3.3,trunk=.17,leaf='leafa',size=.6,form='wide',dens=1.8,lean=.05) for i in range(3)]
    young=[broadleaf(180+i,H=4.6+.4*i,clear=2.0,crown=1.3,trunk=.045,leaf='leafl',size=.6,form='round',dens=.6) for i in range(2)]
    spruce=[conifer(200+i,H=19+3*i,base=3.4+.3*i) for i in range(3)]
    shr=[shrub(220+i,H=1.3+.5*i,W=1+.3*i,leaf=('leafm','leafd','leafl')[i]) for i in range(3)]
    far=dict(broad=lind+oak,con=spruce)
    B=Boxes()
    if S=='A':   # Gartenstadt: hedged gardens, mixed garden trees
        village();street(-27);street(33.5)
        hd=[hedgeseg(300+i,H=1.2,W=.75) for i in range(3)]
        for a in((-36,-21.3,-7.2,-21.3),(7.9,-21.3,38,-21.3),(-36,27.8,-8,27.8),(8,27.8,38,27.8),(-21.5,-21,-21.5,-4),(26,-21,26,-3),(-9.5,22,-9.5,27.5),(13,22,13,27.5)): hedge_line(hd,*a)
        for x,y,L,s in((-9.8,10,apple,1),(-8.9,17.5,birch,1),(9.8,15,apple,1.05),(10.5,24,lind,.8),(-19,28,spruce,.8),(-21.5,31.5,birch,1.1),(21,30,apple,1.1),(-30,31,lind,.9),(33,36,lind,.85),(-6,46,apple,1.1),(7,48,birch,1),(-24,-8,apple,1),(13.5,-14,apple,.9),(24,42,spruce,.8),(31,14,birch,1),(-29,9,lind,.75),(0,72,lind,1),(9,75,spruce,.9),(-17,66,oak,.9),(-31,-16,apple,1),(34,-12,apple,1)):
            put(L[rng.integers(len(L))],x,y,0,None,s)
        for x,y,L,s in((-14,-17,birch,.9),(18,-18,lind,.6)):
            if not blk(x,y): put(L[rng.integers(len(L))],x,y,0,None,s)
        for x,y in((-8.5,-20.2),(9.2,-20.2),(-20,-19),(-23,-12),(24.5,-20),(-13,-4),(14,-5),(-7.5,2.5),(8.5,3),(-25,2),(28,2),(-12,24),(15,26),(-33,-21),(36,-21),(12,-10),(-11,-11)):
            for q in range(rng.integers(1,4)): put(shr[rng.integers(3)],x+rng.normal(0,.7),y+rng.normal(0,.7),0,None,.8+.6*rng.random())
        bins(-9.6,-22.5);bins(21,-22.5)
        far_trees(far)
    if S=='B':   # Lindenallee: a street lined with old limes
        village();street(-27);street(33.5)
        hd=[hedgeseg(300+i,H=.95,W=.6) for i in range(3)]
        for a in((-36,-21.3,-7.2,-21.3),(7.9,-21.3,38,-21.3),(-36,27.8,-8,27.8),(8,27.8,38,27.8)): hedge_line(hd,*a)
        for y,sg in((-27,1),(-27,-1),(33.5,1),(33.5,-1)):
            for x in np.arange(-84,90,11.5):
                if (abs(x)<4 and y<0 and sg>0) or blk(x,y+sg*3.2): continue
                put(lind[rng.integers(3)],x+rng.normal(0,.3),y+sg*3.2,0,None,.92+.16*rng.random())
        for x,y,L,s in((-8.9,17.5,birch,1),(10.5,24,apple,1),(-21.5,31,spruce,.8),(21,30,apple,1),(-6,46,oak,.8),(7,48,birch,1),(24,42,spruce,.8),(0,72,oak,1),(-17,66,lind,1),(-28,9,apple,1),(31,12,apple,1)):
            put(L[rng.integers(len(L))],x,y,0,None,s)
        for x,y in((-8.5,-21.5),(9.2,-21.6),(-13,-4),(14,-5),(-7.5,2.5),(8.5,3),(-25,2),(28,2)): put(shr[rng.integers(3)],x,y,0,None,.9+.4*rng.random())
        bins(9.0,-22.5)
        far_trees(far)
    if S=='C':   # Obstwiese: orchard meadow, open and rural
        village();street(-27,lamps=False,verge=False,side=(1,))
        mesh('track',[[-180,30.9,.035],[180,30.9,.035],[180,36.1,.035],[-180,36.1,.035]],[[0,1,2,3]],'gravel')
        for gx in list(np.arange(-78,-12,9.5))+list(np.arange(16,80,9.5)):
            for gy in np.arange(-20,26,9.):
                if (-34<gx<-8 or 12<gx<30) and -2<gy<16: continue
                put(apple[rng.integers(3)],gx+rng.normal(0,.6),gy+rng.normal(0,.6),0,None,.9+.3*rng.random())
        for gx in np.arange(-60,70,10.):
            for gy in(44,54,64): put(apple[rng.integers(3)],gx+rng.normal(0,.8),gy+rng.normal(0,.8),ground_z(gx,gy),None,.95+.3*rng.random())
        for x,y,L,s in((-9.3,17.5,oak,.8),(10.8,22,birch,1),(-30,34,oak,1.1),(34,38,oak,1),(0,78,oak,1.2),(-48,-22,oak,1)): put(L[rng.integers(len(L))],x,y,ground_z(x,y),None,s)
        meadow(-70,72,-24,30,lambda x,y:(-6.7<x<7.4 and -13.5<y<21.5) or abs(y-33.5)<3 ,hh=.42,step=1.0)
        meadow(-60,62,37,70,lambda x,y:False,hh=.5,step=1.15)
        pasture(-70,-22.3,-7.5,-22.3);pasture(8.2,-22.3,72,-22.3);pasture(-70,30.2,70,30.2);pasture(-70,36.9,70,36.9)
        for x,y,a in((46,80,.3),(58,92,1.2),(-52,88,.8),(-38,104,2.),(20,110,.2),(74,118,1.)): bale(x,y,a)
        for x,y in((-8.2,2.5),(8.8,3),(-12,-6),(13,-8)): put(shr[rng.integers(3)],x,y,0,None,1)
        far_trees(dict(broad=oak+lind,con=spruce),n=1100,thresh=.75,stray=.05)
    if S=='D':   # Waldrand: the settlement sits against a mixed forest
        village();street(-27);street(33.5,lamps=False)
        beech=[broadleaf(240+i,H=20+2*i,clear=6,crown=4.8,trunk=.32,leaf='leafd',size=1.3,form='round',dens=1.0) for i in range(2)]
        for i in range(520):
            x=rng.uniform(-110,110);y=rng.uniform(40,150)
            if y<46+10*math.sin(x/17)+6*math.sin(x/7.3): continue
            if rng.random()<.62: put(spruce[rng.integers(3)],x,y,ground_z(x,y)-.2,None,.85+.5*rng.random())
            else: put(beech[rng.integers(2)],x,y,ground_z(x,y)-.2,None,.85+.35*rng.random())
        for i in range(170):
            y=rng.uniform(-24,60);x=-rng.uniform(40,120)-6*math.sin(y/9)
            put((spruce if rng.random()<.55 else beech)[rng.integers(2)],x,y,ground_z(x,y)-.2,None,.85+.45*rng.random())
        for i in range(34):
            x=rng.uniform(-100,100);y=41+10*math.sin(x/17)+6*math.sin(x/7.3)+rng.normal(0,1.5);put(birch[rng.integers(3)],x,y,ground_z(x,y),None,.8+.4*rng.random())
            for q in range(3): put(shr[rng.integers(3)],x+rng.normal(0,3),y-2+rng.normal(0,1.5),ground_z(x,y),None,.9+.9*rng.random())
        for x,y,L,s in((-9.8,10,birch,1),(10.5,24,birch,1.1),(-19,28,spruce,.8),(21,30,spruce,.75),(-28,9,birch,1),(31,12,apple,1),(-24,-8,spruce,.6),(14,-15,birch,.9)): put(L[rng.integers(len(L))],x,y,0,None,s)
        hd=[hedgeseg(300+i,H=1.3,W=.8,clipped=False) for i in range(3)]
        for a in((-36,-21.3,-7.2,-21.3),(7.9,-21.3,38,-21.3)): hedge_line(hd,*a)
        meadow(-38,40,36.5,46,lambda x,y:False,hh=.45,step=1.1)
        bins(-9.6,-22.5)
        far_trees(dict(broad=beech+lind,con=spruce),n=2600,thresh=.15,stray=.3,pine=lambda x,y:math.sin(x/61+y/77)>-.35)
    if S=='E':   # Neubaugebiet: a tidy new estate with young planting
        for a in((-15.5,6,.0,10,9,'stucco','slate'),(-13,38.5,0,11,8,'stucco','slate'),(-27.5,20,.0,9,8,'stucco','tile'),(15.5,37.5,0,11.5,8,'stucco','slate'),(19.5,5,0,10,9,'stucco','slate'),(29,24,0,9.5,8.5,'stucco','tile'),(-38,46,0,10,8,'stucco','slate'),(40,48,0,10,8,'stucco','slate'),(-34,-2,0,9,8,'stucco','slate'),(-3,60,0,10,8,'stucco','slate'),(-52,20,0,10,8,'stucco','slate'),(52,14,0,10,8,'stucco','tile'),(-60,44,0,10,8,'stucco','slate'),(62,42,0,10,8,'stucco','slate')):
            neighbour(a[0],a[1],a[2],W=a[3],D=a[4],wall=a[5],roof=a[6])
        street(-27);street(33.5)
        hd=[hedgeseg(300+i,H=.8,W=.5,size=.34) for i in range(3)]
        for a in((-36,-21.4,-16,-21.4),(-12,-21.4,-7.4,-21.4),(16,-21.4,38,-21.4),(-36,27.9,-8,27.9),(8,27.9,38,27.9),(-22,-21,-22,-6),(26,-21,26,-5)): hedge_line(hd,*a)
        gabion(8,-21.4,15,-21.4);gabion(-21.6,-5.5,-21.6,2.5,1.2);gabion(25.6,-4.5,25.6,3,1.2)
        for y,sg in((-27,1),(-27,-1),(33.5,1),(33.5,-1)):
            for x in np.arange(-82,90,9.):
                if abs(x)<4 and y<0 and sg>0: continue
                px,py=x+rng.normal(0,.15),y+sg*3.2;put(young[rng.integers(2)],px,py,0,None,.95+.2*rng.random());stake(px,py)
        for x,y in((-9.8,12),(10.2,16),(-25,-10),(20,-14),(-30,30),(33,34),(-6,46),(8,48)):
            put(young[rng.integers(2)],x,y,0,None,1.1+.3*rng.random());stake(x,y)
        for x,y in((-8.2,-21.8),(8.8,-21.8),(-8,2.5),(8.6,3),(-13,-5),(14,-6),(-19,-21),(23,-21)): put(shr[rng.integers(3)],x,y,0,None,.7+.3*rng.random())
        bins(-14.6,-22.5);bins(21,-22.5)
        far_trees(far,n=1200,thresh=.7,stray=.04)
    maibaum(120,20)
    if S!='D': church(-38,172)
    if S=='D':
        hochsitz(46,40,.4);hochsitz(-44,22,1.9)
    if S=='C': hochsitz(84,70,2.5)
    if VERGE:
        def tuft(nb,name):
            V=[];F=[];C=[]
            for i in range(nb):
                x,y=rng.random()*1.0-.5,rng.random()*.8-.4;a=rng.random()*6.28;h=.07*(.6+.8*rng.random());b=.3*h*rng.random()+.01;w_=.004;dx,dy=math.cos(a),math.sin(a);q=len(V)
                V+=[[x-dy*w_,y+dx*w_,0],[x+dy*w_,y-dx*w_,0],[x+dx*b,y+dy*b,h],[x+dx*b,y+dy*b,h]];c=np.array(lin(('#74863f','#87954b','#647837')[rng.integers(3)])[:3]);C+=[c*.5,c*.5,c*1.2,c*1.2];F.append([q,q+1,q+2,q+3])
            return mesh(name,V,F,'blade',col_=C,link=False)
        ts=[tuft(900,'vt%d'%i) for i in range(3)]
        for vy in VERGE:
            for x in np.arange(-60,75,1.0): inst(ts[rng.integers(3)],(x,vy,.12),0 if rng.random()<.5 else math.pi,1)
