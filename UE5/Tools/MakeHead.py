"""Rebuild the freight operator's head in centimetres, +Y forward and +Z up.

Run python Tools/MakeHead.py from UE5. No dependencies or network required.
--refresh-base is optional. It recreates the cropped source OBJ from selected
CC0 geometry and facial morphs at a fixed upstream revision. No MPFB program
code is included or required. See the OBJ header for upstream attribution.
"""

import argparse
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import gzip
import hashlib
import json
from math import atan2, cos, exp, pi, sin, sqrt
from pathlib import Path
from random import Random
from urllib.request import urlopen


MODELS = Path(__file__).resolve().parents[1] / "SourceArt" / "Models"
BASE = MODELS / "head-adult.obj"
REV = "30c159e4632ce72a6c0c6ec9650987cf432608cc"
REPO = "makehumancommunity/mpfb2"
CHECKSUM = "88e324f3b12a5b2d55784e0eca105e2b1f50e2cf90b3bd23e2da8088018a1725"
MORPHS = {
    "macrodetails/caucasian-male-young": .72,
    "macrodetails/caucasian-male-old": .28,
    "head/head-square": .23,
    "chin/chin-bones-incr": .22,
    "chin/chin-cleft-incr": .14,
    "chin/chin-width-incr": .10,
    "mouth/mouth-angles-up": .12,
    "nose/nose-curve-convex": .12,
    "eyebrows/eyebrows-trans-forward": .17,
    "cheek/r-cheek-bones-incr": .15,
    "cheek/l-cheek-bones-incr": .15,
    "head/head-age-incr": .13,
}


def add(a, b):
    return tuple(i+j for i, j in zip(a, b))


def sub(a, b):
    return tuple(i-j for i, j in zip(a, b))


def scale(a, k):
    return tuple(i*k for i in a)


def dot(a, b):
    return sum(i*j for i, j in zip(a, b))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def unit(v):
    return scale(v, 1 / max(1e-20, sqrt(dot(v, v))))


def mean(vs):
    return tuple(sum(axis) / len(axis) for axis in zip(*vs))


def clamp(x):
    return min(1., max(0., x))


def smooth(a, b, x):
    t = clamp((x-a)/(b-a))
    return t*t*(3-2*t)


def mix(a, b, t):
    return tuple(i+(j-i)*t for i, j in zip(a, b))


def read_obj(text):
    verts, groups, group = [], defaultdict(list), "body"
    for row in text.splitlines():
        if row.startswith("g "):
            group = row[2:]
        elif row.startswith("v "):
            verts.append(tuple(map(float, row.split()[1:])))
        elif row.startswith("f "):
            groups[group].append(tuple(int(t.split("/")[0])-1 for t in row.split()[1:]))
    return verts, groups


def refresh_base():
    def fetch(path):
        url = f"https://raw.githubusercontent.com/{REPO}/{REV}/src/mpfb/data/{path}"
        with urlopen(url, timeout=30) as stream:
            return stream.read()

    files = ["3dobjs/base.obj"] + [f"targets/{name}.target.gz" for name in MORPHS]
    with ThreadPoolExecutor(5) as pool:
        chunks = list(pool.map(fetch, files))
    if hashlib.sha256(b"".join(chunks)).hexdigest() != CHECKSUM:
        raise ValueError("Unexpected upstream source data")
    verts, groups = read_obj(chunks[0].decode("utf-8-sig"))
    for chunk, weight in zip(chunks[1:], MORPHS.values()):
        for line in gzip.decompress(chunk).decode("utf-8-sig").splitlines():
            if line and not line.startswith("#"):
                i, x, y, z = line.split()
                delta = (float(x), float(y), float(z))
                verts[int(i)] = add(verts[int(i)], scale(delta, weight))
    eyes = groups["joint-l-eye"] + groups["joint-r-eye"]
    centre = mean(verts[i] for i in sorted({i for face in eyes for i in face}))
    points = []
    for p in verts:
        x, y, z = sub(p, centre)
        # A low taper embeds the neck in the operator's animated collar.
        x, y, z = -10.95*x, 10.45*z+7.69, 10.20*y+.60
        t = smooth(-9., -13.1, z) * smooth(7.5, 3.2, y)
        points.append((x*(1-.38*t), y*(1-.45*t)-1.10*t, z))
    faces = [f for f in groups["body"] if min(points[i][2] for i in f) > -14.55]
    indices = sorted({i for f in faces for i in f})
    remap = {i: j+1 for j, i in enumerate(indices)}
    out = [
        "# Modified adult head only. Units cm, +Y forward, +Z up.",
        "# CC0 1.0 Universal | MakeHuman Community, MPFB2 base and targets",
        "# Original base mesh credits: Data Collection AB, Joel Palmius, Jonas Hauquier.",
        f"# https://github.com/{REPO}/blob/{REV}/LICENSE.md",
        f"# https://github.com/{REPO}/blob/{REV}/LICENSE.ASSETS.md",
        f"# https://github.com/{REPO}/tree/{REV}/src/mpfb/data",
        "# Target weights and deterministic build in Tools/MakeHead.py",
        "g body",
    ]
    out.extend("v %.6f %.6f %.6f" % points[i] for i in indices)
    out.extend("f " + " ".join(str(remap[i]) for i in f) for f in faces)
    BASE.parent.mkdir(exist_ok=True, parents=True)
    BASE.write_text("\n".join(out)+"\n", encoding="ascii")



