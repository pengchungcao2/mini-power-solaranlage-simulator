"""Rebuild the solar operator's eyelid poses and eye directions.

Use the actual corneal profile from MakeHead, retaining identical boundaries
and curvature across all gaze targets. Positions are in centimetres.
"""
import json
from math import cos, sin, sqrt
from MakeHead import MODELS, Mesh, smooth, mix, rgb, TAU, scale


def surface(side, dx, dz, lift=0.):
    y = 7.735+1.49*sqrt(max(.001, 1-(dx*dx+dz*dz)/(1.76**2)))-.139*dx
    p = (side*(3.28+dx), y+lift, .395+dz*.93)
    n = (side*(dx/1.76+.139), (y-7.735)/1.49, dz/1.65)
    return p, n, (.5+dx/3.5, .5-dz/3.5)


def gaze(number, dx0, dz0):
    # Shift the iris, fading to zero displacement well before the tear duct.
    m = Mesh(number, 'Gaze'+str(number), 'plain')
    rings = [(0.001, 0x141318), (.225, 0x13181b), (.247, 0x373c32),
             (.35, 0x635739), (.488, 0x506355), (.555, 0x2d4346),
             (.592, 0x1d343b), (.625, 0xb7aea2), (.82, 0xd1c4b4),
             (1.14, 0xd4c4b8), (1.41, 0xb89383), (1.64, 0x925852),
             (1.74, 0x83514c)]
    for s in (-1, 1):
        rows = []
        for i, (r, color) in enumerate(rings):
            row = []
            offset = 1.-smooth(.60, 1.49, r)
            for k in range(33):
                t = k*TAU/32
                dx, dz = cos(t)*r+dx0*s*offset, sin(t)*r+dz0*offset
                p, n, uv = surface(s, dx, dz)
                contrast = 1.+(.16*sin(17*t)+.18*cos(9*t))*(2 < i < 6)
                c = scale(rgb(color), contrast*(1.-.26*smooth(.0, .66, dz)))
                if i == 2 and k == (11 if s == -1 else 5):
                    c = rgb(0xdfebe1)
                row.append(m.vertex(p, n, c, uv))
            rows.append(row)
        m.skin(rows)
    return m


def blink(level):
    m = Mesh(46+level, 'Lids'+str(level), 'skin')
    # The upper lid sweeps over the cornea. The lower rim lifts only
    # slightly. At full closure both meet at the same curved lash line.
    close = level/5
    for s in (-1, 1):
        for top in (True, False):
            rows = []
            for j in range(8):
                v = j/7
                row = []
                for i in range(33):
                    u = i/32
                    x = -1.26+2.82*u
                    bell = sin(u*TAU*.5)
                    seam = -.15-.173*bell+.11*(u-.5)
                    opened = (.14+.36*bell) if top else (-.22-.34*bell)
                    rim = opened+(seam-opened)*close
                    z = rim*(1.-v)+(.85 if top else -.71)*v
                    p, n, uv = surface(s, x, z, .028+.047*bell*v-.16*v**3)
                    warm = mix(rgb(0x9a5d4f), rgb(0xc48565), min(1., v*1.72))
                    if j == 0:
                        warm = rgb(0x492c24) if top else rgb(0x834739)
                    row.append(m.vertex(p, n, warm, uv))
                rows.append(row)
            m.skin(rows)
    return m


if __name__ == '__main__':
    meshes = [blink(i+1) for i in range(5)]
    for k, point in enumerate([(-.22, .025), (-.11, .0), (.11, .0), (.22, .025), (.0, -.107)]):
        meshes.append(gaze(52+k, *point))
    out = {'meshes':[m.export() for m in meshes]}
    (MODELS/'gaze.json').write_text(json.dumps(out, separators=(',', ':'), allow_nan=False)+'\n', encoding='ascii')
    print(len(meshes), 'expressions', sum(len(m.t) for m in meshes), 'triangles')
