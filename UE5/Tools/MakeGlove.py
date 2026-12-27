"""Build the work gloves and jacket for Solarwerk. Python 3, no dependencies.

The origin of each whole hand is the metacarpal line. X points to the
fingertips, +Y to the little finger of the right hand, Z to the back of the
hand. Dimensions in cm. The two close-up poses use continuous meshes through
the thumb saddle and all three interdigital webs. On the ladder and the
module the same metacarpal loft accepts independently moving finger joints.
"""
from collections import defaultdict
from pathlib import Path
from math import cos, sin, sqrt, exp, pi, tau, radians, atan2
import json

OUTPUT = Path(__file__).resolve().parents[1] / "SourceArt" / "Models" / "glove.json"

# Muted cool fabric, carbon-coloured coating, contrasting safety thread.
CLOTH, RUBBER = "cloth", "rubber"
KNIT = (88, 98, 102)
PALM = (33, 39, 43)
TIP = (38, 44, 48)
PIPING = (45, 54, 60)
JACKET = (32, 54, 66)
SEAM = (61, 79, 87)
AMBER = (229, 124, 39)
ASH = (132, 145, 149)


def add(a, b):
    return tuple(x+y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def mul(a, k):
    return tuple(x*k for x in a)


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def unit(a):
    return mul(a, 1/sqrt(dot(a, a)))


def lerp(a, b, t):
    return add(a, mul(sub(b, a), t))


def ease(x, lo, hi):
    u = min(1., max(0., (x-lo)/(hi-lo)))
    return u*u*(3.-2.*u)


def bell(x, center, width):
    return exp(-((x-center)/width)**2)


def color(c, gain):
    return tuple(max(0, min(255, round(v*gain))) for v in c)


class Mesh:
    """Normal sharing precedes material separation and UV cuts."""
    def __init__(self):
        self.p, self.gain, self.faces = [], [], []

    def node(self, pos, gain=1.):
        self.p.append(tuple(pos))
        self.gain.append(gain)
        return len(self.p)-1

    def tri(self, ids, uv, finish, tone):
        self.faces.append((ids, uv, finish, tone))

    def join(self, a, b, v0, v1, circumference, paint, omit=()):
        count = len(a)
        assert count == len(b)
        for i in range(count):
            if i in omit:
                continue
            j = (i+1) % count
            finish, tone = paint(i) if callable(paint) else paint
            step = circumference / (10*count)
            u0, u1 = i*step, (i+1)*step
            p, q, r, s = (u0, v0/10), (u1, v0/10), (u1, v1/10), (u0, v1/10)
            self.tri((a[i], a[j], b[j]), (p, q, r), finish, tone)
            self.tri((a[i], b[j], b[i]), (p, r, s), finish, tone)

    def cap(self, row, pos, paint, reverse=False):
        pole = self.node(pos)
        n = len(row)
        for i in range(n):
            j = (i+1) % n
            left, right = (j, i) if reverse else (i, j)
            uv = [(0., 0.)]+[(.1*cos(tau*k/n), .1*sin(tau*k/n)) for k in (left, right)]
            self.tri((pole, row[left], row[right]), uv, *paint)

    def parts(self, ident, stem, mirror=False):
        normals = [(0., 0., 0.)]*len(self.p)
        edges = defaultdict(int)
        for (i, j, k), _, _, _ in self.faces:
            a, b, c = self.p[i], self.p[j], self.p[k]
            vec = cross(sub(b, a), sub(c, a))
            assert dot(vec, vec) > 1.e-14, (stem, a, b, c)
            for u, v in ((i, j), (j, k), (k, i)):
                normals[u] = add(normals[u], vec)
                edges[u, v] += 1
        assert all(n == 1 and edges.get((v, u)) == 1 for (u, v), n in edges.items()), stem
        for finish in (CLOTH, RUBBER):
            vertices, triangles, used = [], [], {}
            for ids, uv, label, tone in self.faces:
                if label != finish:
                    continue
                face = []
                for i, t in zip(ids, uv):
                    rgb = color(tone, self.gain[i])
                    key = (i, t, rgb)
                    if key not in used:
                        used[key] = len(vertices)
                        x, y, z = self.p[i]
                        nx, ny, nz = unit(normals[i])
                        if mirror:
                            y, ny = -y, -ny
                        vertices.append([round(f, 5) for f in (x, y, z, nx, ny, nz, *t)]+list(rgb))
                    face.append(used[key])
                triangles.append(face[::-1] if mirror else face)
            if vertices:
                yield dict(id=ident, name="Glove"+stem+finish.title(), finish=finish,
                           vertices=vertices, triangles=triangles)
                ident += 1


def radius_point(c, y, z, w, h, theta):
    return add(c, add(mul(y, w*cos(theta)), mul(z, h*sin(theta))))


def tube(m, path, radius, finish, tone, n=8):
    """Piping and flat-felled seams, transported along the underlying folds."""
    prev = None
    v = 0.
    for i, c in enumerate(path):
        axis = unit(sub(path[min(i+1, len(path)-1)], path[max(0, i-1)]))
        if not i:
            u = (0., 0., 1.) if abs(axis[2]) < .9 else (0., 1., 0.)
        u = unit(sub(u, mul(axis, dot(u, axis))))
        w = cross(axis, u)
        r = radius*(.67 if i in (0, len(path)-1) else 1.)
        row = [m.node(radius_point(c, u, w, r, r, tau*k/n)) for k in range(n)]
        if i:
            d = sub(c, path[i-1])
            t = v+sqrt(dot(d, d))
            m.join(prev, row, v, t, tau*radius, (finish, tone))
            v = t
        else:
            m.cap(row, sub(c, mul(axis, r*.4)), (finish, tone), True)
        prev = row
    m.cap(prev, add(path[-1], mul(axis, radius*.4)), (finish, tone))


# Finger span 84.8 mm across the webs. A flared palm broadens towards
# the first web and tapers to the knitted cuff. Z = dorsal direction.
PALM_X = (-10.75, -10.26, -9.45, -8.67, -8.16, -7.76, -7.3, -6.86,
          -6.36, -5.82, -5.3, -4.81, -4.32, -3.84, -3.31, -2.78, -2.34,
          -1.98, -1.6, -1.28, -.99, -.65, -.31, .02, .34, .65)
SPAN = 4.24
CENTERS = (-3.18, -1.06, 1.06, 3.18)
LENGTHS = (.945, 1., .945, .81)
WIDTHS = (2.12, 2.17, 2.04, 1.85)


def palm_point(x, j, close):
    # Seventy-two samples follow the outside of the palm. At the final
    # ring they coincide exactly with the four 24-sample finger roots.
    j %= 72
    if j <= 32:
        q, side = 1-j/16, 1
    elif j < 36:
        q, side = -1., 1.-(j-32)*.5
    elif j <= 68:
        q, side = (j-36)/16-1., -1
    else:
        q, side = 1., -1.+(j-68)*.5
    web = ease(x, -1.28, .65)
    heel = 1.-ease(x, -8.98, -1.85)
    cuff = 1.-ease(x, -9.89, -7.39)
    width = SPAN+.27*bell(x, -3.42, 1.95)-.88*heel
    width -= .12*bell(x, -8.58, .54)
    y = width*q+.69*heel+.08*cuff
    z0 = -1.04*heel-.05-.12*q-.13*q*q
    z0 += web*(-.18*close+.05*q)
    height = (1.66+.48*heel+.14*bell(x, -1.74, 1.95)) if side >= 0 else (1.64+.44*heel)
    height *= (.096+.904*(1.-abs(q)**2.48))**.45
    if abs(side) < 1:
        y += (1.-web)*q*.14*(1.-side*side)
    # On a closed hand the extensor tendons converge towards the wrist;
    # the MCP heads do not form a ruler-straight row across the hand.
    tendon = 0.
    tension = 0.
    if side > 0:
        for i, dx in enumerate((-.98, -.74, -1.02, -1.56)):
            ray = (i*.50-.75)*(1.-.38*heel)-.13*heel
            ridge = bell(q, ray, .111+.043*bell(x, dx, 1.2))
            tendon += ridge*(.14*bell(x, -3.73, 2.89)+.30*bell(x, dx, .81))
        # Tension lines radiate from the thumb web. Compression near the
        # cuff runs across them, strongest on the ulnar side of a bent hand.
        fold = x+.83*q-.31*cos(q*4.6)
        tension = ((.163*bell(fold, -7.21, .37)-.127*bell(fold, -6.71, .31)
                    +.102*bell(fold, -6.24, .33))*bell(q, .27, .61)
                   +(.084*bell(x-1.6*q, -4.51, .36)
                     -.083*bell(x-1.51*q, -4.11, .33))*bell(q, -.64, .37)
                   -.10*bell(x+.7*q, -2.38, .46)*abs(q))
        height += tendon+tension-.14*bell(x, -4.35, 2.21)
    else:
        height += (.19*bell(q, -.41, .32)+.08*bell(q, .52, .31))*bell(x, -4.76, 2.22)
    # The lips of adjacent fingers meet in a short vertical strip, then
    # separate into two loops. Keep this split rounded and slightly cupped.
    section = abs(((q+1.)*4.) % 2.-1.)
    webheight = (1.-.91*section*section)**.47*(1.09 if side < 0 else 1.2)
    height = (1.-web)*height+web*webheight
    shade = (1.-.24*web*section**3)*(.91+.09*max(side, 0.))
    shade *= 1.+.22*tendon+.48*tension-.12*bell(abs(q), .93, .12)
    # Round off the palm heel inside the rotating rib-knit cuff. A flat
    # section here would push a corner through it during wrist flexion.
    taper = .135+.865*ease(x, -11.12, -7.38)
    y = .69+taper*(y-.69)
    z = -1.09+taper*(z0+side*height+1.09)
    return (x, y, z), shade*(.62+.38*ease(x, -8.83, -6.75))



def build_palm(m, pose):
    rows = []
    # Remove a rounded trapezoid on the radial side for the thumb saddle.
    i0, i1, j0, j1 = 7, 15, 30, 42
    for i, x in enumerate(PALM_X):
        row = [m.node(*palm_point(x, j, pose is not None)) for j in range(72)]
        if i:
            def finish(j):
                # The dip stops on the sides of the hand. Keep each
                # boundary on a continuous row, including the thumb web.
                if 34 <= j < 70:
                    return RUBBER, PALM
                return CLOTH, KNIT
            m.join(rows[-1], row, PALM_X[i-1], x, 20., finish,
                   range(j0, j1) if i0 < i <= i1 else ())
        else:
            m.cap(row, (x-.16, .69, -1.09), (CLOTH, KNIT), True)
        rows.append(row)
    hole = ([rows[i0][j] for j in range(j0, j1)]
            +[rows[i][j1] for i in range(i0, i1)]
            +[rows[i1][j] for j in range(j1, j0, -1)]
            +[rows[i][j0] for i in range(i1, i0, -1)])
    thumb(m, hole, pose)
    final = rows[-1]
    # The same web vertices are used by both neighbours, in opposite order.
    seams = [[final[j] for j in (71, 70, 69)]]
    for j in (8, 16, 24):
        t, b = m.p[final[j]], m.p[final[68-j]]
        seams.append([m.node(lerp(t, b, k*.25), .78) for k in (1, 2, 3)])
    seams.append(final[33:36])
    for digit in range(4):
        k = 3-digit
        start = 8*k
        row = (final[start:start+9]+seams[k+1]
               +final[60-start:69-start]+seams[k][::-1])
        finger(m, row, digit, pose)
    size_mark(m, rows)


def size_mark(m, rows):
    """Unbranded size 8 and contrasting thread marks on the knit backing."""
    # Follow the same triangle diagonal as Mesh.join. An analytic surface
    # would float just clear of the folds in the close-up camera.
    def back(x, y):
        i = next(i for i, step in enumerate(PALM_X) if step >= x)-1
        xi = (x-PALM_X[i])/(PALM_X[i+1]-PALM_X[i])
        j = 16.+y*3.79
        j, eta = int(j), j-int(j)
        p = m.p[rows[i][j]]
        q = m.p[rows[i+1][j+1]]
        r = m.p[rows[i+1][j] if xi >= eta else rows[i][j+1]]
        at = add(mul(p, 1.-max(xi, eta)), add(mul(q, min(xi, eta)), mul(r, abs(xi-eta))))
        return add(at, (0., 0., .003))

    ink = (41, 47, 49)
    for x, rx, ry, count in ((-4.93, .779, .779, 18), (-4.69, .228, .213, 11),
                             (-5.16, .242, .263, 11)):
        path = [back(x+rx*cos(j*tau/count), -.88+ry*sin(j*tau/count)) for j in range(count+1)]
        tube(m, path, .039 if count == 18 else .054, CLOTH, ink, 4)
    for x, width in ((-5.22, 1.15), (-5.48, .78)):
        path = [back(x+.061*j, .13+width*j/4) for j in range(5)]
        tube(m, path, .057, CLOTH, (194, 99, 32), 4)


def smooth_positive(t, w):
    if t >= w:
        return t, 1.
    if t <= -w:
        return 0., 0.
    return (t+w)**2/(4.*w), (t+w)/(2.*w)


def bent_path(s, origin, pitch, knuckles):
    """Rounded hinge with continuous tangent and no sharp inside fold."""
    def direction(a):
        return cos(radians(a)), 0., -sin(radians(a))
    d = direction(pitch)
    p, t = add(origin, mul(d, s)), d
    for x, w, a in knuckles:
        v, dv = smooth_positive(s-x, w)
        next_dir = direction(a)
        delta = sub(next_dir, d)
        p, t = add(p, mul(delta, v)), add(t, mul(delta, dv))
        d = next_dir
    return p, unit(t)


def oval_row(m, center, axis, width, height, shade=1., dip=0., fold=0.):
    n = 24
    z = (-axis[2], 0., axis[0])
    row = []
    for i in range(n):
        theta = tau*(i+1)/n
        # The dorsal arc is broader than the inside pad of the finger.
        width_factor = .98+.034*sin(theta)
        vertical = sin(theta)*(1.+.085*cos(theta)**2)
        # Round the edge of the nitrile dip over the back of the finger
        # without displacing any of the bearing surface on the underside.
        top = max(0., sin(theta))
        advance = dip*(top**.65-.09*sin(2.*theta)*top)
        crease = fold*top**2*(1.+.24*cos(theta))
        p = add(add(center, (0., width*width_factor*cos(theta), 0.)), mul(z, height*vertical+crease))
        row.append(m.node(add(p, mul(axis, advance)), shade*(.91+.09*top+.97*crease)))
    return row


def coating(s, limit):
    def paint(k):
        a = tau*(k+1.5)/24
        if sin(a) < -.18 or s > limit:
            return RUBBER, TIP
        return CLOTH, KNIT
    return paint


def finger(m, seam, i, pose):
    k, y, w = LENGTHS[i], CENTERS[i], WIDTHS[i]/2.
    pinch = pose == "Pinch"
    x = 0. if pinch else (1.-k)*3.1
    z = -(1.-k)*1.44
    pitch = 10. if pinch else 17.
    mid = (12. if i == 0 else 68.) if pinch else 82.
    end = (2. if i == 0 else 122.) if pinch else (107. if i == 3 else 114.)
    p1, p2, tip = 3.68*k, 6.38*k, 8.7*k
    origin = (x, y, z)
    hinges = ((p1, 1.32*k, mid), (p2, .95*k, end))
    prev, last_s = seam, .65-x
    if pose is None:
        # Rounded metacarpal ends disappear inside the animated base bones.
        for s, scale in ((.89, .93), (1.19, .78), (1.39, .48), (1.51, .22)):
            p = (s, y, z-.12)
            row = oval_row(m, p, (1., 0., 0.), w*scale, w*scale)
            m.join(prev, row, last_s, s, 6.5, coating(s, 3.2))
            prev, last_s = row, s
        m.cap(prev, (1.58, y, z-.12), (CLOTH, KNIT))
        return
    stations = [1.29, 1.91, 2.37, 2.72, 2.94, 3.19, 3.41, 3.67,
                3.94, 4.12, 4.31, 4.51, 4.79, 5.19, 5.69, 6.04,
                6.22, 6.38, 6.57, 6.84, 7.29, 7.89, 8.39, 8.7]
    stations = [s*k for s in stations]+[tip+r*w for r in (.32, .59, .76, .86)]
    for s in stations:
        p, t = bent_path(s, origin, pitch, hinges)
        radius = (1.-.08*ease(s, .82, p1)+.052*bell(s, p1, .53)
                  -.045*ease(s, p1, p2)+.052*bell(s, p2, .41)+.018*bell(s, tip-.3, .53))
        crease = .029*bell(s, p1+.44*k, .13)+.028*bell(s, p2-.16*k, .091)
        # Leave space for the adjacent web where both digits branch.
        r = w*(radius-crease)*(1.-.09*bell(s/k, 1.29, .49))
        if s > tip:
            r *= sqrt(max(.01, 1.-((s-tip)/(.89*w))**2))
        u = s/k
        dip = (.395-.029*i)*bell(u, 2.94, .94)
        fold = (.046*bell(u, 1.87, .42)-.049*bell(u, 2.43, .23)
                +.049*bell(u, 2.75, .19)-.025*bell(u, 3., .15)
                +.049*bell(u, 3.74, .44))
        row = oval_row(m, p, t, r, r*1.012, 1.-crease*3., dip, fold)
        m.join(prev, row, last_s, s, 6.5, coating(u, 3.))
        prev, last_s = row, s
    p, t = bent_path(tip, origin, pitch, hinges)
    m.cap(prev, add(p, mul(t, .89*w)), (RUBBER, TIP))


def thumb(m, seam, pose):
    # The first rings leave the radial edge of the palm; the last ones
    # oppose the index finger on the cable tie, or curl under the handle.
    if pose == "Wrench":
        controls = [(-4.83, -3.76, -.81, 1.96, 1.49),
                    (-4.65, -4.08, -1.24, 1.77, 1.48),
                    (-4.21, -4.51, -2.18, 1.48, 1.34),
                    (-3.54, -4.67, -3.05, 1.34, 1.21),
                    (-2.67, -4.64, -3.69, 1.25, 1.15),
                    (-1.88, -4.48, -4.18, 1.26, 1.16),
                    (-1.06, -4.02, -4.93, 1.18, 1.09),
                    (-.08, -3.56, -5.86, 1.12, 1.06)]
    elif pose == "Pinch":
        controls = [(-4.66, -3.83, -.96, 1.88, 1.46),
                    (-4.11, -4.03, -1.53, 1.71, 1.39),
                    (-3.07, -4.24, -2.45, 1.46, 1.33),
                    (-1.65, -4.33, -3.22, 1.38, 1.21),
                    (-.07, -4.21, -3.66, 1.27, 1.17),
                    (1.58, -4., -3.83, 1.27, 1.18),
                    (3.54, -3.58, -3.62, 1.16, 1.14),
                    (5.4, -3.17, -3.45, 1.1, 1.09)]
    else:
        controls = [(-4.83, -3.77, -.86, 1.93, 1.46),
                    (-4.72, -4., -1.15, 1.76, 1.35),
                    (-4.5, -4.25, -1.47, 1.51, 1.16)]
    # Uniform cardinal spline samples. Transport the side axis so the
    # coating and UVs turn with the thumb instead of flipping at the IP.
    data = []
    for i in range(len(controls)-1):
        a, b = controls[max(0, i-1)], controls[i]
        c, d = controls[i+1], controls[min(i+2, len(controls)-1)]
        for t in (0., 1/3, 2/3):
            data.append(tuple(y+(z-x)*t*(1-t)**2*.5+(z-y)*t*t*(3-2*t)+(z2-y)*t*t*(t-1)*.5
                              for x, y, z, z2 in zip(a, b, c, d)))
    data.append(controls[-1])
    last = data[-1]
    axis = unit(sub(last[:3], data[-2][:3]))
    for dist, scale in ((.28, .96), (.53, .85), (.77, .65), (.96, .36), (1.02, .19)):
        data.append((*add(last[:3], mul(axis, dist)), last[3]*scale, last[4]*scale))
    u, prev, v = (1., 0., 0.), seam, 0.
    n = len(seam)
    saddle = []
    for i, node in enumerate(data):
        c, w, h = node[:3], node[3], node[4]
        axis = unit(sub(data[min(i+1, len(data)-1)][:3], data[max(0, i-1)][:3]))
        if i < 4:
            axis = unit(lerp((0., -.8, -.6), axis, i/4.))
        u = unit(sub(u, mul(axis, dot(axis, u))))
        b = cross(axis, u)
        row = []
        for j in range(n):
            angle = tau*(.35+j/n)
            p = radius_point(c, u, b, w, h, angle)
            if i < 3:
                p = lerp(m.p[seam[j]], p, (.33, .63, .87)[i])
            # Foreshortened pleats on the knitted side of the thenar web.
            back = max(0., sin(angle))
            ripple = (.062*bell(i+.87*cos(angle), 7., 1.08)
                      -.052*bell(i+.66*cos(angle), 8.29, .86)
                      +.044*bell(i+.58*cos(angle), 9.43, .84))*back
            if pose and i > 3:
                p = add(p, mul(b, ripple))
            row.append(m.node(p, .94+.06*back+ripple-.11*bell(i, 2., 2.6)))
        if pose == "Pinch" and i <= 7:
            # The adducted thumb turns more sharply into the first web.
            # Spread this rotation over the saddle to avoid an inner fold.
            if i == 7:
                for k, ring in enumerate(saddle):
                    for j, index in enumerate(ring):
                        span = lerp(m.p[seam[j]], m.p[row[j]], (k+1)/8.)
                        m.p[index] = lerp(span, m.p[index], .4)
            saddle.append(row)
        def paint(j):
            return ((RUBBER, TIP) if i > 11 or sin(tau*(.35+(j+.5)/n)) < -.24
                    else (CLOTH, KNIT))
        nxt = v+(.46 if i == 0 else sqrt(dot(sub(c, data[i-1][:3]), sub(c, data[i-1][:3]))))
        m.join(prev, row, v, nxt, 9.2, paint)
        prev, v = row, nxt
    if pose == "Pinch":
        # Fair just the short transition to the thenar pad. Keep the pinch
        # point, distal joints and the rest of the hand pinned.
        relax = set(seam)
        for row in saddle[:6]:
            relax.update(row)
        neighbors = defaultdict(set)
        for tri, _, _, _ in m.faces:
            for a, b in zip(tri, (tri[1], tri[2], tri[0])):
                if a in relax:
                    neighbors[a].add(b)
        for _ in range(14):
            updated = {}
            for k, ids in neighbors.items():
                center = tuple(sum(m.p[j][a] for j in ids)/len(ids) for a in range(3))
                updated[k] = lerp(m.p[k], center, .56)
            for k, p in updated.items():
                m.p[k] = p
    m.cap(prev, add(last[:3], mul(axis, 1.06)), (RUBBER, TIP) if pose else (CLOTH, KNIT))



def phalanx(length, distal=False, thumb_bone=False):
    """Reusable segments for the animated grip, seam centred on each joint."""
    m = Mesh()
    cap = .91 if distal else .99
    samples = [(-.98, .17), (-.88, .48), (-.63, .78), (-.35, .91), (0., .98),
               (.24, .98), (.41, .96), (.55, .973), (.81, .97)]
    if not distal:
        samples += [(length*.42, .985), (length*.59, .971), (length-.85, .943),
                    (length-.58, .921), (length-.42, .93), (length-.25, .956), (length, .956)]
    elif not thumb_bone:
        samples += [(1.37, .912), (1.92, .883), (2.24, .889), (2.43, .917),
                    (2.61, .911), (2.73, .884), (2.82, .91), (3.08, .914),
                    (3.59, .869), (4.11, .877), (4.52, .901), (length, .882)]
    else:
        samples += [(1.31, .929), (1.89, .904), (2.39, .923), (length, .91)]
    samples += [(length+cap*t, r) for t, r in ((.33, .85), (.63, .72), (.81, .55), (.95, .31), (.99, .15))]
    hinges = ((2.7, .91, 11.6),) if distal and not thumb_bone else ()
    for i, (s, r) in enumerate(samples):
        p, t = bent_path(s, (0., 0., 0.), 0., hinges)
        dip = 0. if distal else .32*bell(s, length-1.1, .95)
        row = oval_row(m, p, t, r, r*1.014, dip=dip)
        tones = (RUBBER, TIP) if distal else coating(s, length-1.11)
        if i:
            m.join(prev, row, samples[i-1][0], s, 6.35, tones)
        else:
            m.cap(row, (-1., 0., 0.), (RUBBER, TIP) if distal else (CLOTH, KNIT), True)
        prev = row
    m.cap(prev, add(p, mul(t, .027)), (RUBBER, TIP))
    return m


def knit_cuff():
    """Seven centimetres of elastic ribbing over a mobile wrist joint."""
    m = Mesh()
    profile = [(-2.27, 1.24, 1.08), (-1.94, 2.35, 1.83), (-1.46, 3.03, 2.22),
               (-.89, 3.36, 2.49), (-.44, 3.48, 2.56), (-.13, 3.51, 2.60),
               (.07, 3.46, 2.54), (.36, 3.49, 2.57), (.91, 3.49, 2.61),
               (1.38, 3.55, 2.68), (1.76, 3.53, 2.69), (1.97, 3.54, 2.72),
               (2.3, 3.60, 2.8), (2.58, 3.64, 2.87), (2.76, 3.69, 2.94),
               (2.98, 3.70, 2.96), (3.19, 3.67, 2.92), (3.61, 3.71, 2.99),
               (4.04, 3.76, 3.06), (4.54, 3.83, 3.13), (5.35, 3.95, 3.25)]
    count = 96
    for i, (x, width, height) in enumerate(profile):
        row = []
        for j in range(count):
            a = tau*j/count
            weave = ease(x, -.81, .38)
            stretch = x+.41*sin(2.*a)+.15*sin(3.*a+.4)
            fold = (.093*bell(stretch, 1.3, .37)-.059*bell(stretch, 1.79, .29))
            rib = .5+.5*cos(a*32.+.25*x+.35*sin(2.*a-.64*x))
            strength = 1.+weave*(.022*(rib-.5)+.011*sin(3.*a-.68*x))+.18*fold
            light = (.96+weave*(.19*rib-.17)+.46*fold-.17*ease(x, 2.97, 4.05))
            row.append(m.node((x+.12*cos(a+.3)+.052*sin(3.*a+.34*x),
                               width*cos(a)*strength, height*sin(a)*strength), light))
        if i:
            tone = ((75, 84, 89) if i <= 5 else (57, 67, 72) if i == 6 else
                    (84, 95, 102) if i == 11 else AMBER if i == 15 else
                    PIPING if i in (14, 16) else (66, 78, 84))
            m.join(prev, row, profile[i-1][0], x, 20., (CLOTH, tone))
        else:
            m.cap(row, (x-.32, 0., 0.), (CLOTH, (75, 84, 89)), True)
        prev = row
    m.cap(prev, (x+.18, 0., 0.), (CLOTH, PIPING))
    return m


# Nodes run along the arm from the distal joint. Both cameras share the
# sleeve pattern; the delivery operator additionally wears reflective trim.
UPPER = [(-6.07, 1.14), (-5.71, 2.32), (-5.02, 3.57), (-4., 4.65),
         (-2.82, 5.42), (-1.68, 5.85), (-.68, 6.05), (.31, 6.14),
         (1.22, 6.16), (2.12, 6.18), (2.94, 6.2), (3.77, 6.21),
         (4.62, 6.28), (5.55, 6.31), (6.45, 6.34), (7.4, 6.35),
         (8.5, 6.42), (9.67, 6.53), (11., 6.61), (12.52, 6.67),
         (14.32, 6.82), (15.74, 6.93), (16.11, 6.98), (17.35, 7.07),
         (18.58, 7.16), (19.87, 7.26), (21.11, 7.37), (21.47, 7.39),
         (22.52, 7.46), (23.46, 7.52), (24.47, 7.57), (25.61, 7.62),
         (26.77, 7.64), (27.91, 7.65), (29.02, 7.61), (30.26, 7.41),
         (31.46, 7.13), (32.65, 6.65), (33.79, 5.91), (34.74, 4.94),
         (35.56, 3.69), (36.14, 2.35), (36.45, 1.)]
LOWER = [(3.62, 3.73), (3.77, 4.03), (3.94, 4.19), (4.18, 4.22),
         (4.31, 4.2), (4.47, 4.23), (5.12, 4.27), (5.74, 4.33),
         (5.93, 4.35), (6.07, 4.26), (6.26, 4.27), (6.53, 4.56),
         (6.91, 4.66), (7.36, 4.7), (7.85, 4.73), (8.43, 4.75),
         (9.12, 4.76), (9.79, 4.77), (10.51, 4.81), (11.26, 4.87),
         (12.04, 4.92), (13.05, 4.95), (14.32, 5.03), (15.72, 5.18),
         (17.24, 5.37), (18.53, 5.53), (19.8, 5.71), (20.88, 5.81),
         (21.92, 5.89), (22.79, 5.99), (23.62, 6.01), (24.52, 6.04),
         (25.42, 6.08), (26.36, 6.09), (27.71, 6.05), (28.86, 5.90),
         (30.08, 5.49), (31.23, 4.85), (32.23, 3.92), (33.12, 2.56), (33.53, 1.21)]
WORK_TAPE = (161, 174, 172)
BINDING = (25, 37, 45)


def closure(m, start, end):
    """The tightened hook-and-loop strap curves with the cuff."""
    # The cross section runs along the arm, then away from the sleeve.
    edge = [(-.82, -.12), (.82, -.12), (.92, .025), (.86, .158),
            (.68, .196), (-.68, .196), (-.86, .158), (-.92, .025)]
    for j in range(13):
        t = start+(end-start)*j/12
        h = .95 if j == 11 else .71 if j == 12 else 1.
        row = []
        for u, depth in edge:
            r = 4.27+depth+.067*u
            row.append(m.node((5.+u*h+.06*cos(2*t), r*cos(t), .859*r*sin(t))))
        pole = (5.+.06*cos(2*t), 4.27*cos(t), .859*4.27*sin(t))
        if j:
            def finish(k):
                if k == 4 and j == 11:
                    return CLOTH, (188, 94, 32)
                if k in (3, 5):
                    return CLOTH, (58, 74, 80)
                return CLOTH, (34, 46, 53)
            m.join(prev, row, (j-1)*.52, j*.52, 4.4, finish)
        else:
            m.cap(row, pole, (CLOTH, BINDING), True)
        prev = row
    m.cap(prev, pole, (CLOTH, BINDING))


def sleeve_point(x, radius, a, upper):
    c, s = cos(a), sin(a)
    if upper:
        # Rounded deltoid under a sloping sleeve head. The apex continues
        # inwards beneath the yoke instead of ending in a horizontal cap.
        cap = ease(x, 23., 36.5)
        offset = -2.22*cap
        ratio = 1.+.135*ease(x, 12., 29.)
        fall = -1.23*c*cap*ease(radius, .8, 5.9)
        bunch = ease(x, -.4, 4.)*(1.-ease(x, 9.5, 15.8))
        fall += bunch*(1.9*s+.64*cos(2*a+.21))
        elbow = ((.56*bell(x, 2.16, 1.03)-.51*bell(x, 3.62, .78)
                  +.59*bell(x, 4.93, .93)-.25*bell(x, 6.11, .8))*(.2+.8*c*c)
                 +(.55*bell(x, 7.29, 1.04)-.51*bell(x, 8.44, .75)
                   +.28*bell(x, 9.79, 1.13))*(.18+.82*max(0., cos(a-.83))**2))
        # Two short tension fans run from the armpit to the sleeve seam.
        under = x+2.35*c-1.11*cos(2.*a)
        crease = elbow+(.4*bell(under, 25.3, 1.26)-.425*bell(under, 26.82, 1.01)
                        +.22*bell(under, 28.1, 1.51))*(.17+.83*s*s)
        ripple = (.24*sin(4*a+.134*x)+.13*cos(7*a-.154*x)
                  +.092*sin(10.*a-.081*x))*(1.-.6*bell(x, 18.52, 2.93))
        loose = ease(x, -.85, 2.65)*(1.-ease(x, 30.8, 36.5))
    else:
        offset = .17*bell(x, 17.4, 5.36)
        ratio = .851+.149*ease(x, 4., 20.)
        gathered = ease(x, 5.86, 8.43)*(1.-ease(x, 11., 16.))
        fall = gathered*(.86*s+.56*cos(2.*a+.6))
        fall += (1.32*c-.65*sin(2.*a-.5))*bell(x, 22.83, 4.5)
        w = x+.87*cos(2.*a+.65)+.39*s
        crease = ((.42*bell(x, 7.25, .48)-.32*bell(x, 7.97, .44)
                   +.43*bell(x, 8.71, .66)-.31*bell(x, 9.73, .59))*(.32+.68*s*s)
                  +(.29*bell(w, 10.77, .77)-.37*bell(w, 11.92, .68)
                    +.21*bell(w, 13.21, 1.16))*(.32+.68*c*c)
                  +(.37*bell(x, 20.88, 1.31)-.47*bell(x, 22.31, .87)
                    +.52*bell(x, 23.62, 1.02)-.20*bell(x, 24.79, .75))*(.27+.73*s*s))
        ripple = .2*sin(4*a-.16*x)+.15*sin(6.*a+.19*x)+.084*cos(9.*a-.16*x)
        loose = ease(x, 5.95, 7.36)*(1.-ease(x, 24.52, 28.25))
    radius += loose*(ripple+crease)
    seam = 0.
    if upper:
        seam = bell(offset+radius*c, .9, .88)*ease(x, 23.9, 28.7)*(1.-ease(x, 35.3, 36.4))
        radius -= .155*seam
    axial = x+fall+.17*loose*sin(3.*a+.21*x)
    light = 1.+loose*(.27*crease+.10*ripple)-.107*seam
    return (axial, offset+radius*c, ratio*radius*s), light


def jacket(upper=False, delivery=False):
    """Sleeve in hand coordinates (+X) or in the truck rig (+Z)."""
    m = Mesh()
    profile = UPPER if upper else LOWER
    n = 48 if delivery and upper else 40 if delivery else 56
    seams = [[], []]
    for i, (x, radius) in enumerate(profile):
        tape = upper and delivery and 16.11 < x <= 21.11
        row = []
        for j in range(n):
            angle = tau*j/n+.05*sin(.21*x)
            if upper and delivery:
                # A 50 mm transfer with diagonal ventilation cuts. Change
                # spacing at the stripe only, sharing normals with the cloth.
                set_in = ease(x, 13., 16.11)*(1.-ease(x, 21.11, 24.47))
                angle += set_in*((0., .365, -.365)[j%3]*tau/n+.043*(x-18.61))
            pos, gain = sleeve_point(x, radius, angle, upper)
            # Keep both overlapping ends in the same shade of indigo.
            # Recessed fabric gradually darkens towards the inner elbow.
            relief = ease(x, 1.21, 6.53) if upper else 1.-ease(x, 20.91, 26.36)
            gain *= .901+.099*relief
            row.append(m.node(pos, gain))
        if i:
            def finish(j):
                if tape:
                    return CLOTH, WORK_TAPE if j%3 != 1 else (61, 75, 81)
                if not upper:
                    if x <= 4.31 or 5.74 < x <= 6.26:
                        return CLOTH, BINDING
                    if x <= 4.47:
                        return CLOTH, (55, 70, 77)
                    if x <= 5.74:
                        return CLOTH, (38, 51, 56)
                if upper and x >= 23.46:
                    return CLOTH, (34, 51, 62)
                return CLOTH, (35, 55, 67)
            m.join(prev, row, profile[i-1][0], x, 40. if upper else 33., finish)
        else:
            m.cap(row, (x-.17, 0., 0.), (CLOTH, PIPING), True)
        if (upper and 1.2 <= x <= 15.75) or (not upper and 7.85 <= x <= 24.52):
            for k, angle in enumerate((.92, 4.27)):
                a = angle+.12*sin(x*.13)
                p = sleeve_point(x, radius, a, upper)[0]
                seams[k].append(add(p, (0., .013*cos(a), .013*sin(a))))
        prev = row
    m.cap(prev, (x+.13, -2.22 if upper else 0., 0.), (CLOTH, JACKET))
    for path in seams:
        tube(m, path, .061, CLOTH, (53, 70, 77), 5)
    if not upper:
        closure(m, .55, 2.26)
    if delivery:
        m.p = [(y, z, x) for x, y, z in m.p]
    else:
        # Elbow and shoulder centres are 28 / 33 cm in the eye rig.
        k = 33./31.8 if upper else 28./27.7
        m.p = [(x*k, y*.963, z*.963) for x, y, z in m.p]
    return m


def meshes():
    for pose, ident in (("Wrench", 10), ("Pinch", 12), (None, 14)):
        m = Mesh()
        build_palm(m, pose)
        if pose is None:
            # Prevent the raised ladder grip strips from entering the
            # underside of the web while the pad bears the climber's weight.
            for i, (x, y, z) in enumerate(m.p):
                if -7. < x < 1. and z < -1.78:
                    m.p[i] = (x, y, -1.78-.32*(1.-exp((z+1.78)/.32)))
        if pose == "Wrench":
            # The coating flattens where it wraps the 27.8 mm grip ribs.
            # Express their axis in the metacarpal frame used in WorkHands.
            for i, (x, y, z) in enumerate(m.p):
                dx, dz = x-1.30, z+3.47
                r = sqrt(dx*dx+dz*dz)
                if r < 2.19 and -5.43 < y < 4.57:
                    touch = 1.382+.09*(r-1.44)
                    f = (touch+(r-touch)*ease(r, 1.56, 2.19))/r
                    m.p[i] = (1.30+dx*f, y, -3.47+dz*f)
        yield from m.parts(ident, pose or "Right")
        if pose is None:
            yield from m.parts(16, "Left", mirror=True)
    yield from phalanx(3.68).parts(18, "Finger")
    yield from phalanx(5.02, True).parts(20, "FingerPad")
    yield from phalanx(3.54, False, True).parts(21, "Thumb")
    yield from phalanx(2.94, True, True).parts(23, "ThumbPad")
    yield from knit_cuff().parts(24, "Cuff")
    yield from jacket().parts(25, "Sleeve")
    yield from jacket(True).parts(26, "Upper")


if __name__ == "__main__":
    models = list(meshes())
    assert [m["id"] for m in models] == list(range(10, 27))
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(json.dumps({"meshes": models}, separators=(",", ":")), encoding="utf-8")
    print("Saved", len(models), "meshes;", sum(len(m["triangles"]) for m in models),
          "triangles;", OUTPUT.stat().st_size, "bytes")
