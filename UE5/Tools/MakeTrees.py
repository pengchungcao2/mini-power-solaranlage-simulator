"""Rebuild tree.json. Run with Python 3, no downloads or packages required.

Original geometry in centimetres, +Z up. Each tree uses two instanced meshes:
opaque bark, then two-sided masked shoots sampling the existing bau-leaf
atlas. The two broadleaf scans are above the two conifer scans. The root
collar is at the origin and the tallest tip is at 600 cm on every tree.
"""
import json
from math import cos, sin, sqrt, pi, tau, radians
from pathlib import Path
from random import Random
from typing import NamedTuple


class V(NamedTuple):
    x: float
    y: float
    z: float

    def __add__(a, b):
        return V(a.x + b.x, a.y + b.y, a.z + b.z)

    def __sub__(a, b):
        return V(a.x - b.x, a.y - b.y, a.z - b.z)

    def __mul__(a, s):
        return V(a.x * s, a.y * s, a.z * s)

    def dot(a, b):
        return a.x * b.x + a.y * b.y + a.z * b.z

    def cross(a, b):
        return V(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x)

    def length(a):
        return sqrt(a.dot(a))

    def unit(a):
        return a * (1.0 / a.length())


UP = V(0., 0., 1.)
X = V(1., 0., 0.)
# M_Work_foliage scales UV0 before sampling the 1024-pixel atlas.
ATLAS = .495*1024.


def radial(angle):
    return V(cos(angle), sin(angle), 0.)


def lerp(a, b, t):
    return a + (b - a) * t


def on_path(points, t):
    s = t * (len(points) - 1)
    i = min(int(s), len(points) - 2)
    return lerp(points[i], points[i+1], s - i)


def soften(points):
    """Round the exposed elbows. Keep the angular forks in the crown."""
    soft = [points[0]]
    for i in range(1, len(points)-1):
        if i < 4:
            soft.extend(lerp(points[i], points[j], .24) for j in (i-1, i+1))
        else:
            soft.append(points[i])
    return soft + [points[-1]]


def colour(r, g, b):
    return tuple(min(255, max(0, round(c))) for c in (r, g, b))


class Mesh:
    def __init__(self, base_id, name, leaves=False, finish=None):
        self.data = dict(id=base_id + int(leaves), name=name + ('Leaves' if leaves else 'Wood'),
                         finish=finish or ('foliage' if leaves else 'bark'), vertices=[], triangles=[])
        self.vertices = self.data['vertices']
        self.faces = self.data['triangles']

    def point(self, p, n, u, v, tint):
        self.vertices.append([*p, *n, u, v, *tint])
        return len(self.vertices)-1

    def panel(self, a, b, c, d):
        self.faces.extend(((a, b, c), (c, d, a)))

    def finish(self, scale):
        for v in self.vertices:
            v[:3] = [round(x*scale, 3) for x in v[:3]]
            v[3:8] = [round(x, 5) for x in v[3:8]]
        for a, b, c in self.faces:
            va, vb, vc = (self.vertices[i] for i in (a, b, c))
            p, q, r = (V(*v[:3]) for v in (va, vb, vc))
            normal = (q-p).cross(r-p)
            avg = V(*va[3:6]) + V(*vb[3:6]) + V(*vc[3:6])
            assert normal.dot(avg) > 0, (self.data['name'], a, b, c)
            assert abs((vb[6]-va[6])*(vc[7]-va[7]) - (vb[7]-va[7])*(vc[6]-va[6])) > 1e-10
        return self.data