TAU = 2*pi
UP = (0., 0., 1.)
FWD = (0., 1., 0.)
RIGHT = (1., 0., 0.)


def rgb(code):
    return code >> 16, (code >> 8) & 255, code & 255


class Mesh:
    def __init__(self, number, name, finish):
        self.number, self.name, self.finish = number, name, finish
        self.v, self.t = [], []

    def vertex(self, p, n, c, uv):
        color = rgb(c) if isinstance(c, int) else c
        v = tuple(round(q, 5) for q in (*p, *unit(n), *uv))
        self.v.append(v + tuple(min(255, max(0, round(ch))) for ch in color))
        return len(self.v)-1

    def tri(self, a, b, c):
        p, q, r = (self.v[i] for i in (a, b, c))
        face = cross(sub(q[:3], p[:3]), sub(r[:3], p[:3]))
        if dot(face, face) < 1e-14:
            return
        d = add(add(p[3:6], q[3:6]), r[3:6])
        self.t.append((a, c, b) if dot(face, d) < 0 else (a, b, c))

    def quad(self, a, b, c, d):
        self.tri(a, b, c)
        self.tri(a, c, d)

    def skin(self, rows):
        for a, b in zip(rows, rows[1:]):
            for i in range(len(a)-1):
                self.quad(a[i], a[i+1], b[i+1], b[i])

    def export(self):
        return dict(id=self.number, name=self.name, finish=self.finish,
                    vertices=self.v, triangles=self.t)


def edge(i, j):
    return (i, j) if i < j else (j, i)


def smooth_face(points, quads):
    # Adaptive Catmull-Clark. Share edge samples across the transition from
    # large scalp/cheek polygons to the fine loops around the nose and lips.
    centers = [mean(points[i] for i in f) for f in quads]
    touching = defaultdict(list)
    adjacent = defaultdict(list)
    for k, f in enumerate(quads):
        for i, j in zip(f, f[1:]+f[:1]):
            touching[edge(i, j)].append(centers[k])
            adjacent[i].append((j, k))
    verts = list(points)
    for i, p in enumerate(points):
        adj = adjacent[i]
        n = len(adj)
        if n > 2:
            cent = mean(centers[k] for _, k in adj)
            ring = mean(points[j] for j, _ in adj)
            cc = add(p, scale(sub(add(cent, ring), scale(p, 2)), 1/n))
            verts[i] = mix(p, cc, .84)
    splits = {}
    for (i, j), near in touching.items():
        v = sub(points[i], points[j])
        if dot(v, v) > .54**2:
            splits[i, j] = len(verts)
            verts.append(mean([points[i], points[j]]+near))
    tris = []
    for fc, f in zip(centers, quads):
        loop = []
        for i, j in zip(f, f[1:]+f[:1]):
            loop.append(i)
            e = edge(i, j)
            if e in splits:
                loop.append(splits[e])
        if len(loop) == 4:
            a, b, c, d = loop
            ac, bd = sub(verts[a], verts[c]), sub(verts[b], verts[d])
            if dot(ac, ac) > dot(bd, bd):
                a, b, c, d = b, c, d, a
            tris.extend([(a, b, c), (a, c, d)])
        else:
            mid = len(verts)
            verts.append(fc)
            tris.extend((i, j, mid) for i, j in zip(loop, loop[1:]+loop[:1]))
    normals = [(0., 0., 0.)]*len(verts)
    neighbours = [set() for _ in verts]
    for a, b, c in tris:
        normal = cross(sub(verts[b], verts[a]), sub(verts[c], verts[a]))
        for i, j, k in ((a, b, c), (b, c, a), (c, a, b)):
            normals[i] = add(normals[i], normal)
            neighbours[i].update((j, k))
    normals = list(map(unit, normals))
    cavity = []
    for i, p in enumerate(verts):
        rays = [unit(sub(verts[j], p)) for j in sorted(neighbours[i])]
        cavity.append(clamp(dot(normals[i], mean(rays))*2.45))
    return trim_neck(verts, normals, cavity, tris)


