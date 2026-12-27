"""Centimetre-scale perennials on the margins of the player's garden.
Real curved silhouettes, no photos of flowers or transparent planes.
UV0.x drives sway from the root to the plume. Run py -3 -B MakeGarden.py.
"""
from math import cos, sin, sqrt
from random import Random
import json
from MakeHead import MODELS, Mesh, TAU, rgb, unit, cross, add, sub, dot, scale, mix, clamp

R = Random(774239)
up = (0.,0.,1.)


def az(a):
    return cos(a), sin(a), 0.


def vtx(m,p,n,c):
    return m.vertex(p,n,c,(clamp(p[2]/100.)**2, p[2]/37.))


def sweep(m,root,axis,side,high,end,wide,c,blade=False):
    """Grooved leaf with a bent midrib and irregular downturned margins."""
    rows = []
    steps = 5 if blade else 4
    for j in range(steps+1):
        v = j/steps
        # A quadratic arc with its tangent available analytically.
        p = add(add(root,scale(axis,v*v if blade else v)),scale(up,high*v+(end-high)*v*v))
        forward = unit(add(scale(axis,2*v if blade else 1.),scale(up,high+2*v*(end-high))))
        normal = unit(cross(forward,side))
        if normal[2]<0:
            normal=scale(normal,-1.)
        w = wide*(.053+((1.-v)**.62 if blade else sin(v*TAU*.5)**.77))
        shade = (.42+.62*v) if blade else (.68+.35*v)
        row=[]
        for t in ((-1,1) if blade else (-1,0,1)):
            rim = add(add(p,scale(side,w*t)),scale(normal,-.18*w*abs(t)))
            ink = scale(c,shade*(1.08 if not t else .94))
            row.append(vtx(m,rim,add(normal,scale(side,t*.23)),ink))
        rows.append(row)
    m.skin(rows)


def stems(m,a,b,r,c):
    n = unit(sub(b,a))
    left = unit(cross(n,(1.,0.,0.)))
    front = unit(cross(n,left))
    rows = []
    for p,w,k in [(a,r, .62),(b,r*.72, 1.)]:
        row=[]
        for i in range(5):
            arm = add(scale(left,cos(i*TAU/4)),scale(front,sin(i*TAU/4)))
            row.append(vtx(m,add(p,scale(arm,w)),arm,scale(c,k)))
        rows.append(row)
    m.skin(rows)


def floret(m,p,n,rad,c):
    left=unit(cross(n,(1.,0.,0.)))
    front=unit(cross(n,left))
    center = vtx(m,p,n,scale(c,.58))
    a=R.random()*TAU
    for j in range(4):
        t=a+j*TAU/4
        axis=add(scale(left,cos(t)),scale(front,sin(t)))
        across=cross(n,axis)
        tip=add(p,add(scale(axis,rad*R.uniform(.84,1.08)),scale(n,.38*rad)))
        rim=[vtx(m,add(tip,scale(across,k*rad)),add(n,scale(across,k*.75)),c) for k in (-.58,.58)]
        m.tri(center,*rim)


def hydrangea():
    m = Mesh(96,'PanicleHydrangea','sprig')
    # A mixture of last year's woody canes and this season's fresh growth.
    for i in range(19):
        h=i/19
        t=i*2.39996
        stem=az(t)
        root=scale(stem, R.uniform(2,7))
        tip=add(scale(stem, 32.*sqrt(h)),scale(up, R.uniform(83,96)-41.*h))
        foot=add(mix(root,tip,.45),scale(stem,3.8))
        stems(m,root,foot,.64,rgb(0x756345))
        stems(m,foot,tip,.41,rgb(0x66723a))
        for j in range(6):
            point=mix(foot,tip,j*.171)
            for s in (-1,1):
                a=t+j*1.52+R.uniform(-.24,.24)+TAU*.25*s
                length=R.uniform(11,17)
                sweep(m,point,scale(az(a),length),az(a+TAU*.25),length*1.34,
                      R.uniform(-2,6),length*.255,rgb(R.choice([0x547439,0x617b31,0x3e612a,0x485d23])))
        # The lower rosettes overlap the tops of the stems. Leave some
        # immature shoots without flowerheads for an asymmetric silhouette.
        if i%4==1:
            continue
        panicle = unit(add(up,scale(stem,R.uniform(.12,.67))))
        summit=add(tip,scale(panicle,R.uniform(14,22)))
        stems(m,tip,summit,.27,rgb(0x768642))
        col=rgb(R.choice([0xede4c2,0xe9ddd1,0xe7d9be,0xd7d899,0xd9c8b7]))
        for j in range(57):
            u=(j+R.random())/57.
            out=az(j*2.39996)
            n=unit(add(out,scale(up,1.7*u-.3)))
            rad=R.uniform(6.,9.)*(1.-u**1.5)**.69
            at=add(mix(tip,summit,u),scale(out,rad))
            floret(m,at,n,R.uniform(1.7,2.77),scale(col,R.uniform(.84,1.09)*(.72+.3*u)))
    return m


def tussock():
    m=Mesh(97,'MeadowGrass','sprig')
    for j in range(236):
        a=j*2.39996
        d=az(a)
        h=R.uniform(0,1)
        p=scale(d,R.uniform(2,13))
        long=R.uniform(56,83)
        end=long*(.74-.64*h)
        c=rgb(R.choice([0x99894a,0x818645,0x6d7833,0x646e32,0xc0ad67]))
        sweep(m,p,scale(d,R.uniform(9,27)*(.36+h)),az(a+TAU*.25),long*1.46,end,
              R.uniform(.39,.86),c,True)
    for j in range(26):
        a=j*2.39996+.71
        d=az(a)
        tip=add(scale(d,R.uniform(7,31)),scale(up,R.uniform(61,95)))
        root=scale(d,6)
        c=rgb(R.choice([0xaf9557,0xccab72,0xaf9867]))
        stems(m,root,tip,.17,c)
        for k in range(5):
            p=add(tip,add(scale(d,.48*k),scale(up,1.7*k)))
            sweep(m,p,scale(az(a+k*2.4),1.27),az(a+k*2.4+TAU*.25),6.,5.,.66,c,True)
    return m


def rosette():
    m=Mesh(98,'Hosta','sprig')
    for j in range(29):
        a=j*2.39996
        k=sqrt(j/29.)
        root=scale(az(a),3.)
        tip=add(scale(az(a),2.+13.*k),scale(up, 23.-16.*k+R.uniform(-2,3)))
        stems(m,root,tip,.24,rgb(0x6e834b))
        c=rgb(R.choice([0x758843,0x789856,0x648248,0x62804b]))
        sweep(m,tip,scale(az(a),R.uniform(16.,23.)),az(a+TAU*.25),
              34.-k*12.,17.-k*20.,R.uniform(6.,9.),c)
    return m


if __name__ == '__main__':
    data=[hydrangea(),tussock(),rosette()]
    for m in data:
        print(m.number,m.name,len(m.t),[round(max(abs(p[i]) for p in m.v),1) for i in range(3)])
        assert all(abs(dot(p[3:6],p[3:6])-1.) < .00004 for p in m.v)
    (MODELS/'garden.json').write_text(json.dumps({'meshes':[m.export() for m in data]},separators=(',', ':'), allow_nan=False)+'\n', encoding='ascii')