class Tree:
    def __init__(self, base_id, name, seed, upright=None, orchard=None, birch=False, pine=False):
        # A birch has white bark with dark marks painted per vertex. It uses
        # the untextured finish, the brown bark scan cannot be lightened.
        self.wood = Mesh(base_id, name, finish='plain' if birch else None)
        self.leaves = Mesh(base_id, name, True)
        self.birch, self.pine = birch, pine
        # Crown structure of the newer meshes. gaps: share of the shoots left
        # out where a slow field through the crown is low, which opens sky
        # holes between leaf masses. droop: outer shoots hang. weep: hanging
        # strings under each twig. All zero keeps the older meshes unchanged.
        self.gaps = self.droop = 0.
        self.weep = 0
        self.rings = 18.
        self.cast = (0., 0., 0.)
        field = Random(seed+911)
        self.waves = []
        for _ in range(3):
            a, b = field.uniform(0., tau), field.uniform(-.7, .7)
            k = tau/field.uniform(125., 205.)
            self.waves.append((V(cos(a)*cos(b), sin(a)*cos(b), sin(b))*k, field.uniform(0., tau)))
        self.marks = Random(seed+517)
        self.rng = Random(seed)
        self.uniform = self.rng.uniform
        self.details = Random(seed+73)
        self.bark = Random(seed+178)
        self.buds = Random(seed+327)
        self.fir = pine or (upright is None and orchard is None and base_id >= 66)
        self.orchard = base_id == 62 if orchard is None else orchard
        self.upright = base_id == 64 if upright is None else upright
        self.phase = self.uniform(0., tau)

    def finish(self):
        scale = 600. / max(v[2] for v in self.leaves.vertices)
        return [self.wood.finish(scale), self.leaves.finish(scale)]

    def clump(self, p):
        """Slow field through the crown, about -1 to 1. Leaf masses and gaps."""
        return sum(sin(p.dot(k)+f) for k, f in self.waves)/3.

    def limb(self, path, radii, sides, trunk=False, scar=False):
        """Parallel-transport a bark section through the bends of a branch."""
        mesh = self.wood
        count = len(path)
        offset = len(mesh.vertices)
        distance = 0.
        phase = self.phase if trunk else self.bark.uniform(0., tau)
        across = X if abs((path[1]-path[0]).unit().x) < .85 else UP
        # A continuous profile keeps the flutes and buttresses aligned between rings.
        profile = [self.bark.uniform(-.031, .031) for _ in range(sides)]
        grain = 1.24 if self.orchard else .67 if self.upright else 1.
        relief = grain * (.78 if self.fir else 1.)
        dashes = []
        if self.birch:
            # Dark dashes sit on single rings, so the stem has close rings.
            reach = sum((b-a).length() for a, b in zip(path, path[1:]))
            for _ in range(int(reach/(7. if trunk else 16.))):
                dashes.append((self.marks.uniform(0., reach), self.marks.uniform(0., tau),
                               self.marks.uniform(.16, .52)))
            relief *= .35
        for i, (p, radius) in enumerate(zip(path, radii)):
            lo, hi = max(0, i-1), min(count-1, i+1)
            axis = (path[hi]-path[lo]).unit()
            taper = (radii[lo]-radii[hi]) / (path[hi]-path[lo]).length()
            across = (across - axis*axis.dot(across)).unit()
            side = axis.cross(across)
            if i:
                distance += (p-path[i-1]).length()
            # A twig terminates inside its leafy tip. Close it in one fan,
            # spending the saved rings on bark relief and the outer shoots.
            if i == count-1 and radius < .72 and not trunk:
                tip = mesh.point(p, axis, .5, 1.-distance/112., (217, 230, 219))
                for j in range(sides):
                    a = tip-sides-1+j
                    mesh.faces.append((a, a+1, tip))
                return
            twist = distance * (.002 if trunk else .004)
            foot = max(0., min(1., 1. - p.z/46.)) if trunk else 0.
            weather = relief*min(1., radius/7.) if trunk else 0.
            for j in range(sides+1):
                a = tau*j/sides + twist
                ring = across*cos(a) + side*sin(a)
                k = profile[j % sides] + .04*sin(3*a+phase) + .032*cos(2*a-phase)
                flute = .034 + .155*foot if trunk else .011
                k += flute*cos(6*(a-phase))
                slope = -.12*cos(3*a+phase) + .064*sin(2*a-phase) + 6*flute*sin(6*(a-phase))
                fleck = 0.
                if trunk:
                    # Interleaved ridges break and rejoin as the grain bends.
                    # The normal follows the circumferential height derivative.
                    u = 11*a + phase + 1.5*sin(distance*.029+phase)
                    v = 15*a - phase - 1.28*sin(distance*.041)
                    grooves = .024*cos(u)+.016*cos(v)
                    k += weather*grooves
                    slope += weather*(.264*sin(u)+.24*sin(v))
                    fleck = weather*(552.*grooves+9.*sin(4*a+distance*.124))
                n = (ring + axis*taper + axis.cross(ring)*slope).unit()
                light = 217. + k*74. + 13.*min(1., p.z/80.) - 28.*foot + fleck
                moss = foot * max(0., cos(2.*a+phase))
                tint = colour(light-8.-moss*21.+self.cast[0], light+8.+self.cast[1], light+15.-moss*48.+self.cast[2])
                if self.fir:
                    tint = colour(light+8., light+1., light-5.)
                if self.pine and trunk:
                    # Scots pine: grey-brown plates below, thin orange bark
                    # from the middle of the stem upwards.
                    fox = min(1., max(0., (p.z-205.)/150.))
                    tint = colour(light+8.+38.*fox, light+1.-22.*fox, light-5.-88.*fox)
                elif self.pine:
                    tint = colour(light+34., light-16., light-70.)
                if self.birch:
                    # Linear albedo. White stem with dark lenticel dashes and
                    # a black, fissured foot. Limbs turn grey-brown, twigs dark.
                    stem = min(1., max(0., (radius-1.5)/3.4))
                    white = 186. + 190.*k + 9.*sin(distance*.21+phase)
                    dark = 0.
                    if trunk:
                        dark = max(0., min(1., 1.25 - p.z/58. + .5*sin(5.*a+phase) + .3*sin(11.*a-phase)))
                    elif path[0].z < 26.:
                        # Root spurs are as dark as the foot of the stem.
                        dark = .92
                    if radius > 2.2:
                        for d0, a0, half in dashes:
                            if abs(distance-d0) < 1.6:
                                turn = abs((a-a0+pi) % tau - pi)
                                dark = max(dark, min(1., 1.6-turn/half*1.6))
                    brown = (30., 19., 14.) if radius > .9 else (22., 13., 10.)
                    pale = (white, white*.985, white*.93)
                    base = tuple(lerp(b, w, stem**.7) for b, w in zip(brown, pale))
                    tint = colour(*(lerp(c, 10.+4.*k, dark) for c in base))
                mesh.point(p + ring*(radius*(1.+k)), n, j/sides, 1.-distance/112.,
                           tint)
            if i:
                for j in range(sides):
                    a = offset + (i-1)*(sides+1) + j
                    mesh.panel(a, a+1, a+sides+2, a+sides+1)
        # The base is embedded in the parent limb or soil. Close the exposed end.
        start = len(mesh.vertices)
        for j in range(sides):
            v = mesh.vertices[start-sides-1+j]
            angle = tau*j/sides
            mesh.point(V(*v[:3]), axis, .5+.5*cos(angle), .5+.5*sin(angle), (239, 223, 199))
        pivot = mesh.point(path[-1]-axis*(.14*radius if scar else 0.), axis, .5, .5,
                           (140, 123, 108) if scar else (238, 222, 198))
        for j in range(sides):
            mesh.faces.append((pivot, start+j, start+(j+1) % sides))

    def trunk(self, sections):
        path, radii = [], []
        for x, y, z, r in sections:
            point = V(x, y, z)
            if path and self.rings < 18.:
                steps = int((z-path[-1].z)/self.rings)
                a, ra = path[-1], radii[-1]
                for i in range(1, steps):
                    path.append(lerp(a, point, i/steps))
                    radii.append(lerp(ra, r, i/steps)*self.bark.uniform(.99, 1.012))
            elif path and z < 260. and z-path[-1].z > 18.:
                path.append(lerp(path[-1], point, .46))
                radii.append(lerp(radii[-1], r, .46)*self.bark.uniform(.977, 1.031))
            path.append(point)
            radii.append(r)
        self.limb(path, radii, 32, True)
        rand = self.bark.uniform
        for j in range(6):
            a = self.phase + tau*j/6. + rand(-.11, .11)
            out, side = radial(a), radial(a+pi/2.)
            bend = side*rand(-6., 6.)
            r = rand(3.7, 6.2)
            # Keep even the buried tips in the 90 cm user placement area
            # at the largest allowed hand-placed scale (7.08 m).
            reach = rand(22., 31.5)
            self.limb([out*6. + UP*(r*3.3), out*12. + UP*8.,
                       out*19. + bend*.36 + UP*2.7, out*reach + bend - UP*.55,
                       out*(reach+3.) + bend*1.29 - UP*4.], [r, r*.98, r*.77, r*.48, .7], 7)

        def at_height(height):
            for lo, hi in zip(path, path[1:]):
                if lo.z <= height <= hi.z:
                    return lerp(lo, hi, (height-lo.z)/(hi.z-lo.z))
            raise ValueError(height)

        if not self.fir:
            # Old pruning cuts, with a swollen lip and recessed core.
            end = 101. if self.orchard else 182. if self.upright else 144.
            for j in range(3 if self.orchard else 2):
                h = end - 29.*j + rand(-8., 7.)
                ray = radial(self.phase+2.42*j+rand(-.45, .45))
                p = at_height(h)
                w = next(lerp(radii[i], radii[i+1], (h-a.z)/(b.z-a.z))
                         for i, (a, b) in enumerate(zip(path, path[1:])) if a.z <= h <= b.z)
                n = (ray + UP*rand(.12, .52)).unit()
                q = p+ray*w
                r = rand(1.43, 2.41)
                self.limb([q-n*(r*1.41), q, q+n*(r*.49), q+n*(r*.58)],
                          [r*1.91, r*1.54, r*1.12, r*.84], 9, scar=True)
        return at_height

    def blade(self, root, along, side, size, tint):
        """One protruding leaf, folded along the vein. Sample a single blade."""
        mesh = self.leaves
        at = len(mesh.vertices)
        n = side.cross(along)
        for t, w, h, u, v in ((0., 0., 0., 414, 100), (.51, .24, .02, 420, 91),
                              (1., .06, -.15, 417, 78), (.49, -.21, 0., 411, 91),
                              (.5, 0., .1, 416, 91)):
            p = root + (along*t + side*w + n*h)*size
            face = (n + side*(1.71*w) + along*(t-.3)).unit()
            mesh.point(p, face, u/ATLAS, v/ATLAS, tint)
        for i in range(4):
            mesh.faces.append((at+4, at+i, at+(i+1)%4))

    # Pixel coordinates in bau-leaf. Follow the gaps between neighbouring
    # shoots on the lower forks of both scans. First and last points are
    # opaque graft points: the stem and the seat of a lateral bud.
    FORKS = (
        ((253,462), (290,356), (419,313), (473,387), (442,481), (330,501), (346,415)),
        ((252,433), (232,334), (109,308), (15,388), (77,469), (198,501), (145,392)),
        ((769,462), (844,366), (942,335), (1003,379), (958,471), (834,503), (858,415)),
        ((770,433), (746,285), (620,293), (527,344), (578,411), (701,479), (665,395)),
    )
    # Opaque attachment points near the edge of each scan. Interpolate
    # along the shoulder and tip from the high midrib of the folded mesh.
    BUDS = ((4,.50,.20), (2,.30,.25), (2,.40,.25), (2,.55,.35))
    NEEDLES = ((251,503), (467,384), (425,162), (253,22),
               (82,143), (45,402), (243,264))

    def sprig(self, base, along, roll, length, hue):
        """Grow one tapering, twisted leaf cluster in the local twig frame."""
        rand = self.details.uniform
        mesh = self.leaves
        side = along.cross(UP)
        side = side.unit() if side.length() > .001 else X
        across = side*cos(roll) + along.cross(side)*sin(roll)
        normal = across.cross(along)
        if self.fir:
            x0 = 512*self.details.randrange(2)
            uv = [(x0+u, 512+v) for u, v in self.NEEDLES]
            width = rand(.79, 1.04)
            arch = rand(-.14, -.034)
            fall = rand(-.15, .12)
            lift = 1.07
        else:
            fork = self.details.randrange(len(self.FORKS))
            uv = self.FORKS[fork]
            width = rand(.70, .97)
            arch = rand(.042, .122)
            fall = rand(.055, .185) + (.045 if self.orchard else 0.) + .3*self.droop
            lift = .72
        twist = rand(-.19, .19)
        fold = rand(.17, .36)
        hue += rand(-13., 11.)
        value = rand(-9., 7.)
        offset = len(mesh.vertices)
        # Thin overlapping sprays near the trunk without opening the outline
        # or moving the tree's leader. The outer leaves curl away from the
        # twig instead of forming one large, evenly lit patch.
        radius = 89. if self.fir else 174. if self.orchard else 121. if self.upright else 148.
        middle = base + along*(.42*length)
        exposure = min(1., sqrt(middle.x**2+middle.y**2)/radius)
        lower = min(1., max(0., (444.-base.z)/104.))
        inside = min(1., (1.-exposure)*1.75)*lower
        rim = exposure*lower*min(1., max(0., (length-37.)/21.))
        width *= 1.-.24*inside-.064*rim
        fold += .072*rim
        value += 21.*inside-7.*rim
        if self.gaps:
            # Leaf masses differ a little in tone and colour, the lit outer
            # ones are lighter, the pockets between them darker.
            mass = self.clump(middle)
            value += 8.*mass - 6.*(1.-exposure)
            hue += 5.*mass
        # Diffuse light turns with the whole tuft, without specular bands
        # along each flat triangle. Keep a little local curl at each margin.
        guide = (along + UP*lift + V(base.x, base.y, 0.)*.006).unit()
        if guide.dot(normal) < 0.:
            guide = guide*(-1.)
        # Recover the proportions of the actual sprig from the scan. Use
        # its stem-to-tip vector as growth axis, reflecting left-hand forks.
        u0, v0 = uv[0]
        dx, dy = uv[3][0]-u0, uv[3][1]-v0
        d2 = dx*dx+dy*dy
        sign = 1 if (uv[1][0]-u0)*dy > (uv[1][1]-v0)*dx else -1
        for i, (u, v) in enumerate(uv):
            x = sign*((u-u0)*dy-(v-v0)*dx)/d2
            t = ((u-u0)*dx+(v-v0)*dy)/d2
            if i in (1, 2, 4, 5):
                x *= rand(.89, 1.11)
                t += rand(-.047, .047)
            depth = arch*(4.*t*(1.-t)) + x*twist*(2.*t-1.) - abs(x)*fold
            p = base + (along*t + across*(x*width) + normal*depth - UP*(fall*t*t))*length
            tone = 213. + value + 24.*t + 8.*min(1., p.z/600.)
            grain = across*(x*1.14) + along*((t-.45)*.88)
            n = (normal + guide*(.98 if self.fir else 1.14) + grain).unit()
            if self.fir:
                tint = colour(tone-52.+hue, tone-9., tone+12.)
            else:
                tint = colour(tone-14.+hue, tone+4., tone+9.-hue*.56-t*14.)
            # Centre the sample on the intended texel, including at the stem.
            mesh.point(p, n, (u+.5)/ATLAS, (v+.5)/ATLAS, tint)
        for i in range(6):
            mesh.faces.append((offset+6, offset+i, offset+(i+1)%6))
        if not self.fir and rim > .55 and self.buds.random() < .42:
            edge, a, b = self.BUDS[fork]
            shoulder = V(*mesh.vertices[offset+edge][:3])
            end = V(*mesh.vertices[offset+3][:3])
            graft = p+(shoulder-p)*a+(end-p)*b
            # A single tilted blade breaks the silhouette of a broad fork.
            rand = self.buds.uniform
            d = (along*rand(.32, .91) + across*(1. if edge==2 else -1.) +
                 normal*rand(-.92, .91)).unit()
            s = (along-d*along.dot(d)).unit()
            self.blade(graft, d, s, rand(5.1, 8.3), (222, 244, 215))
        return p, across, normal

    def fan(self, base, direction, length, roll, hue=0.):
        """A terminal shoot and a staggered lateral, turning independently."""
        rand = self.details.uniform
        axis = direction.unit()
        root = base-axis*.44
        reach = length if self.fir else length-.59*max(0., length-53.)
        p, across, normal = self.sprig(root, axis, roll, reach*rand(.88, 1.075), hue)
        if self.fir:
            return
        sign = self.details.choice((-1., 1.))
        heading = (axis*rand(.27, .73)+across*sign*rand(.36, .86)+normal*rand(-.53, .54)).unit()
        lateral = self.details.random() < .58
        q, side, up = self.sprig(p if lateral else root, heading, roll+sign*rand(.56, 1.45),
                                 length*rand(.49, .74 if lateral else .88), hue-4.)
        split = 73. if self.orchard else 65. if self.upright else 59.
        if length > split:
            # A long shoot divides into separate outer leaflets. Let the
            # lighter new bud project beyond the older, shaded side twig.
            tip = (axis + normal*rand(-.31, .45) - across*sign*rand(.3, .71)).unit()
            self.sprig(p, tip, roll-sign*rand(.63, 1.32), length*rand(.49, .72), hue+7.)
        if length > 51. and self.details.random() < .55:
            d = (side*sign + up*rand(-.84, .73) + heading*rand(-.45, .55)).unit()
            s = (heading - d*d.dot(heading)).unit()
            size = rand(4.5, 7.6)
            # Individual blades matter along the rim and low branches.
            if q.z < 325. or q.x*q.x + q.y*q.y > 139.**2:
                self.blade(q, d, s, size, (225, 251, 198))

    def broadleaf(self, sections, limbs, size, warmth, twigs=(4, 6)):
        # Kept for the finer variant of the same tree (see refine()).
        self.spec = (sections, limbs, size, warmth)
        stem = self.trunk(sections)
        rand = self.uniform

        def spray(p, heading, side, lift, length, hue, keep=False):
            if self.gaps:
                mass = self.clump(p)
                # Leave the twig bare where the field is low. The leading
                # shoot of each limb always stays.
                if not keep and mass < self.gaps-.62:
                    return
                length *= 1.+.2*mass
            if self.droop:
                lift -= self.droop*min(1., sqrt(p.x*p.x+p.y*p.y)/120.)
            # Alternate shoots above and below each fork. Avoid crossed planes.
            for sign in (-1., 1.):
                axis = heading*rand(.51, .92) + side*sign*rand(.23, .79) + UP*(lift+rand(-.41, .47))
                self.fan(p, axis, length*rand(.81, 1.09), sign*rand(.12, 1.72), hue)
            self.fan(p, heading*.58 + side*rand(-.65, .65) + UP*(lift+rand(.35, 1.23)),
                     length*rand(.66, 1.), rand(-1.32, 1.31), hue+4.)

        # Primary limbs are individually posed. Height, azimuth, reach, tip
        # height, sweep and girth determine the competing leaders and gaps.
        primary = []
        for z, degrees, reach, top, sweep, radius in limbs:
            a = radians(degrees)
            d, s = radial(a), radial(a+pi/2.)
            origin = stem(z)
            crown = (top-205.)/300.
            # The orchard crown carries the weight on its lower scaffold.
            # A field maple spreads at the shoulder, an avenue tree stays narrow.
            if self.orchard:
                reach *= 1.15-.08*crown
            elif not self.upright:
                reach *= 1.035+.083*sin(pi*crown)
            rise = top-z
            bow = rand(-.05, .16)
            freq = rand(2.4, 4.)
            pts = []
            radii = []
            for k in range(10):
                t = k/9.
                wave = sin(t*pi)
                along = reach*t*(1.-bow*wave) + wave*rand(-4., 4.)
                bend = sweep*t + wave*(sin(t*freq)*10. + rand(-4., 4.))
                h = t*rise + wave*(.11*rise + 5.*sin(t*5.) + rand(-3., 3.))
                pts.append(origin + d*along + s*bend + UP*h)
                radii.append(radius * ((1.-t)**1.17*.85 + .15) * (1.14 if k == 1 else 1.))
            # Broaden the first exposed ring into a collar at the trunk.
            radii[0] *= 1.49
            pts, radii = soften(pts), soften(radii)
            self.limb(pts, radii, 7 if radius > 4.4 else 5)
            primary.append((pts, a, crown))
            n = self.rng.randint(*twigs)
            for j in range(n):
                t = .26 + .70*(j+rand(-.21, .19))/(n-1)
                p = on_path(pts, t)
                sign = 1. if j%2 else -1.
                angle = a + sign*rand(.46, 1.32)
                ray = radial(angle)
                side = radial(angle+pi/2.)
                lateral = rand(35., 71.) * size * (1.-.24*t)
                growth = rand(.16, .86) + .46*crown
                end = p + ray*lateral + UP*(growth*lateral)
                arc = side*rand(-12., 12.) + UP*rand(-7., 8.)
                shoot = [p, lerp(p, end, .35) + arc*.82,
                         lerp(p, end, .72) + arc*.61 + side*rand(-3., 3.), end]
                r = min(rand(1.3, 2.12), on_path(radii, t)*.70)
                self.limb(shoot, [r*1.14, r*.84, r*.56, .28], 4 if r > 1. else 3)
                hue = warmth + rand(-8., 7.) + crown*5.
                lift = rand(-.39, .18) + crown*.70 - (.20 if self.orchard else 0.)
                length = rand(56., 79.)*size
                spray(end, ray, side, lift, length, hue)
                if self.weep:
                    self.hang(end, ray, length, hue)
                for k in range(2):
                    start = on_path(shoot, rand(.32, .47) if k == 0 else rand(.62, .83))
                    child = radial(angle + (1. if k else -1.)*rand(.46, 1.16))
                    tangent = UP.cross(child)
                    tip = start + child*rand(14., 37.)*size + UP*(rand(-4., 34.) + crown*13.)
                    elbow = lerp(start, tip, .46) + tangent*rand(-4., 4.) + UP*rand(-3., 3.)
                    if (elbow-lerp(start, tip, .46)).length() < 2.45:
                        self.limb([start, tip], [.74, .23], 3)
                    else:
                        self.limb([start, elbow, tip], [.74, .52, .23], 3)
                    spray(tip, child, tangent, lift+rand(-.46, .21), length*rand(.63, .97), hue)
            spray(pts[-1], d, s, .12 + .85*crown, rand(62., 82.)*size, warmth, True)
        # A pair of competing forks flanks the terminal bud. Smaller side
        # twigs can overtake it so the top never forms a single cone.
        p = stem(sections[-1][2])
        for k in range(6):
            d = radial(k*2.4)
            q = p+d*(14.+9.*(k%3))+UP*(9.+6.*(k%2))
            self.limb([p, q], [.55, .20], 4)
            spray(q, d, UP.cross(d), rand(.59, 2.18), rand(42., 67.)*size, warmth+7.)
        # Lateral forks fill between the dominant leaders. Their leaves point
        # across the crown, with the older outer shoots bending under gravity.
        for pts, a, crown in primary:
            for t, sign in ((.42, 1.), (.69, -1.), (.88, 1.)):
                p = on_path(pts, t)
                direction = a + sign*rand(1.02, 1.74)
                ray = radial(direction)
                side = UP.cross(ray)
                length = size*rand(43., 71.)
                q = p + ray*length + UP*(rand(-16., 45.)+24.*crown)
                elbow = lerp(p, q, .51) + UP*rand(-7., 13.) + side*rand(-8., 8.)
                self.limb([p, elbow, q], [1.32 if t < .7 else .74, .66, .32], 4 if t < .7 else 3)
                spray(q, ray, side, rand(-.49, .27), rand(52., 83.)*size, warmth-5.)
                self.fan(elbow, ray + UP*rand(-.7, .82), length, sign*rand(.5, 1.32), warmth)

    def hang(self, p, ray, length, hue):
        """Thin strings under a twig, as on a silver birch."""
        rand = self.uniform
        for _ in range(self.rng.randint(1, self.weep)):
            d = (ray*rand(.25, .8) + radial(rand(0., tau))*.4).unit()
            drop = rand(30., 66.)
            pts = [p, p + d*(drop*.24) - UP*(drop*.17), p + d*(drop*.40) - UP*(drop*.55),
                   p + d*(drop*.46) - UP*drop]
            self.limb(pts, [.42, .34, .26, .16], 3)
            for t in (.42, .7, 1.):
                q = on_path(pts, t)
                self.fan(q, d*.35 - UP + radial(rand(0., tau))*.32, length*rand(.5, .72), rand(-1.4, 1.4), hue)

    def scots_pine(self, fine=True):
        """Kiefer: a long bare stem, a few crooked limbs and an irregular,
        flattened crown of needle tufts in the upper third."""
        rand = self.uniform
        r = 10.4
        lean = radial(self.phase)
        sections = [(0., 0., -12., r*1.5), (0., 0., 1., r*1.42), (.6, .3, 15., r*1.13)]
        for z in range(38, 548, 24):
            sway = 7.*sin(z*.0075+self.phase) + .018*z
            sections.append((lean.x*sway + 3.*sin(z*.021), lean.y*sway + 3.*cos(z*.017), float(z),
                             r*(1.-z/660.)))
        sections.append((lean.x*16., lean.y*16., 556., 1.2))
        stem = self.trunk(sections)
        # Stubs of shed limbs on the bare stem.
        for j in range(9 if fine else 4):
            d = radial(self.phase + j*2.4)
            p = stem(rand(120., 300.))
            q = p + d*rand(10., 30.) + UP*rand(-3., 8.)
            self.limb([p, lerp(p, q, .55) + UP*2., q], [1.9, 1.4, .8], 5)

        def tuft(p, axis, scale):
            # Needles stand around the shoot. Fronds fan out and up.
            axis = axis.unit()
            side = axis.cross(UP)
            side = side.unit() if side.length() > .01 else X
            other = axis.cross(side)
            count = 8 if fine else 5
            turn = rand(0., tau)
            for i in range(count):
                a = turn + tau*i/count + rand(-.3, .3)
                ray = side*cos(a) + other*sin(a)
                self.fan(p, axis*rand(.35, .8) + ray, scale*rand(.8, 1.15), a + rand(-.5, .5))
            self.fan(p, axis + UP*.3, scale*.9, rand(-1., 1.))

        count = 13 if fine else 8
        for i in range(count):
            t = i/(count-1.)
            z = 318. + 214.*t**.9 + rand(-9., 9.)
            a = self.phase + i*2.399963 + rand(-.3, .3)
            d, side = radial(a), radial(a+pi/2.)
            origin = stem(min(z, 548.))
            reach = (150. - 86.*t)*rand(.8, 1.18)
            rise = (64. - 30.*t)*rand(.5, 1.3)
            kink = rand(-22., 22.)
            pts, radii = [], []
            for k in range(8):
                u = k/7.
                bend = sin(u*pi)*kink + sin(u*9.+a)*5.
                # Out and slightly down first, the end turns up.
                h = rise*(u**1.8) - 14.*sin(u*pi)*(1.-t)
                pts.append(origin + d*(reach*u) + side*bend + UP*h)
                radii.append((4.9-2.6*t)*((1.-u)**1.1*.86+.14))
            radii[0] *= 1.4
            self.limb(pts, radii, 6)
            twigs = (6 if fine else 4) - int(2*t)
            for j in range(twigs):
                u = .34 + .62*(j+rand(-.2, .2))/max(1, twigs-1)
                p = on_path(pts, min(u, .98))
                sign = 1. if j % 2 else -1.
                ray = radial(a + sign*rand(.5, 1.3))
                length = rand(34., 62.)*(1.-.3*t)
                q = p + ray*length + UP*rand(14., 40.)
                elbow = lerp(p, q, .5) + UP*rand(-5., 3.) + side*rand(-4., 4.)
                self.limb([p, elbow, q], [1.25, .9, .5], 4)
                tuft(q, ray*.5 + UP, rand(40., 54.))
                tuft(elbow, ray*.3 + UP, rand(30., 42.))
            tuft(pts[-1], d*.6 + UP, rand(44., 58.))
        top = stem(552.)
        for i in range(4 if fine else 2):
            d = radial(self.phase + i*1.7)
            q = top + d*rand(16., 34.) + UP*rand(4., 18.)
            self.limb([stem(540.), q], [.9, .4], 4)
            tuft(q, d*.3 + UP, rand(40., 52.))
        tuft(top, UP, 46.)

    def conifer(self, young, fine=False):
        rand = self.uniform
        r = 9.5 if young else 10.6
        # The finer variant has closer whorls, one more arm in each and
        # shorter sprays, so the layered outline stays the same.
        levels = (13 if young else 15) + (5 if fine else 0)
        low = 106. if young else 204.
        stem = self.trunk([(0., 0., -12., r*1.43), (0., 0., 1., r*1.43), (.5, .2, 14., r*1.14)] +
                          [(2.3*sin(z*.014), 4.2*cos(z*.011), z, r*(1.-z/604.))
                           for z in range(34, 590, 23)])
        # Occasional snapped limbs remain below the lowest live whorl.
        for j in range(6 if young else 13):
            d = radial(self.phase + j*2.4)
            p = stem(rand(42., low-4.))
            q = p + d*rand(13., 34.) - UP*rand(.2, 9.)
            self.limb([p, lerp(p, q, .55) + UP*2.2, q], [1.73, 1.31, .75], 6)
        for i in range(levels):
            frac = i/(levels-1)
            z = lerp(low, 551., frac) + rand(-8., 8.)
            phase = i*2.399963 + self.phase + rand(-.24, .24)
            arms = self.rng.randint(5, 7) - int(frac > .81) + int(fine and frac < .7)
            for j in range(arms):
                a = phase + tau*j/arms + rand(-.24, .24)
                d, side = radial(a), radial(a+pi/2.)
                base = stem(z + rand(-7., 7.))
                reach = (119. if young else 118.) * (1.-frac*.91)**.98
                reach *= 1.+.117*cos(i*2.53)
                reach *= rand(.76, 1.19)*(1.+.093*cos(3.*a+self.phase))
                sag = rand(.06, .13) + (.08 if not young else .01)
                lift = -.24 + frac*.58 + rand(-.10, .086) + (.19 if young else 0.)
                sweep = rand(-.18, .18)
                path = []
                for k in range(6):
                    t = k/5.
                    w = sin(t*pi)
                    path.append(base + (d*t + side*(sweep*t*t + w*rand(-.035, .035)) +
                                        UP*(t*lift - w*sag + w*rand(-.021, .021)))*reach)
                r = rand(1.52, 2.04)*(1.-.66*frac)
                self.limb(path, [r*f for f in (1.22, 1., .86, .65, .43, .22)], 5 if r > 1.3 else 4)
                count = 8 - int(2.*frac) + (2 if fine else 0)
                length = rand(68., 88.) * (1.-.61*frac) * (.86 if fine else 1.)
                for k in range(count):
                    t = (k+rand(.93, 1.43))/(count+1)
                    sign = 1. if k%2 else -1.
                    pt = on_path(path, t)
                    angle = a + sign*rand(.51, 1.37)
                    branch = radial(angle)
                    out = .86+.31*(1.-t)
                    fall = (lift - sag*1.57) * (1.-.65*t) + rand(-.28, .27)
                    axis = branch*out + UP*fall
                    self.fan(pt, axis, length*rand(.74, 1.13), sign*rand(.04, .63 if young else 1.19))
                    # Young spruce: horizontal fans. Older comb spruce:
                    # long curtains hang from the lower whorls. Both forms
                    # have shorter, upward-turning tips near the leader.
                    if k%3 or frac < .23:
                        down = fall - rand(.24, .84) + frac*.77
                        step = .65
                        if not young:
                            down -= 1.12*(1.-frac)
                            step = .21+.45*frac
                        self.fan(pt, d*step + side*sign*rand(.13, .55) + UP*down,
                                 length*rand(.76, 1.07), -sign*rand(.47, 1.41))
                self.fan(path[-1], d + UP*(lift+rand(.08, .39)), length*.92, rand(-.79, .79))
        for i in range(13):
            self.fan(stem(539.+i*3.), radial(i*2.4)*(1.-i*.074) + UP, rand(24., 37.), rand(-1.1, 1.1))
        # New shoots in the upper internodes partially hide the leader.
        if young:
            for i in range(108 if fine else 72):
                p = stem(rand(286., 531.))
                d = radial(2.4*i)
                reach = 55. - .09*(p.z-286.)
                q = p + d*reach + UP*rand(-8., 14.)
                self.limb([p, q], [.78, .35], 4)
                for sign in (-1., 1.):
                    axis = d*.71 + UP.cross(d)*sign*.63 + UP*rand(-.51, .41)
                    self.fan(q, axis, reach*1.35, sign*rand(.14, 1.19))
                self.fan(p, d + UP*.23, reach*1.39, rand(-1., 1.))