def trim_neck(verts, normals, cavity, tris):
    """Clip the irregular shoulder loops, then round the stump inside the moving neck."""
    z0 = -11.81
    points, ns, ao, faces = [], [], [], []
    index = {}

    def vertex(key, p, n, shade):
        if key not in index:
            index[key] = len(points)
            points.append(p)
            ns.append(n)
            ao.append(shade)
        return index[key]

    for tri in tris:
        ring, cut = [], []
        for i, j in zip(tri, tri[1:]+tri[:1]):
            a, b = verts[i], verts[j]
            if a[2] >= z0:
                ring.append(vertex(i, a, normals[i], cavity[i]))
            if (a[2] < z0) != (b[2] < z0):
                t = (z0-a[2])/(b[2]-a[2])
                p = mix(a, b, t)
                k = vertex(edge(i, j), p, unit(mix(normals[i], normals[j], t)), 0.)
                ring.append(k)
                cut.append(k)
        for j in range(2, len(ring)):
            faces.append((ring[0], ring[j-1], ring[j]))
        if len(cut) != 2:
            continue
        start = (0., -1.95, z0)
        bottom = (0., -1.95, -13.46)
        down = (0., 0., -1.)
        cap = vertex("base", bottom, down, .15)
        a, b = cut
        for step, (r, z) in enumerate(((.86, -12.64), (.55, -13.19))):
            ids = []
            for i in cut:
                p = mix(start, points[i], r)
                normal = unit(mix(ns[i], down, .45+.32*step))
                ids.append(vertex(("rim", i, step), (p[0], p[1], z), normal, .1))
            c, d = ids
            faces.extend(((a, b, d), (a, d, c)))
            a, b = c, d
        faces.append((a, b, cap))
    return points, ns, ao, faces


def hairline(p):
    # The retroussé temples descend in front of the ear. Keep the entire
    # helix uncovered and taper to a low curved nape behind it.
    x, y, z = p
    if y > 3.2:
        return z-(2.0+4.0*smooth(3.2, 6.1, y)+.7*smooth(7., 10., y))
    if y > .93:
        return z-(-2.28+4.28*smooth(2.07, 3.2, y)+3.9*smooth(1.7, .93, y))
    cutoff = 1.65-6.85*smooth(-1.92, -4.4, y)-.68*smooth(-4.4, -7.3, y)
    return z-cutoff


def beard(p):
    x, y, z = abs(p[0]), p[1], p[2]
    # Fade down the sideburn into the cheek and follow the jaw to the chin.
    edge_z = -6.67 + 5.51*smooth(9.7, 1.5, y)+.16*sin(x*3.7+y*1.1)
    side = smooth(-.75, 1.65, y)*smooth(9.62, 7.28, y)
    jaw = smooth(edge_z+1.71, edge_z-1.47, z)*side
    chin = smooth(-10.2, -8., z) * smooth(-6.48, -7.3, z) * smooth(2., 4.1, y)
    chin += smooth(-8.1, -8.98, z)*smooth(1., 3., y)
    lip = smooth(3.3, 2.45, x)*smooth(8.7, 9.65, y)
    upper = smooth(-4.65-.13*x, -5.35-.13*x, z)*smooth(-6.15-.18*x, -5.70-.18*x, z)
    upper *= lip*(.48+.52*smooth(0., .48, x))
    corners = smooth(1.86, 3.12, x)*smooth(4.94, 2.98, x)*smooth(7.27, 8.93, y)
    corners *= smooth(-4.95, -7.02, z)
    clean = smooth(3.2, 2.25, x)*smooth(-8.52+.19*x, -7.45+.2*x, z)
    return clamp(max(jaw, chin, corners)*(1.-clean)+.84*upper)*smooth(-11.89, -9.42, z)


