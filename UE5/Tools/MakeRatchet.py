"""Parametric ratchet and socket for the installer's right hand, local cm.
The socket seats at the origin. The moulded grip has a 27.8 mm envelope.
"""
import json
from math import sin, cos
from MakeHead import MODELS, Mesh, TAU


def turning(m, origin, axis, rings, sides=32, phase=0., facets=False, shape=1.):
    # Axial position, radius and colour in profile order. Keep normals
    # discontinuous along the machined flats of the socket and driver.
    for (a, r, color), (b, s, end) in zip(rings, rings[1:]):
        if abs(a-b)+abs(r-s)<.00001:
            continue
        def row(u, radius, tint, j, side):
            t = j*TAU/sides+phase
            normal_t = (side+.5)*TAU/sides+phase if facets else t
            h = max(.001, radius)
            p, n = list(origin), [0., 0., 0.]
            p[axis] += u
            p[(axis+1)%3] += h*cos(t)
            p[(axis+2)%3] += h*sin(t)*shape
            n[axis] = r-s
            n[(axis+1)%3] = (b-a)*cos(normal_t)
            n[(axis+2)%3] = (b-a)*sin(normal_t)/shape
            return m.vertex(p, n, tint, (j/sides, .1*u))
        for j in range(sides):
            m.quad(row(a, r, color, j, j), row(a, r, color, j+1, j),
                   row(b, s, end, j+1, j), row(b, s, end, j, j))


def build():
    alloy = Mesh(27, 'RatchetChrome', 'metal')
    grip = Mesh(28, 'RatchetGrip', 'rubber')
    core = (0.,0.,0.)
    tool = (-3.11,0.,0.)
    steel, rim, graphite, iron = 0x9ca7ad, 0xd5d9d8, 0x373f45, 0x606b71
    blue, dark, stripe = 0x016687, 0x182529, 0xd28a29
    # A chamfered head, swivel ring, stamped insert and spring release.
    turning(alloy, core, 0, [(-3.86,.001,iron),(-3.86,1.52,steel),(-3.81,1.63,rim),
        (-3.72,1.71,steel),(-3.61,1.73,iron),(-2.66,1.73,steel),(-2.53,1.67,rim),
        (-2.47,1.55,steel),(-2.47,.001,iron)],48)
    turning(alloy, core, 0, [(-4.00,.001,graphite),(-4.00,1.22,iron),(-3.96,1.29,graphite),
        (-3.90,1.31,graphite),(-3.89,1.36,rim),(-3.81,1.36,steel)],40)
    turning(alloy, core, 0, [(-4.20,.001,steel),(-4.20,.46,rim),(-4.17,.54,steel),
        (-4.12,.60,iron),(-4.02,.61,graphite),(-4.01,.70,iron),(-3.98,.70,rim)],32)
    for sign in (-1,1):
        p = (0.,-.45,sign*.91)
        turning(alloy, p, 0,[(-4.025,.001,iron),(-4.025,.13,steel),(-4.01,.16,rim),(-3.98,.17,iron)],14)
        turning(alloy, p, 0,[(-4.03,.001,graphite),(-4.03,.077,graphite)],6)
    # The low profile reversing lever is offset toward the handle.
    turning(grip, (0.,1.24,.08), 0,[(-4.13,.001,dark),(-4.13,.34,graphite),
        (-4.07,.42,dark),(-3.79,.42,dark)],22,shape=.83)
    turning(grip, (-4.08,0.,.04), 1,[(1.1,.09,dark),(1.44,.15,graphite),
        (2.10,.13,dark),(2.18,.06,dark)],12,shape=.83)
    turning(alloy, core, 0,[(-2.49,.73,iron),(-2.37,.90,rim),(-2.25,.92,iron),
        (-1.88,.92,iron),(-1.83,.89,steel),(-1.76,.89,graphite),(-1.71,.94,rim),
        (-1.28,.94,steel),(-1.12,.88,steel),(-1.04,.81,iron),(-1.01,.47,graphite)],32)
    turning(alloy, core, 0,[(-1.07,.45,iron),(-.95,.49,steel),(-.13,.49,iron),
        (-.07,.44,rim),(.09,.44,iron),(.09,.001,graphite)],6,facets=True)
    # Forged shaft, rounded shoulders and two slightly dished broad sides.
    turning(alloy, tool, 1,[(.75,1.42,iron),(1.45,1.26,steel),(1.88,.96,rim),
        (2.34,.83,steel),(3.36,.74,steel),(7.20,.81,rim),(8.2,.96,iron)],24,shape=.65)
    turning(grip,tool,1,[(7.75,.76,dark),(7.86,1.10,dark),(7.94,1.25,blue),
        (8.06,1.33,blue),(8.23,1.38,dark),(8.33,1.38,dark),
        (8.46,1.375,blue),(8.88,1.365,blue),(9.31,1.35,dark),(16.96,1.35,dark),
        (17.7,1.38,blue),(18.12,1.32,blue),(18.35,1.17,dark),(18.45,.86,dark),
        (18.45,.001,graphite)],32)
    for p in (8.35,8.57,17.74):
        turning(grip,tool,1,[(p,1.364,dark),(p+.024,1.39,stripe),(p+.14,1.39,stripe),(p+.16,1.365,dark)],32)
    for k in range(13):
        y = 9.56+k*.61
        turning(grip, tool, 1, [(y,1.346,dark),(y+.053,1.39,graphite),
                                (y+.21,1.39,dark),(y+.27,1.346,dark)],24)
    return [alloy,grip]


if __name__ == '__main__':
    data = build()
    (MODELS/'ratchet.json').write_text(json.dumps({'meshes':[m.export() for m in data]},separators=(',', ':'), allow_nan=False)+'\n', encoding='ascii')
    print('Ratchet',sum(len(m.t) for m in data),'triangles')