def scaffold(seed, count, z0, z1, reach0, reach1, shape, rise0, rise1, top, girth0, girth1, sweep=24.):
    """Limbs in a spiral up the stem: (height, azimuth, reach, tip height,
    sweep, radius). shape(t) gives the outline of the crown from 0 to 1."""
    plan = Random(seed)
    limbs = []
    for i in range(count):
        t = i/(count-1.)
        z = z0 + (z1-z0)*t**.93
        reach = (reach0 + reach1*shape(t))*plan.uniform(.85, 1.15)
        rise = lerp(rise0, rise1, t)*plan.uniform(.78, 1.25)
        limbs.append((round(z, 1), round((i*137.5 + plan.uniform(-18., 18.)) % 360., 1), round(reach, 1),
                      round(max(min(z + rise, top), z + 36.), 1), round(plan.uniform(-sweep, sweep), 1),
                      round(lerp(girth0, girth1, t) + plan.uniform(-.3, .3), 2)))
    return limbs


def refine(base_id, name, seed, coarse, twigs=(6, 8)):
    """The same trunk and scaffold with a limb between each pair of the old
    ones, more twigs on each and smaller sprays. The outline and the root
    pivot stay those of the coarse tree, so either mesh fits the same place."""
    sections, limbs, size, warmth = coarse.spec
    plan = Random(seed+1)
    ordered = sorted(limbs)
    extra = []
    for a, b in zip(ordered, ordered[1:]):
        z = .5*(a[0]+b[0]) + plan.uniform(-6., 6.)
        # Opposite the bisector of its neighbours, where the crown is open.
        mid = radians(.5*(a[1]+b[1]) + (180. if abs(a[1]-b[1]) < 180. else 0.))
        degrees = (degrees_of(mid) + plan.uniform(-38., 38.)) % 360.
        reach = .5*(a[2]+b[2])*plan.uniform(.72, .9)
        top = min(.5*(a[3]+b[3]) + plan.uniform(-14., 10.), max(a[3], b[3]))
        extra.append((round(z, 1), round(degrees, 1), round(reach, 1), round(max(top, z+24.), 1),
                      round(plan.uniform(-22., 22.), 1), round(.5*(a[5]+b[5])*plan.uniform(.68, .84), 2)))
    tree = Tree(base_id, name, seed, upright=coarse.upright, orchard=coarse.orchard)
    # Near the house the crown is built from leaf masses with sky between.
    tree.gaps, tree.droop = .27, .08
    # Shorter sprays draw the crown in. A little more reach on every limb
    # gives the fine tree the width of the coarse one again.
    scaffold = [(z, a, round(reach*1.07, 1), top, sweep, r) for z, a, reach, top, sweep, r in sorted(list(limbs)+extra)]
    tree.broadleaf(sections, scaffold, size*.84, warmth, twigs=twigs)
    return tree