def complexion(p, n, ao):
    x, y, z = abs(p[0]), p[1], p[2]
    color = mix(rgb(0xa06e57), rgb(0xc68a67), smooth(-11., -4., z)*.78)
    ear = smooth(6.7, 8., x)*smooth(2., .45, y)*smooth(-3.2, -1.5, y)*smooth(2., .4, z)
    cheeks = exp(-((x-4.85)/2.16)**2-((z+2.55)/2.48)**2)*smooth(5., 8., y)
    nose = smooth(10.3, 12.2, y)*exp(-((z+3.45)/1.17)**2)
    color = mix(color, rgb(0xc87861), .72*ear+.59*cheeks+.63*nose)
    if y > 5.6:
        socket = exp(-((x-3.37)/1.98)**2-((z-.64)/1.38)**2)
        color = mix(color, rgb(0x865147), socket*.78)
        lip = smooth(2.97, 1.96, x)*smooth(-5.68-.14*x, -6.11-.12*x, z)
        lip *= smooth(-7.93+.26*x, -7.48+.23*x, z)
        color = mix(color, rgb(0x964e42 if z > -6.65 else 0xb66556), lip*.88)
        crease = exp(-((z+6.65-.029*x)/.206)**2)*smooth(3.08, 2.4, x)
        color = mix(color, rgb(0x5b2b26), crease)
        if 8.4 < y < 11.6 and -.05 < x < 2.:
            nostril = exp(-((x-1.10)/.55)**2-((z+4.18)/.40)**2)
            color = mix(color, rgb(0x481e19), clamp(nostril*1.72))
        oral = smooth(10.1-.12*x*x, 9.4-.12*x*x, y)*smooth(3., 2.35, x)
        oral *= smooth(-8., -7.57, z)*smooth(-5.30, -5.88, z)
        color = mix(color, rgb(0x47211d), oral)
    hair = smooth(-.61, .15, hairline(p))
    color = mix(color, rgb(0x4e3c30), hair)
    color = mix(color, rgb(0x483a35), beard(p)*(.62+.048*sin(y*17+x*24)*sin(z*16)))
    # Local occlusion in the folds of the ear, the nostrils and mouth.
    shadow = (1.-.68*ao)*(1.-.255*smooth(1.42, 4.38, z))
    if y > 5.2:
        # Age lines below the eye socket and the nasolabial fold.
        brow_crease = exp(-((z+.43+.056*(x-3.1)**2)/.14)**2-((x-3.5)/1.53)**2)
        nasolabial = exp(-((x-1.92+.40*(z+4.08))/.225)**2-((z+5.68)/1.73)**2)
        shadow *= 1.-.118*brow_crease-.104*nasolabial
        cheek = exp(-((x-4.9)/2.0)**2-((z+2.55)/1.65)**2)
        shadow *= 1.+.037*cheek*(sin(x*21.43)*cos(z*18.62))
    shadow *= 1.-.14*smooth(-.2, -.94, n[2])
    return scale(color, shadow)


def face_and_hair(face, hair):
    v, g = read_obj(BASE.read_text(encoding="ascii"))
    points, normals, cavities, tris = smooth_face(v, g["body"])
    rng = Random(107)
    for p, n, ao in zip(points, normals, cavities):
        x, y, z = p
        uv = (.5+atan2(x, y)/TAU, (12.-z)/27.)
        face.vertex(p, n, scale(complexion(p, n, ao), rng.uniform(.966, 1.033)), uv)
    locks = {}
    for tri in tris:
        face.tri(*tri)
        new = []
        for i in tri:
            p, n = points[i], normals[i]
            w = smooth(-.02, .97, hairline(p))
            if w and i not in locks:
                q = add(p, scale(n, -.053+w*(.34+.055*sin(p[1]*6+p[2]*2))))
                c = mix(rgb(0x302722), rgb(0x625448), rng.uniform(.12, .43))
                locks[i] = hair.vertex(q, n, c, face.v[i][6:8])
            new.append(locks.get(i))
        if None not in new:
            hair.tri(*new)
        # Sparse tapered strokes sit on the jaw surface, including its
        # underside. Preserve the surface normal so distant highlights stay soft.
        a, b, c = (points[i] for i in tri)
        m = mean((a, b, c))
        if m[2] > -.75 or m[1] < .1 or beard(m) < .02:
            continue
        normal = cross(sub(b, a), sub(c, a))
        area = sqrt(dot(normal, normal))*.5
        for _ in range(int(area*14.2+rng.random())):
            t, u = rng.random(), rng.random()
            if t+u > 1:
                t, u = 1-t, 1-u
            p = add(a, add(scale(sub(b, a), t), scale(sub(c, a), u)))
            if rng.random() > beard(p):
                continue
            n = unit(normal)
            lateral = unit(cross(n, UP))
            fall = unit(cross(n, lateral))
            l = rng.uniform(.042, .132)
            root = add(p, scale(n, .009))
            tip = add(root, add(scale(n, l*.53), scale(fall, l)))
            tip = add(tip, scale(lateral, rng.uniform(-.041, .041)))
            color = rng.choice((0x503b30, 0x3e3029, 0x5f4e3f, 0x776451, 0x907862))
            width = scale(lateral, rng.uniform(.013, .028))
            hair.tri(hair.vertex(add(root, width), n, color, (0, 0)),
                     hair.vertex(sub(root, width), n, color, (1, 0)),
                     hair.vertex(tip, n, color, (.5, 1)))
    # Shadow the back of the narrow opening between the lips.
    def inner_mouth(u, v):
        x = (u-.5)*5.5
        return x, 9.89-.126*x*x, -6.68+.03*abs(x)+.64*(v-.5)
    patch(face, 16, 2, inner_mouth, FWD, 0x351b19)
    return points, tris


def tube(mesh, path, color, axis=UP, sides=8, loop=False):
    """Sweep an oval or flat rounded section through centre, radius, height triples."""
    rows = []
    end = len(path)-1
    for i, (p, r, h) in enumerate(path):
        before = path[(i-1) % len(path) if loop else max(0, i-1)][0]
        after = path[(i+1) % len(path) if loop else min(end, i+1)][0]
        tangent = unit(sub(after, before))
        across = unit(cross(tangent, axis))
        vertical = unit(cross(across, tangent))
        row = []
        for j in range(sides+1):
            t = TAU*j/sides
            u, v = cos(t), sin(t)
            q = add(p, add(scale(across, u*r), scale(vertical, v*h)))
            n = add(scale(across, u/r), scale(vertical, v/h))
            c = color(i, u, v) if callable(color) else color
            row.append(mesh.vertex(q, n, c, (i/len(path), j/sides)))
        rows.append(row)
        if not loop and i in (0, end):
            normal = tangent if i == end else scale(tangent, -1.)
            c = color(i, 0, 0) if callable(color) else color
            mid = mesh.vertex(p, normal, c, (.5, .5))
            ring = [mesh.vertex(mesh.v[a][:3], normal, c,
                                (.5+.5*cos(TAU*j/sides), .5+.5*sin(TAU*j/sides)))
                    for j, a in enumerate(row)]
            for a, b in zip(ring, ring[1:]):
                mesh.tri(mid, a, b)
    if loop:
        rows.append(rows[0])
    mesh.skin(rows)


def front_y(points, tris, x, z):
    # Short forward projection onto the face for eyebrows and temple fittings.
    depth = -20.
    for i, j, k in tris:
        a, b, c = points[i], points[j], points[k]
        if not min(a[0], b[0], c[0]) <= x <= max(a[0], b[0], c[0]):
            continue
        if not min(a[2], b[2], c[2]) <= z <= max(a[2], b[2], c[2]):
            continue
        dx, dz = x-a[0], z-a[2]
        u, v = sub(b, a), sub(c, a)
        det = u[0]*v[2]-u[2]*v[0]
        if abs(det) < 1e-8:
            continue
        s, t = (dx*v[2]-dz*v[0])/det, (dz*u[0]-dx*u[2])/det
        if min(s, t, 1-s-t) >= -1e-6:
            depth = max(depth, a[1]+u[1]*s+v[1]*t)
    return depth