def degrees_of(angle):
    return angle*180./pi


def build():
    # Three distinct habits for the gardens: spreading, orchard and upright.
    field = Tree(60, 'TreeField', 123)
    field.broadleaf([
        (0, 0, -12, 18), (0, 0, 1, 17.4), (.6, -.2, 15, 14.2), (1, -2, 35, 11.5),
        (4, -2, 68, 10.8), (2, -1, 105, 10.5), (-2, -1, 133, 10), (-5, -4, 163, 10.2),
        (-5, -6, 178, 9.5), (1, -12, 208, 8.5), (9, -15, 238, 7.4), (7, -13, 267, 6.9),
        (-2, -6, 304, 5.7), (0, 2, 327, 5.3), (11, 6, 349, 4.4), (18, 16, 377, 3.8),
        (15, 19, 424, 3.1), (12, 27, 445, 2.4), (21, 33, 470, 1.8), (26, 34, 502, .6)
    ], [
        (162, 34, 115, 228, 15, 5.5), (179, 201, 111, 280, -11, 5.7),
        (199, 300, 127, 307, 7, 5.7), (232, 111, 100, 292, -30, 4.6),
        (249, 253, 109, 361, 25, 4.8), (274, 12, 118, 357, -12, 4.7),
        (293, 162, 121, 375, -4, 4.5), (320, 61, 93, 432, 29, 4.),
        (349, 223, 91, 457, -17, 3.7), (372, 316, 83, 446, 8, 3.3),
        (401, 124, 72, 473, -9, 2.7), (426, 7, 45, 490, 21, 2.4)
    ], 1., 2.)
    orchard = Tree(62, 'TreeOrchard', 7723)
    orchard.broadleaf([
        (0, 0, -12, 20), (0, 0, 1, 18.5), (-.2, .5, 13, 16), (-3, 2, 33, 13.3),
        (-7, 4, 64, 12.5), (-6, 9, 86, 11.9), (-1, 11, 107, 12.2), (4, 12, 129, 10.7),
        (3, 15, 158, 9.3), (-2, 23, 183, 8.2), (1, 31, 208, 7.3), (16, 36, 239, 5.9),
        (17, 32, 265, 5.), (12, 19, 286, 4.7), (23, 14, 319, 4.), (20, 6, 355, 3.4),
        (10, 4, 391, 2.7), (17, -8, 425, 1.4), (9, -17, 447, .65)
    ], [
        (115, 344, 153, 217, 14, 6.1), (128, 169, 144, 256, -24, 6.7),
        (149, 249, 130, 279, -22, 5.9), (178, 73, 111, 245, 23, 5.4),
        (192, 27, 124, 306, 12, 4.9), (217, 292, 153, 328, 18, 4.8),
        (233, 142, 113, 315, -13, 4.6), (252, 206, 132, 352, 19, 4.4),
        (280, 353, 111, 384, -4, 4.), (295, 83, 99, 410, 31, 3.6),
        (320, 252, 97, 413, 21, 3.2), (363, 154, 87, 431, 3, 2.5)
    ], 1.06, -6.)
    avenue = Tree(64, 'TreeAvenue', 368)
    avenue.broadleaf([
        (0, 0, -12, 16.), (0, 0, 1, 15.), (-1, 0, 20, 12.), (-2, -2, 44, 10.7),
        (-4, -3, 72, 10.3), (-4, -1, 107, 9.8), (0, -1, 134, 9.5), (1, 2, 171, 9.2),
        (4, 0, 208, 9.), (1, 2, 231, 8.2), (-4, 7, 261, 7.4), (-2, 6, 293, 6.1),
        (4, 7, 325, 5.8), (6, 2, 362, 4.9), (5, -4, 398, 4.2), (-4, -11, 431, 3.3),
        (-3, -17, 465, 2.8), (3, -20, 498, 1.8), (2, -13, 527, .7)
    ], [
        (201, 79, 74, 264, 9, 4.7), (210, 218, 91, 302, -15, 5.2),
        (239, 346, 103, 322, -6, 5.), (252, 132, 109, 348, 5, 4.8),
        (275, 266, 96, 357, 16, 4.5), (291, 30, 97, 388, -12, 4.4),
        (315, 186, 93, 421, 3, 4.4), (347, 83, 92, 443, 17, 4.1),
        (369, 304, 80, 455, -9, 3.5), (404, 224, 76, 480, 17, 3.1),
        (426, 7, 59, 501, 6, 2.8), (451, 121, 51, 516, 19, 2.3)
    ], .89, -12.)
    # An old street lime for the Lindenallee, authored at about 15 m. It has
    # twice the scaffold limbs and smaller shoots than the garden trees, so
    # the leaves keep their size when the 600 cm mesh is scaled 2.5 times.
    linde = Tree(106, 'TreeLinde', 9141, upright=True)
    linde.gaps, linde.droop = .22, .12
    plan = Random(9142)
    limbs = []
    for i in range(32):
        t = i/31.
        z = 148. + 352.*t**.92
        shape = sin(pi*(.10 + .84*t))**.72
        reach = (52. + 104.*shape)*plan.uniform(.86, 1.14)
        rise = (38. + 58.*(1.-t))*plan.uniform(.8, 1.25) + 26.*t
        limbs.append((round(z, 1), round((i*137.5 + plan.uniform(-17., 17.)) % 360., 1), round(reach, 1),
                      round(min(z + rise, 566.), 1), round(plan.uniform(-24., 24.), 1),
                      round(6.4 - 3.7*t + plan.uniform(-.3, .3), 2)))
    linde.broadleaf([
        (0, 0, -12, 15.5), (0, 0, 1, 14.4), (.4, -.3, 18, 11.6), (-1, -1, 46, 10.4),
        (-2, 0, 84, 9.9), (-1, 2, 122, 9.6), (1, 3, 150, 9.5), (3, 1, 186, 9.0),
        (2, -2, 224, 8.3), (-1, -4, 262, 7.5), (-3, -2, 300, 6.7), (-2, 2, 338, 5.9),
        (1, 4, 376, 5.0), (3, 3, 414, 4.2), (2, -1, 452, 3.4), (-1, -3, 490, 2.6),
        (-2, -1, 524, 1.7), (0, 1, 552, .7)
    ], limbs, .62, -4., twigs=(7, 9))
    # The same lime for the far end of the street: every other scaffold limb,
    # fewer twigs and larger sprays. A third of the triangles at 40 m and more.
    far = Tree(120, 'TreeLindeFar', 9141, upright=True)
    far.droop = .12
    far.broadleaf(linde.spec[0], limbs[::2], .92, -4., twigs=(4, 5))
    # A standard apple for the Streuobstwiese: a short stem, a low and wide
    # scaffold, more limbs and twigs than the garden orchard tree.
    apfel = Tree(108, 'TreeApfel', 5527, upright=False, orchard=True)
    apfel.gaps, apfel.droop = .30, .16
    plan = Random(5528)
    limbs = []
    for i in range(19):
        t = i/18.
        z = 118. + 262.*t**.95
        shape = sin(pi*(.04 + .78*t))**.45
        reach = (70. + 96.*shape)*plan.uniform(.85, 1.15)
        rise = (64. + 42.*t)*plan.uniform(.75, 1.25)
        limbs.append((round(z, 1), round((i*137.5 + plan.uniform(-20., 20.)) % 360., 1), round(reach, 1),
                      round(min(z + rise, 470.), 1), round(plan.uniform(-30., 30.), 1),
                      round(6.6 - 3.6*t + plan.uniform(-.3, .3), 2)))
    apfel.broadleaf([
        (0, 0, -12, 21), (0, 0, 1, 19.2), (.3, -.4, 14, 16.4), (2, -1, 36, 14.),
        (5, -3, 66, 13.2), (4, -7, 92, 12.8), (0, -9, 118, 12.6), (-4, -8, 142, 11.),
        (-5, -4, 172, 9.6), (-2, 2, 204, 8.4), (3, 6, 236, 7.2), (8, 5, 270, 6.),
        (9, -1, 304, 4.9), (4, -6, 338, 3.9), (-2, -5, 372, 3.), (-5, 1, 404, 2.1),
        (-1, 6, 432, 1.2), (4, 4, 452, .65)
    ], limbs, .9, -6., twigs=(5, 8))
    spruce = Tree(66, 'TreeSpruce', 365)
    spruce.conifer(True)
    old = Tree(68, 'TreeSpruceHigh', 443)
    old.conifer(False)
    # Finer meshes of the five garden trees for the plot and its direct
    # neighbours. The id is the coarse one plus 50. Distant trees keep the
    # lighter meshes above.
    fine = [refine(110, 'TreeFieldFine', 1123, field), refine(112, 'TreeOrchardFine', 8723, orchard),
            refine(114, 'TreeAvenueFine', 1368, avenue)]
    young = Tree(116, 'TreeSpruceFine', 1365)
    young.conifer(True, fine=True)
    high = Tree(118, 'TreeSpruceHighFine', 1443)
    high.conifer(False, fine=True)
    more = species()
    return [mesh for tree in (field, orchard, avenue, spruce, old, linde, apfel, *fine, young, high, far, *more)
            for mesh in tree.finish()]