def eyes_and_brows(eyes, hair, points, tris):
    # The upper and lower lids are part of the continuous facial mesh. A
    # convex eye surface, iris, limbal border and pupil fit inside each orbit.
    rings = [
        (.001, 0x141318), (.235, 0x11151c), (.258, 0x333426),
        (.35, 0x645f41), (.49, 0x506355), (.563, 0x283e40),
        (.602, 0x1d343b), (.63, 0xb7aea2), (.82, 0xd1c4b4),
        (1.14, 0xd4c4b8), (1.41, 0xb89383), (1.64, 0x925852),
        (1.74, 0x83514c)]
    for sign in (-1, 1):
        rows = []
        for index, (r, color) in enumerate(rings):
            row = []
            for j in range(33):
                t = TAU*j/32
                dx, dz = cos(t)*r, sin(t)*r
                y = 7.735+1.49*sqrt(max(.001, 1-(r/1.76)**2))-.139*dx
                p = (sign*(3.28+dx), y, .395+dz*.93)
                n = (sign*(dx/1.76+.139), (y-7.735)/1.49, dz/1.65)
                contrast = 1.+(.16*sin(17*t)+.18*cos(9*t))*(2 < index < 6)
                c = scale(rgb(color), contrast*(1.-.26*smooth(.0, .66, dz)))
                if index == 2 and (j == 11 if sign == -1 else j == 5):
                    c = rgb(0xdfebe1)
                row.append(eyes.vertex(p, n, c, (.5+dx/3.5, .5-dz/3.5)))
            rows.append(row)
        eyes.skin(rows)
        path = []
        for j in range(20):
            t = j/19
            x = sign*(1.16+4.49*t)
            z = 2.03+.49*sin(pi*t)-.40*t+.39*t*t-.40*t**5
            w = .06+.34*(1.-t)**.53*smooth(-.12, .14, t)
            path.append(((x, front_y(points, tris, x, z)+.01, z), w*.56, w))
        tube(hair, path, lambda i, u, v: 0x4b372a if v < .6 else 0x695341)


def glasses(frame, lens):
    def curve(x, z):
        return 11.48-.050*x*x-.000736*x**4-.039*(z-.64)**2

    def contour(t):
        # Curved wraparound shield with a raised nose cutout, low cheek rim
        # and a wide outer corner above the hinge to protect the temple.
        u, v = cos(t), sin(t)
        x = 4.0+3.45*(1 if u >= 0 else -1)*abs(u)**.60
        z = .35+1.85*(1 if v >= 0 else -1)*abs(v)**.59
        x += .79*smooth(1.0, -1.32, z)*smooth(2.6, .3, x)
        x -= .31*smooth(.9, -1.44, z)*smooth(5., 8., x)
        z += .14*smooth(2., 4.9, x)-.53*smooth(5.4, 7.86, x)
        return x, z

    for side in (-1, 1):
        rows = []
        sections = 48
        for ridx in range(9):
            r = max(.001, ridx/8)
            row = []
            for j in range(sections+1):
                u, v = contour(TAU*j/sections)
                x = side*(4.0+(u-4.0)*r)
                z = .4+(v-.4)*r
                p = (x, curve(x, z), z)
                n = (.100*x+.002944*x**3, 1., .078*(z-.64))
                c = mix(rgb(0x65777b), rgb(0x2d3e48), smooth(-.75, 2.14, z))
                row.append(lens.vertex(p, n, c, ((x+8.)/16., (2.8-z)/4.5)))
            rows.append(row)
        lens.skin(rows)
        rim = []
        for j in range(sections):
            x, z = contour(TAU*j/sections)
            top = smooth(.92, 1.94, z)
            width = .071+.103*top+.047*smooth(6., 7.3, x)
            rim.append(((side*x, curve(x, z), z), width, width*1.04))
        tube(frame, rim, 0x222d36, FWD, 8, True)

        # The upper band becomes a two-material temple arm; the end hooks
        # angle down behind the ear, below the helmet suspension.
        x0, z0 = contour(TAU*3/sections)
        arm = [
            (x0, curve(x0, z0), z0, .19, .33), (7.52, 6.12, 1.07, .23, .42),
            (7.67, 5.55, 1.20, .24, .47), (7.76, 4.68, 1.32, .21, .41),
            (7.86, 3.40, 1.41, .16, .35), (7.96, 1.67, 1.49, .17, .31),
            (7.954, .10, 1.46, .17, .26), (7.89, -1.05, 1.43, .17, .24),
            (7.73, -2.04, 1.03, .17, .28), (7.62, -2.58, .42, .16, .25),
            (7.48, -3.1, -.51, .11, .16)]
        tube(frame, [((side*x, y, z), r, h) for x, y, z, r, h in arm], 0x19232b)
        line = [((side*(x+r*.98), y, z+.032), .041, .16 if 1 < i < 4 else .06)
                for i, (x, y, z, r, h) in enumerate(arm[:6])]
        tube(frame, line, 0xf1ad37, UP, 6)
        tube(frame, [((side*7.70, 6.11, 1.08), .145, .145),
                     ((side*7.83, 6.11, 1.08), .13, .13)], 0x78838a)
        # Thin supports return to silicone pads on the nasal sidewall.
        # Keep them distinct from the bridge and clear of the far iris.
        xb, zb = contour(pi-TAU/sections)
        tube(frame, [((side*xb, curve(xb, zb), zb), .098, .103),
                     ((side*.56, 10.84, .56), .081, .084),
                     ((side*.65, 10.38, .25), .082, .093),
                     ((side*.72, 10.21, .03), .081, .096)], 0x37434a, RIGHT)
        tube(frame, [((side*.704, 10.14, .14), .078, .094),
                     ((side*.80, 10.23, -.09), .132, .134),
                     ((side*.908, 10.33, -.415), .145, .147),
                     ((side*.986, 10.43, -.771), .107, .119),
                     ((side*1.05, 10.46, -.876), .058, .078)], 0x716964, RIGHT)
    xb, zb = contour(pi-TAU*3/sections)
    path = [((xb*t, curve(xb*t, zb), zb+.191*(1.-t*t)), .157, .14)
            for t in (-1., -.72, -.4, 0., .4, .72, 1.)]
    tube(frame, path, 0x1a232b)


def patch(mesh, steps, rows, position, outside, paint):
    grid = []
    for j in range(rows+1):
        v = j/rows
        line = []
        for i in range(steps+1):
            u = i/steps
            p = position(u, v)
            d = .00001
            du = sub(position(min(1., u+d), v), position(max(0., u-d), v))
            dv = sub(position(u, min(1., v+d)), position(u, max(0., v-d)))
            n = cross(du, dv)
            ref = outside(p) if callable(outside) else outside
            if dot(n, ref) < 0:
                n = scale(n, -1.)
            if dot(n, n) < 1.e-26:
                n = ref
            c = paint(u, v) if callable(paint) else paint
            line.append(mesh.vertex(p, n, c, (u, v)))
        grid.append(line)
    mesh.skin(grid)


def hardhat(shell, fittings):
    # A raked oval shell, three longitudinal stiffening beads, raised gutter
    # and a short swept peak. The underside is visible from a low camera.
    rx, ry, rz = 10.08, 12.02, 10.39
    yellow, bright, amber = 0xffb320, 0xffc33c, 0xe48d14

    def dome(x, y, z):
        return rx*x, .06+ry*y, 4.12+.72*y+rz*z

    def outward(p):
        return sub(p, (0., .06, 3.95))

    def radial(p):
        return p[0], p[1]-.06, 0.

    def roof(u, v):
        t, a = TAU*u, .5*pi*v
        return dome(sin(t)*cos(a), cos(t)*cos(a), sin(a))

    patch(shell, 64, 17, roof, outward, yellow)
    for center, width, height, end in [(0., .195, .93, 1.24),
                                       (-.46, .087, .46, 1.03),
                                       (.46, .087, .46, 1.03)]:
        def bead(u, v):
            s = (u-.5)*2.
            t = (v-.5)*2.*end-.13
            a = center+s*width
            x, y, z = sin(a), cos(a)*sin(t), cos(a)*cos(t)
            q = dome(x, y, z)
            radial_dist = (1.-smooth(.61, 1., abs(s)))*(1.-smooth(.80, 1., abs(2*v-1)))
            return add(q, scale(unit((x, y, z)), radial_dist*height-.085))
        patch(shell, 10, 28, bead, outward, yellow)

    def peak(u, v):
        t = TAU*u
        front = smooth(.34, 1., cos(t))
        x = sin(t)*(rx+.88*v+.39*front*v)
        y = .06+cos(t)*(ry+.95*v)+4.06*front*v
        z = 4.12+.72*cos(t)-.21*v-.32*front*v
        return x, y, z

    patch(shell, 80, 3, peak, UP, yellow)
    patch(shell, 80, 2, lambda u, v: sub(peak(u, v), (0., 0., .31)),
          (0., 0., -1.), 0xc97414)
    patch(shell, 80, 1, lambda u, v: sub(peak(u, 1.), (0., 0., .31*v)), radial, amber)
    lip = [(sub(peak(j/80, 1.), (0., 0., .04)), .13, .15) for j in range(80)]
    tube(shell, lip, bright, UP, 8, True)
    seam = [(roof(j/64, .024), .15, .12) for j in range(64)]
    tube(shell, seam, 0xf6a318, UP, 6, True)

    # Recessed side vents. The outer edge rolls down to a shadowed insert.
    for sign in (-1, 1):
        for offset in (-4.65, -2.72, -.79, 1.14):
            def slot(u, v):
                t = u*TAU
                ry0 = cos(t)
                rz0 = sin(t)
                s = v
                z = 4.90+1.23*rz0*s
                y = offset+.43*ry0*s-.52*rz0*s
                x = rx*sqrt(max(.001, 1.-(y/ry)**2-(z/rz)**2))
                h = .07+.125*smooth(.42, .86, v)-.25*smooth(.86, 1., v)
                return sign*(x+h), y+.06, 4.12+z+.72*y/ry
            def insert(u, v):
                return 0x493326 if v < .66 else (amber if v < .85 else bright)
            patch(shell, 20, 6, slot, (sign, 0., 0.), insert)
        # Universal attachment socket at the side of the rim.
        path = [((sign*(9.97+.16*cos(y*.68)), y, 4.44+.05*y),
                 .34, .68 if abs(y) < 1.7 else .24) for y in (-2., -1.65, 0., 1.65, 2.)]
        tube(shell, path, yellow, UP, 8)
        tube(fittings, [((sign*10.36, y, 4.37+.05*y), .1, .235)
                        for y in (-1.46, 0., 1.46)], 0x25292e, UP, 6)

    def band(u, v):
        t = TAU*u
        f = cos(t)
        z = 4.12+.72*f-(1.-v)*(1.57+2.36*smooth(-.23, -1., f))
        return 9.02*sin(t), .05+(11.11+.42*smooth(.0, .8, f))*f, z

    patch(fittings, 64, 2, band, radial, 0x262b30)
    patch(fittings, 64, 1, lambda u, v: mix(band(u, 1.), peak(u, 0.), v),
          (0., 0., -1.), 0x2a2520)
    patch(fittings, 64, 1, lambda u, v: mix(band(u, 0.), scale(band(u, 0.), .82), v),
          (0., 0., -1.), 0x1e2326)
    # Ridged rear size adjuster and centre cap.
    tube(fittings, [((0., y, .94), r, r) for y, r in (
        (-10.72, 1.73), (-11.51, 1.76), (-11.64, 1.61), (-12.08, 1.57),
        (-12.22, 1.36))], 0x20262c, UP, 32)
    tube(fittings, [((0., -12.21, .94), .99, .99), ((0., -12.35, .94), .92, .92)],
         0x3e4547, UP, 24)
    for j in range(18):
        t = TAU*j/18
        path = [((1.59*sin(t), y, .94+1.59*cos(t)), .081, .081)
                for y in (-11.41, -12.03)]
        tube(fittings, path, 0x343b43, UP, 5)