def species():
    """Four more trees of German gardens and villages, each as a near mesh
    and a lighter far one: silver birch 122/124, Norway maple 30/32, Scots
    pine 34/36, cherry 38/58 (leaves are the id plus one). The game keeps
    the model id in seven bits, so the free ids below 127 are used."""
    trees = []
    # Birke: slender white stem with a gentle S, steep limbs, small leaves
    # and hanging strings. An open crown, the sky shows through.
    stem = [(0, 0, -12, 12.5), (0, 0, 1, 11.6), (.5, .3, 16, 9.2), (2, 1, 44, 8.3), (5, 2, 84, 7.9),
            (7, 1, 126, 7.5), (6, -2, 170, 7.), (3, -4, 214, 6.4), (1, -3, 258, 5.8), (2, 0, 302, 5.1),
            (4, 2, 346, 4.4), (5, 1, 390, 3.7), (3, -2, 434, 3.), (1, -3, 476, 2.2), (2, -1, 514, 1.4),
            (3, 1, 546, .7)]
    limbs = scaffold(4412, 20, 212., 508., 24., 66., lambda t: sin(pi*(.16+.8*t))**.9, 92., 62., 572., 4., 1.9)
    for base, name, part, size, twigs, weep, rings in ((122, 'TreeBirke', limbs, .6, (6, 8), 1, 6.),
                                                      (124, 'TreeBirkeFar', limbs[::2], .88, (3, 4), 1, 12.)):
        tree = Tree(base, name, 4411, upright=True, orchard=False, birch=True)
        tree.gaps, tree.droop, tree.weep, tree.rings = .42 if base == 122 else 0., .3, weep, rings
        tree.broadleaf(stem, part, size, 3., twigs=twigs)
        trees.append(tree)
    # Spitzahorn: a stout stem that forks low, a broad dense dome, large leaves.
    stem = [(0, 0, -12, 19), (0, 0, 1, 17.6), (.4, -.3, 15, 14.6), (-1, -2, 40, 12.6), (-3, -2, 74, 12.),
            (-2, 1, 108, 11.8), (1, 3, 140, 11.6), (3, 2, 172, 10.6), (2, -2, 206, 9.4), (-1, -4, 242, 8.2),
            (-3, -1, 280, 7.), (-1, 3, 318, 5.9), (2, 4, 356, 4.8), (3, 1, 394, 3.8), (1, -2, 432, 2.8),
            (-1, -2, 468, 1.8), (0, 0, 500, .7)]
    limbs = scaffold(6204, 20, 150., 430., 78., 96., lambda t: sin(pi*(.08+.8*t))**.6, 58., 70., 548., 6.6, 2.6)
    for base, name, part, size, twigs in ((30, 'TreeAhorn', limbs, 1.12, (6, 8)),
                                          (32, 'TreeAhornFar', limbs[::2], 1.45, (4, 5))):
        tree = Tree(base, name, 6203, upright=False, orchard=False)
        tree.gaps, tree.droop = .22 if base == 30 else 0., .1
        tree.broadleaf(stem, part, size, -2., twigs=twigs)
        trees.append(tree)
    # Kiefer.
    for base, name, fine in ((34, 'TreeKiefer', True), (36, 'TreeKieferFar', False)):
        tree = Tree(base, name, 2917, pine=True)
        tree.scots_pine(fine)
        trees.append(tree)
    # Kirsche: taller than the apple, limbs rise steeply into a vase, the
    # leaves hang a little. Reddish-grey bark.
    stem = [(0, 0, -12, 17), (0, 0, 1, 15.8), (.3, .4, 14, 13.2), (1, 2, 38, 11.4), (2, 3, 70, 10.8),
            (1, 5, 102, 10.5), (-1, 6, 134, 10.3), (-3, 4, 160, 9.4), (-3, 1, 190, 8.4), (-1, -2, 224, 7.4),
            (2, -3, 260, 6.4), (4, -1, 298, 5.4), (4, 3, 336, 4.4), (2, 5, 374, 3.5), (-1, 4, 412, 2.6),
            (-2, 1, 448, 1.7), (-1, -1, 480, .7)]
    limbs = scaffold(3392, 18, 140., 410., 58., 70., lambda t: sin(pi*(.1+.75*t))**.6, 120., 80., 545., 5.8, 2.4)
    for base, name, part, size, twigs in ((38, 'TreeKirsche', limbs, .92, (5, 7)),
                                          (58, 'TreeKirscheFar', limbs[::2], 1.25, (4, 5))):
        tree = Tree(base, name, 3391, upright=False, orchard=False)
        tree.gaps, tree.droop, tree.cast = .30 if base == 38 else 0., .22, (12., -4., -10.)
        tree.broadleaf(stem, part, size, -3., twigs=twigs)
        trees.append(tree)
    return trees


if __name__ == '__main__':
    meshes = build()
    target = Path(__file__).resolve().parents[1] / 'SourceArt' / 'Models' / 'tree.json'
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps({'meshes': meshes}, separators=(',', ':'), allow_nan=False), encoding='utf-8')
    for data in meshes:
        print(data['id'], data['name'], len(data['vertices']), 'vertices,', len(data['triangles']), 'triangles')