def build():
    face = Mesh(40, "HeadFace", "skin")
    hair = Mesh(41, "HeadHair", "cloth")
    frame = Mesh(42, "HeadFrame", "rubber")
    lens = Mesh(43, "HeadLens", "lens")
    shell = Mesh(44, "HeadHelmet", "plain")
    harness = Mesh(45, "HeadHarness", "rubber")
    eyes = Mesh(46, "HeadEyes", "plain")
    points, tris = face_and_hair(face, hair)
    eyes_and_brows(eyes, hair, points, tris)
    glasses(frame, lens)
    hardhat(shell, harness)
    meshes = [face, hair, frame, lens, shell, harness, eyes]
    count = 0
    for m in meshes:
        assert all(abs(dot(p[3:6], p[3:6])-1.) < 3e-5 for p in m.v), m.name
        count += len(m.t)
        print(m.number, m.name, len(m.v), "vertices", len(m.t), "triangles")
    assert count < 50000, count
    print("Total", count, "triangles")
    return {"meshes": [m.export() for m in meshes]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--refresh-base", action="store_true")
    args = parser.parse_args()
    if args.refresh_base:
        refresh_base()
    document = json.dumps(build(), separators=(",", ":"), allow_nan=False)
    (MODELS / "head.json").write_text(document+"\n", encoding="ascii")

