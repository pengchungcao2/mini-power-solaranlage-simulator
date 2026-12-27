"""Build the Isar-Inn hill country for SolarNature.inl. No third-party packages.

Work in metres, with +Z up. The authored building plots, road and garden stay
flat in the middle. Bake the varied fields, tree stands and distant silhouettes
once, including their colours, rather than spawn a component for each tree.
"""
import json
from bisect import bisect_right
from math import atan2, ceil, cos, exp, hypot, pi, sin, sqrt, tau
from pathlib import Path
from random import Random
from typing import NamedTuple


class V(NamedTuple):
    x: float
    y: float
    z: float

    def __add__(a, b):
        return V(a.x+b.x, a.y+b.y, a.z+b.z)

    def __sub__(a, b):
        return V(a.x-b.x, a.y-b.y, a.z-b.z)

    def __mul__(a, k):
        return V(a.x*k, a.y*k, a.z*k)

    def dot(a, b):
        return a.x*b.x+a.y*b.y+a.z*b.z

    def cross(a, b):
        return V(a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x)

    def unit(a):
        return a*(1/sqrt(a.dot(a)))


UP = V(0., 0., 1.)


def radial(a):
    return V(cos(a), sin(a), 0.)


def blend(a, b, t):
    return a+(b-a)*t


def fade(a, b, x):
    t = min(1., max(0., (x-a)/(b-a)))
    return t*t*(3.-2.*t)


def mix(a, b, t):
    return tuple(blend(x, y, t) for x, y in zip(a, b))


def shade(rgb, gain=1., mist=0.):
    return tuple(max(0, min(255, round(blend(c*gain, s, mist))))
                 for c, s in zip(rgb, (122, 145, 157)))


class Mesh:
    def __init__(self, number, name, finish='plain'):
        self.name = name
        self.vertices, self.faces = [], []
        self.data = dict(id=number, name=name, finish=finish,
                         vertices=self.vertices, triangles=self.faces)

    def point(self, p, n, u, v, tint):
        n = n.unit()
        self.vertices.append([round(p.x*100, 2), round(p.y*100, 2), round(p.z*100, 2),
                              round(n.x, 5), round(n.y, 5), round(n.z, 5),
                              round(u, 5), round(v, 5), *tint])
        return len(self.vertices)-1

    def quad(self, a, b, c, d):
        self.faces.extend(((a, b, c), (c, d, a)))

    def face(self, tint, a, b, c, d=None):
        n = (b-a).cross(c-a)
        i = self.point(a, n, 0., 1., tint)
        self.point(b, n, 1., 1., tint)
        self.point(c, n, 1., 0., tint)
        if d is None:
            self.faces.append((i, i+1, i+2))
        else:
            self.point(d, n, 0., 0., tint)
            self.quad(i, i+1, i+2, i+3)

    def validate(self):
        for i, j, k in self.faces:
            a, b, c = (self.vertices[l] for l in (i, j, k))
            p, q, r = (V(*v[:3]) for v in (a, b, c))
            cross = (q-p).cross(r-p)
            normal = V(*a[3:6])+V(*b[3:6])+V(*c[3:6])
            assert cross.dot(normal) > 0, (self.name, i, j, k)
            det = (b[6]-a[6])*(c[7]-a[7])-(b[7]-a[7])*(c[6]-a[6])
            assert abs(det) > 1e-10, (self.name, 'uv', i, j, k)
        assert self.faces
        print(f'{self.name:18} {len(self.vertices):6} vertices {len(self.faces):6} triangles')
        return self.data


# The end of the paved street lines up with the field grid at x=-12.30 m.
# Crossings between crop varieties share positions, but not vertex colour.
XS = (-410, -336, -259, -188, -143, -96, -71, -47, -29, -17.01, -15.55,
      -9.05, -7.59, 18, 47, 76, 115, 163, 216, 267, 341, 410)
YS = (-410, -331, -252, -189, -141, -97, -68, -48, -22, 16, 48, 77,
      113, 154, 197, 264, 325, 410)
MEADOW = (77, 95, 56)
BARLEY = (134, 108, 48)
OATS = (119, 106, 52)
STUBBLE = (126, 111, 71)
GRASSES = (MEADOW, (72, 91, 43), (92, 102, 51), (75, 96, 48),
           (64, 83, 47), (86, 102, 51), (60, 82, 45), (101, 109, 57))

# A gravel network follows field boundaries instead of cutting across the
# meadows. The first pair meet the back lane where it leaves the gardens.
# (normal axis, centre, first station, last station, wheel-track contrast)
PATHS = ((0, 20.9, 48., 113., 1.), (0, 20.9, -141., -48., .97),
         (1, 113., -9.05, 165., .94), (0, 163., 113., 180., .78),
         (1, 77., 20.9, 117., .62), (0, 115., 77., 115., .69),
         (1, -68., -9.05, 181., .85), (1, -97., -151., -15.55, .91),
         (1, 154., -125., -15.55, .83), (1, 64., 115., 281., .77),
         (0, 115., 64., 77., .63), (0, 20.9, 113., 218., .62),
         (1, 197., 17., 127., .72), (1, -141., 20.9, 106., .64))
HAY = ((18., 77.), (47., -68.), (76., 16.), (-96., 48.), (-71., -97.))


def ground(u, v):
    """Warp field boundaries into long, slight bends; maintain the road width."""
    x = u+fade(55, 169, abs(v))*(14*sin(v/56.)+.093*v-3.1*cos(v/22.))
    y = v+fade(51, 135, abs(u))*(11.8*sin(u/48.)+.124*u+3.1*sin(u/23.))
    edge = max(abs(u)-47., abs(v)-48.)
    r = hypot(x, y)
    hills = (1.8+.012*r+1.23*sin(.023*x+.019*y)+1.6*cos(.038*x-.027*y)
             +.63*sin(.051*x+.066*y)+2.35*sin(.013*x-.017*y))
    hills += 3.8*exp(-((x-290)/69.)**2-((y-103)/66.)**2)
    hills += 4.2*exp(-((x-60)/47.)**2-((y-255)/44.)**2)
    # The playable lawn ends at -1 cm, the asphalt at +0.5 cm. The
    # carriageway stays dead flat between both dropped crossings.
    verge = abs(u+12.3)
    road = 1.-fade(3.25, 4.71, verge)
    ditch = (1.-fade(.18, .86, abs(verge-4.45)))*fade(48., 65., abs(v))
    z = -.01+.015*road-.146*ditch+.165*fade(0., 8., edge)
    z += max(.016*r, hills)*fade(0., 129., edge)
    z += fade(1., 29., edge)*(.143*sin(.128*x+.057*y)+.087*cos(.171*y-.083*x))
    return V(x, y, z)


def cuts(a, b):
    pitch = 4.3 if max(abs(a), abs(b)) <= 117 else 8.5 if max(abs(a), abs(b)) < 240 else 17.
    steps = ceil((b-a)/pitch)
    return [blend(a, b, i/steps) for i in range(steps+1)]


def plot_grid(edges):
    return [u for a, b in zip(edges, edges[1:]) for u in cuts(a, b)[:-1]]+[edges[-1]]


GRID_U, GRID_V = plot_grid(XS), plot_grid(YS)


def soil(u, v):
    """Interpolate the same triangle diagonal used by the rendered slopes."""
    i, j = bisect_right(GRID_U, u), bisect_right(GRID_V, v)
    a, b = GRID_U[i-1:i+1]
    c, d = GRID_V[j-1:j+1]
    s, t = (u-a)/(b-a), (v-c)/(d-c)
    corner = ground(b, c) if s > t else ground(a, d)
    return ground(a, c)*(1.-max(s, t))+ground(b, d)*min(s, t)+corner*abs(s-t)


def in_track(u, v, paths=PATHS):
    result = 0.
    for axis, centre, start, end, contrast in paths:
        across, along = (v, u) if axis else (u, v)
        distance = abs(across-centre)
        if distance >= 1.65 or along < start or along > end:
            continue
        wheel = 1.-fade(.16, .63, abs(distance-.82))
        dust = (.24+.76*wheel)*(1.-fade(1.02, 1.6, distance))
        result = max(result, contrast*dust)
    return result


def asphalt(u, v):
    """Worn wheel paths, patched utility cuts and pale country road edges."""
    x = u+12.3
    shoulder = fade(48., 63., abs(v))
    wear = cos(1.6*v+1.9*x)+.7*sin(.97*v-8.*x)+.57*cos(5.3*x+.43*v)
    track = abs(abs(x)-1.51)-.79+.046*sin(v*.51)
    tone = 1.+.026*wear-.074*(1.-fade(.12, .48, abs(track)))
    tone -= .094*fade(2.58, 3.24, abs(x))
    # Shallow, darker utility reinstatements beyond the unloading bay.
    if -18.60 <= v <= -17.48 or 24.31 <= v <= 25.37:
        tone *= .92
    aggregate = mix((80, 83, 88), (96, 95, 90), shoulder*.46)
    stone = mix(aggregate, (116, 113, 99), shoulder*fade(2.92, 3.24, abs(x)))
    return shade(stone, tone)


def fields(mesh, shade_map=None):
    for left, right in zip(XS, XS[1:]):
        centre = (left+right)*.5
        lane = left == -15.55
        verge = left == -17.01 or right == -7.59
        for low, high in zip(YS, YS[1:]):
            if not lane and left >= -47 and right <= 47 and low >= -48 and high <= 48:
                continue
            rng = Random(6218+round(left*2000+low))
            near = hypot(centre, (low+high)*.5)
            crop = rng.choice(GRASSES+(BARLEY, OATS, OATS))
            if (left, low) in ((47, 48), (-96, -97), (115, 77), (18, 113)):
                crop = BARLEY
            if (left, low) in ((47, 16), (18, 48), (76, 48), (47, -22)):
                crop = GRASSES[3]
            if (left, low) in HAY:
                crop = STUBBLE
            if verge:
                crop = (89, 92, 55)
            us, vs = cuts(left, right), cuts(low, high)
            columns, rows = us[:], vs[:]
            # New bands use the existing surface profile, including the plot
            # edges. An adjoining field need not have the same furrow count.
            def cut(axis, point):
                values = rows if axis else columns
                if values[0] < point < values[-1] and min(abs(p-point) for p in values) > .036:
                    values.insert(-1, point)

            village_turn = low==197 and left in (18,47)
            paths = []
            marks = []
            axis = int(rng.random() < .36)
            if lane:
                columns = [-12.30+x for x in (-3.25, -2.94, -2.69, -2.46, -2.21, -1.96,
                           -1.51, -1.04, -.81, -.56, -.31, 0., .39, .66, .88, 1.18, 1.76,
                           2.12, 2.38, 2.68, 2.94, 3.25)]
                # Avoid slightly uneven endpoints from summing decimals.
                columns[0], columns[-1] = left, right
                if low >= -48. and high <= 48.:
                    for k in range(int(low)+1, int(high)):
                        cut(1, k)
                    for k in (-18.67, -18.58, -17.50, -17.4, 24.2, 24.34, 25.34, 25.45):
                        cut(1, k)
            elif verge:
                cut(0, centre)
                cut(0, centre+(.43 if centre > -12.3 else -.43))
            else:
                for path in PATHS:
                    normal, mid, start, end, contrast = path
                    a, b, c, d = (low, high, left, right) if normal else (left, right, low, high)
                    if b <= mid-1.6 or a >= mid+1.6 or d <= start or c >= end:
                        continue
                    paths.append(path)
                    for offset in (-1.6, -1.02, -.69, 0., .69, 1.02, 1.6):
                        cut(normal, mid+offset)
                if village_turn:
                    # Refine only the short approach to the church gate.
                    # Its gravel follows the surface without a floating decal.
                    for k in range(21):
                        cut(0,19.+1.54*k)
                        cut(1,210.+1.92*k)
                if near < 198. and crop in (BARLEY, OATS, STUBBLE):
                    a, b = (low, high) if axis else (left, right)
                    spacing = rng.uniform(11., 16.5)
                    wheel = a+.39*spacing
                    while wheel < b-2.:
                        marks.extend((wheel-.78, wheel+.78))
                        for x in marks[-2:]:
                            for offset in (-.43, -.15, .15, .43):
                                cut(axis, x+offset)
                        wheel += spacing
            # A common base grid fixes the interpolation at every boundary.
            grid = [[ground(u, v) for v in vs] for u in us]
            prev = None
            columns.sort()
            rows.sort()
            for col, u in enumerate(columns):
                row = []
                i = max(0, bisect_right(us, u, hi=len(us)-1)-1)
                s = (u-us[i])/(us[i+1]-us[i])
                for j, v in enumerate(rows):
                    k = max(0, bisect_right(vs, v, hi=len(vs)-1)-1)
                    t = (v-vs[k])/(vs[k+1]-vs[k])
                    p = (grid[i][k]*(1.-max(s, t))+grid[i+1][k+1]*min(s, t)
                         +(grid[i+1][k] if s>t else grid[i][k+1])*abs(s-t))
                    n = (ground(u+.28, v)-ground(u-.28, v)).cross(ground(u, v+.28)-ground(u, v-.28))
                    if lane:
                        ink = asphalt(u, v)
                    else:
                        rim = min(u-left, right-u, v-low, high-v)
                        cross, along = (v, u) if axis else (u, v)
                        wave = (.058*cos(.19*u+.053*v)+.033*sin(.43*v-.17*u)
                                +.037*sin(.61*u+.37*v)+rng.uniform(-.041, .041))
                        cutline = min((abs(cross-x) for x in marks), default=1.)
                        rows_shade = .038*sin(1.13*cross+.052*along)
                        light = (1.+wave+rows_shade)*(.82+.18*fade(.14, .43, cutline))
                        light *= .88+.12*fade(0., 2.4, rim) if not verge else 1.
                        # Under the forest canopy grass is sparse and darker.
                        # This is albedo, never a painted directional shadow.
                        if shade_map:
                            trees = shade_map.get((int(u//8), int(v//8)), ())
                            cover = max((1.-((u-a)**2+(v-b)**2)/r2 for a,b,r2 in trees),default=0.)
                            light *= 1.-.24*max(0.,cover)
                        ink = shade(crop, light, .11*fade(165., 485., near))
                        f = fade(0., 9., max(abs(u)-47., abs(v)-48.))
                        ink = mix(MEADOW, ink, f)
                        if paths:
                            ink = mix(ink, (146, 132, 105), in_track(u, v, paths))
                        if village_turn:
                            # Turn around the gable of the lower farmhouse,
                            # ending at the opening in the churchyard wall.
                            bend = max(0.,min(1.,(v-213.)/31.4))
                            route = 20.9+26.5*(1.-(1.-bend)**2.64)
                            width = 1.57+1.62*(1.-bend)**2-.48*fade(234.,244.,v)
                            edge = abs(u-route)/width
                            gravel = fade(1.47,.36,edge)*fade(211.,214.,v)*fade(246.,244.,v)
                            yard = fade(9.4,4.7,hypot(u-27.,v-223.)+wave*7.)
                            ink = mix(ink,(142,130,103),max(.78*gravel,.57*yard))
                        ink = shade(ink)
                    row.append(mesh.point(p, n, col/(len(columns)-1), j/(len(rows)-1), ink))
                    if prev and j:
                        mesh.quad(prev[j-1], row[j-1], row[j], prev[j])
                prev = row


def ridgeline(mesh, layer):
    """Three watersheds at different scales, with a distant limestone crest.

    Scrub, rock and high meadows follow the *local* gradient. In particular
    don't carry a crest normal down a whole column to the base of the hill:
    this painted stripe artefacts across the slopes at low sun angles.
    """
    count, base, distance, rise, bands = (
        (1232, 354., 587., .036, 10),
        (1024, 658., 952., .052, 14),
        (1304, 1150., 1650., .056, 24))[layer]
    phase = (1.3, -2.2, 0.)[layer]
    pine = ((36, 57, 41), (38, 56, 53), (41, 58, 69))[layer]
    pasture = ((76, 91, 51), (67, 83, 59), (78, 90, 81))[layer]
    stone = (108, 110, 108)
    # A warped height field in XY allows spurs to turn or fork as they
    # descend. A displacement based only on azimuth would form radial ribs.
    seed = Random(5553+layer)
    samples = [seed.uniform(-1.,1.) for _ in range(128*128)]

    def noise(x,y):
        a,b = int(x//1),int(y//1)
        s,t = fade(0.,1.,x-a),fade(0.,1.,y-b)
        first,last = (b%128)*128,((b+1)%128)*128
        i,j = a%128,(a+1)%128
        return blend(blend(samples[first+i],samples[first+j],s),
                     blend(samples[last+i],samples[last+j],s),t)

    def flank(a,t):
        p = a+phase
        mass = .056*cos(3*p)+.045*sin(7*a-phase)+.033*cos(11*a+phase)
        radius = blend(base,distance*(1.+mass),t)
        twist = (.045*sin(3.*p+phase)+.012*cos(8.*p+3.*t))*(1.-t)
        pos = radial(a+twist)*radius
        u,v = pos.x/(.111*distance),pos.y/(.111*distance)
        x = u+.38*noise(u*.63,v*.63)-.16*noise(u*2.,v*2.)
        y = v+.39*noise(u*.75,v*.75+21.)+.17*noise(v*2.,u*2.)
        # Rotating successive octaves removes any preferred grid direction.
        valley = noise(.62*x-.79*y,.79*x+.62*y)
        ravine = abs(noise(1.84*x+.93*y,1.84*y-.93*x))
        bench = abs(noise(3.92*y,3.92*x))
        scree = noise(6.7*x-4.1*y,4.1*x+6.7*y)
        crumb = noise(10.3*y+12.6*x,12.6*y-10.3*x)
        mountain = fade(-.08,.87,cos(a-.83)) if layer==2 else 0.
        range_weight = mountain*(.81+.16*sin(16.*a)+.11*cos(9.*a))
        saddle = .20*cos(4*p)+.119*sin(8*p)+.056*cos(13.*p)
        height = rise*(1.+saddle)+.041*range_weight
        spur = .49*valley+.32*(.43-ravine)+.17*(.41-bench)+.061*scree+.029*crumb
        grade = height+(rise+.019*range_weight)*spur
        # The dominant ridge can sit well in front of the final row.
        profile = t*(1.+.13*sin(pi*t))
        z = -3.*(1.-t)+distance*profile*max(.012,grade)
        grain = .68*crumb+.56*scree
        clearing = 1.49*noise(x*2.7+3.,y*2.7-7.)+.32*grain
        return pos+UP*z,clearing,grain,mountain,ravine

    rng = Random(8721+layer)
    strips = []
    for i in range(count):
        a = (i+rng.uniform(-.17, .17))*tau/count
        # Concentrate the vertices where relief breaks the skyline. Jitter
        # each row to prevent rank after rank of regular horizontal bands.
        strip = []
        for j in range(bands+1):
            t = (j+(rng.uniform(-.097,.097) if 0<j<bands else 0.))/bands
            strip.append(flank(a,t*(1.+.18*(1.-t))))
        strips.append(strip)
    prev = None
    for i in range(count+1):
        col = strips[i%count]
        row = []
        for j, (p, clearing, grain, alpine, ravine) in enumerate(col):
            out = col[min(j+1,bands)][0]-col[max(j-1,0)][0]
            across = strips[(i+2)%count][j][0]-strips[i-2][j][0]
            normal = out.cross(across).unit()
            # At the smallest scales keep the sunlight response broad. Cap
            # extreme face slopes from short, jagged conifer silhouettes.
            normal = (normal+UP*(.72 if layer < 2 else .65)).unit()
            sky = p.z/distance
            meadow = fade(.46, 1.24, clearing+.17*grain)*fade(.072, .023, sky)
            rock = alpine*fade(.054, .095, sky+.015*grain+.022*(1.-normal.z))
            colour = mix(mix(pine, pasture, meadow), stone, rock)
            # Diffuse occlusion in gulleys. The time-dependent directional
            # lighting remains in the engine, including at dawn and dusk.
            gain = 1.+.13*grain-.12*ravine+.044*sin(8.*(i%count)+3.*j)
            tint = shade(colour, gain, (.02, .065, .092)[layer])
            row.append(mesh.point(p, normal, i/count, j/bands, tint))
            if prev and j:
                mesh.quad(prev[j-1], prev[j], row[j], row[j-1])
        if prev and layer == 0:
            # Thin spruce crowns in uneven cohorts give a scale cue even
            # on slopes too far away to justify full trees or alpha cards.
            a = i*tau/count
            if rng.random() < .72+.21*sin(43.*a)+.15*cos(67.*a):
                p, q = (V(*mesh.vertices[k][:3])*.01 for k in (prev[-1], row[-1]))
                leader = blend(p, q, rng.uniform(.26, .79))+UP*rng.uniform(.82, 3.65)
                n = UP-radial(a)*.67
                k = mesh.point(p, n, 0., 1., tint)
                mesh.point(leader, n, .5, 0., shade(tint, 1.16))
                mesh.point(q, n, 1., 1., tint)
                mesh.faces.append((k, k+1, k+2))
        prev = row


# The settlements are small, and clustered on the shoulders of the hills.
# Coordinates in this table refer to the unwarped field grid, just like trees.
TOWER = (47, 255)
FARMS = (
    (263, 29, -.39), (269, 48, 1.28), (285, 32, 1.06), (295, 10, -.31),
    (301, 40, -.74), (323, 31, .75), (316, 78, 1.12), (291, 92, 1.34),
    (268, 104, .31), (248, 104, .94), (274, 128, -.37), (259, 151, .35),
    (166, 192, -.54), (142, 194, 1.12), (159, 221, -.12), (182, 214, -.34),
    (194, -98, 1.9), (178, -78, .43), (207, -73, .5),
    (-97, 158, 1.26), (-128, 164, 1.36), (-109, 188, -.12),
    (-152, -118, -.62), (-177, -101, 1.1), (-142, -91, 1.31),
    (-258, 46, -.28), (-230, 42, .94), (-255, 19, .45),
    (91, -240, -.4), (120, -253, 1.17), (121, -227, .82),
    (27, 231, -.28), (77, 247, .35), (86, 270, 1.21),
    (61, 280, 1.42), (37, 279, -.59), (109, 269, .27))


def frame(origin, angle):
    a = radial(angle)
    b = UP.cross(a)

    def at(x, y, z):
        return origin+a*x+b*y+UP*z

    return at


def cube(mesh, at, x, y, z, w, l, top, tint):
    p = [(x-w, y-l), (x+w, y-l), (x+w, y+l), (x-w, y+l)]
    for (a, b), (c, d) in zip(p, p[1:]+p[:1]):
        mesh.face(tint, at(a, b, z), at(c, d, z), at(c, d, top), at(a, b, top))
    mesh.face(tint, *(at(a, b, top) for a, b in p))


def farmhouse(mesh, origin, yaw, w, l, eave, rise, wall, roof, parish=False, style=0, barn=False):
    at = frame(origin, yaw)
    peak = eave+rise
    timber = (84, 55, 37) if style%3 else (108, 76, 51)
    shadow = (49, 43, 35)
    glass = ((43, 52, 50), (63, 70, 69), (72, 81, 81))
    shutter = (54, 72, 59) if style%4 else timber
    tall = not parish and not barn and eave > 5.2
    for sign in (-1, 1):
        x, y = sign*w, sign*l
        # The lower band gives a plinth where a building sits on a slope.
        footing = -3.7 if parish else -2.6
        for bottom, top, tint in ((footing, .48, shade(wall,.71)), (.48, eave-.6, wall),
                                  (eave-.6, eave, shade(wall,.63))):
            mesh.face(tint, at(x,-y,bottom), at(x,y,bottom), at(x,y,top), at(x,-y,top))
            mesh.face(tint, at(x,y,bottom), at(-x,y,bottom), at(-x,y,top), at(x,y,top))
        plaster_end = parish or (style%3==1 and style%5!=1)
        gable = wall if plaster_end else timber
        mesh.face(gable, at(x, y, eave), at(-x, y, eave), at(0., y, peak))
        # Wide roof projection, finished on both rakes and the long eave.
        a, b = x+.74*sign, y+.78*sign
        z = eave-.74*rise/w
        mesh.face(roof, at(a,-b,z+.21), at(a,b,z+.21), at(0.,b,peak+.21), at(0.,-b,peak+.21))
        mesh.face(shadow, at(a,-b,z), at(a,b,z), at(a,b,z+.21), at(a,-b,z+.21))
        mesh.face(shadow, at(a,b,z), at(a,-b,z), at(0.,-b,peak), at(0.,b,peak))
        for end in (-1, 1):
            rake = (at(a,b*end,z), at(0.,b*end,peak), at(0.,b*end,peak+.21), at(a,b*end,z+.21))
            mesh.face(shade(roof, .67), *(rake if end>0 else rake[::-1]))

        # At village distance the silhouettes of doors, shutters, lofts and
        # overhanging galleries remain visible. Omit the far-side fixtures.
        if origin.dot(radial(yaw)*sign) < 0:
            def side(mid, width, bottom, top, tint, offset=.065):
                loc = x+sign*offset
                left, right = mid-width*sign, mid+width*sign
                mesh.face(tint, at(loc,left,bottom), at(loc,right,bottom),
                          at(loc,right,top), at(loc,left,top))

            if barn:
                side(-.26*l, 2.24, -.25, 3.64, shadow)
                side(-.26*l+.66, 1.53, -.25, 3.54, timber, .13)
                side(.51*l, 1.12, 1.72, 2.54, glass[0])
            else:
                for i in range(-2, 3):
                    mid = i*l*.369
                    if parish:
                        side(mid,.58,2.52,eave-1.,glass[0])
                        mesh.face(glass[0],at(x+sign*.065,mid-.58*sign,eave-1.),
                                  at(x+sign*.065,mid+.58*sign,eave-1.),at(x+sign*.065,mid,eave-.43))
                        continue
                    if i==style%3-1:
                        side(mid,.71,-.35,2.43,shadow)
                    else:
                        side(mid,.58,.97,2.32,glass[(i+style)%3])
                    if tall:
                        side(mid,.59,eave-2.46,eave-1.13,glass[(style-i)%3])
                        if style%3:
                            for way in (-1,1):
                                side(mid+.79*way,.19,eave-2.5,eave-1.1,shutter)
                if style%4==1:
                    # Glazed pair of rooflights on the south-facing slope.
                    for mid in (-1.1,1.1):
                        def roofpoint(t, off):
                            return at(sign*w*t,mid+off,peak+.29-rise*t)
                        mesh.face((43,56,66),roofpoint(.63,-.52*sign),roofpoint(.63,.52*sign),
                                  roofpoint(.33,.52*sign),roofpoint(.33,-.52*sign))

        if not parish and origin.dot(radial(yaw+pi*.5)*sign) < 0:
            def endwall(mid, span, bottom, top, tint, offset=.063):
                left, right = mid+span*sign, mid-span*sign
                loc = y+offset*sign
                mesh.face(tint,at(left,loc,bottom),at(right,loc,bottom),at(right,loc,top),at(left,loc,top))

            if barn:
                endwall(0.,2.05,-.28,3.8,shadow)
                endwall(.41,1.57,-.28,3.61,timber,.147)
                for i in (-1,0,1):
                    endwall(1.09*i,.16,eave+.45,eave+1.48,shadow)
                continue
            for i in (-1,0,1):
                mid = i*w*.588
                endwall(mid,.565,.94,2.39,glass[(style+i)%3])
                if style%5==1:
                    for side_sign in (-1,1):
                        endwall(mid+.82*side_sign,.21,.9,2.42,shutter)
                if tall:
                    endwall(mid,.54,3.59 if i else 3.05,4.87,glass[(style-i)%3])
            endwall(0.,.54,eave+.37,eave+1.51,glass[0])
            if tall and not plaster_end:
                cube(mesh, at, 0., y+.58*sign, 2.83, w-.36, .57, 3.05, timber)
                cube(mesh, at, 0., y+1.1*sign, 3.02, w-.38, .075, 3.91, timber)
                for side_sign in (-1,1):
                    cube(mesh, at, (w-.46)*side_sign, y+.58*sign, 3., .09, .55, 3.91, timber)
                for i in (-1,0,1):
                    endwall(i*(w-.61),.077,3.06,eave-.42,shadow,1.2)
                if style%2:
                    endwall(0.,w-.5,3.48,3.81,(117,45,42),1.24)
    if not parish and not barn:
        cube(mesh, at, w*.28, l*.53, eave-.54, .325, .42, peak+.69, (126, 111, 95))
        cube(mesh, at, w*.28, l*.53, peak+.64, .39, .48, peak+.83, shadow)


def church(mesh):
    origin = soil(*TOWER)
    at = frame(origin, -1.96)
    cream = (181, 174, 151)
    cornice = (167, 146, 111)
    copper = (50, 76, 72)
    farmhouse(mesh, at(0, 10.1, 0.), -1.96, 5., 8.7, 7.3, 5.2, cream, (126, 65, 41), True)
    # Recessed plaster bays on the nave and a short churchyard wall.
    for sign in (-1,1):
        for y in (1.7,4.9,8.5,11.7,15.2,18.55):
            cube(mesh,at,sign*5.13,y,-3.35,.18,.23,6.94,shade(cream,.87))

    # The long wall drops almost three metres from one end to the other.
    # Sample the actual triangles at the world-space ends of each step,
    # solving for the local field coordinates around this short bend.
    def grade(y):
        target = at(9.43,y,0.)
        u,v = target.x,target.y
        for _ in range(8):
            p = soil(u,v)
            u += target.x-p.x
            v += target.y-p.y
        assert hypot(p.x-target.x,p.y-target.y)<.01
        return p.z-origin.z

    for start,end in ((-6.,-.95),(-.95,4.1),(6.34,9.8),(9.8,13.4),(13.4,17.),(17.,20.44)):
        y = (start+end)*.5
        length = (end-start)*.5
        a,b = grade(start),grade(end)
        top = max(a,b)+.76
        cube(mesh,at,9.43,y,min(a,b)-.42,.26,length,top,(126,122,107))
        cube(mesh,at,9.43,y,top,.29,length,top+.14,(82,82,74))
    for y in (4.1,6.34):
        h = grade(y)
        cube(mesh,at,9.43,y,h-.28,.38,.32,h+1.46,(146,136,118))
        cube(mesh,at,9.43,y,h+1.46,.44,.38,h+1.62,(82,82,74))
    cube(mesh, at, 0., 0., -2., 2.37, 2.37, 14.6, cream)
    for z, width in ((9.4, 2.46), (14.5, 2.65)):
        cube(mesh, at, 0., 0., z, width, width, z+.29, cornice)
    for i in range(4):
        wall = frame(origin, -1.96+i*pi*.5)
        dark = (43, 48, 47)
        for x in (-.69, .69):
            y = -2.41
            mesh.face(dark, wall(x-.45, y, 11.14), wall(x+.45, y, 11.14),
                      wall(x+.45, y, 13.42), wall(x-.45, y, 13.42))
            mesh.face(dark, wall(x-.45, y, 13.42), wall(x+.45, y, 13.42), wall(x, y, 13.88))
        for j in range(12):
            a, b = j*pi/6., (j+1)*pi/6.
            mesh.face(dark, wall(0., -2.41, 8.08), wall(.91*cos(a), -2.41, 8.08+.91*sin(a)),
                      wall(.91*cos(b), -2.41, 8.08+.91*sin(b)))
        mesh.face(cream, wall(-.43, -2.44, 8.4), wall(.06, -2.44, 7.96),
                  wall(.11, -2.44, 8.08), wall(-.38, -2.44, 8.51))
    # A ribbed copper Zwiebelturm. Its silhouette remains readable at 360 m.
    rings = ((14.7, 2.82), (15.22, 2.38), (15.65, 1.89), (16.15, 2.28),
             (16.71, 2.37), (17.18, 2.24), (17.72, 1.87), (18.35, 1.06),
             (18.87, .59), (19.15, .55), (19.36, .86), (19.9, .92),
             (20.36, .69), (20.85, .27), (21.9, .083))
    for i in range(12):
        a, b = radial(i*pi/6.), radial((i+1)*pi/6.)
        for (z, r), (h, s) in zip(rings, rings[1:]):
            mesh.face(shade(copper, .89 if i%2 else 1.06),
                      origin+a*r+UP*z, origin+b*r+UP*z, origin+b*s+UP*h, origin+a*s+UP*h)
    cube(mesh, at, 0., 0., 21.76, .081, .081, 23.2, (127, 100, 54))
    cube(mesh, at, 0., 0., 22.54, .57, .08, 22.7, (127, 100, 54))


def settlements(mesh):
    rng = Random(5346)
    church(mesh)
    clay = ((122, 60, 39), (120, 63, 40), (144, 78, 53), (97, 56, 41), (62, 69, 73))
    plaster = ((175, 166, 144), (168, 154, 129), (180, 177, 164), (159, 152, 144))
    for i, (u, v, yaw) in enumerate(FARMS):
        barn = i%5 == 3
        farmhouse(mesh, soil(u, v), yaw, rng.uniform(4.3, 5.28), rng.uniform(6.32, 8.53),
                  rng.uniform(4.3, 5.2) if barn else rng.uniform(5.36, 6.4), rng.uniform(2.46, 3.99),
                  (93,73,56) if barn else rng.choice(plaster), rng.choice(clay), style=i, barn=barn)


def farm_edges(mesh):
    """Individual straw rolls and grazing fences on cut or grazed plots only."""
    straw = (156, 125, 68)
    rng = Random(5369)
    for left, low in HAY:
        width = XS[XS.index(left)+1]-left
        length = YS[YS.index(low)+1]-low
        yaw = rng.uniform(-1.3,1.3)
        for i in range(5):
            u = left+width*(.23+.46*(i%2)+rng.uniform(-.067,.064))
            v = low+length*(.19+.144*i+rng.uniform(-.038,.035))
            if in_track(u,v):
                continue
            root = soil(u,v)
            d = radial(yaw+rng.uniform(-.26,.26))
            r = UP.cross(d)
            radius, length_half = rng.uniform(.64,.76), rng.uniform(.59,.69)
            centre = root+UP*(radius-.055)
            previous = []
            # Darker straw at the base, round shoulders and a tightly wound
            # core on each end. No edge can overhang the ground by a full roll.
            for j,(f,t,gain) in enumerate(((-1.,.51,.84),(-1.,.93,1.),(-.88,1.,1.05),
                                        (.88,1.,1.04),(1.,.93,1.),(1.,.51,.86))):
                x = centre+d*(length_half*f)
                ring = []
                for k in range(10):
                    a = k*pi*.2
                    side = r*cos(a)+UP*sin(a)
                    n = d*f if j in (0,5) else side+d*f*.57 if j in (1,4) else side
                    tint = shade(straw,gain*(.91+.135*sin(a)+rng.uniform(-.042,.035)))
                    ring.append(mesh.point(x+side*radius*t,n,k*.1,j*.2,tint))
                for k in range(10):
                    nxt = (k+1)%10
                    if previous:
                        mesh.quad(previous[k],previous[nxt],ring[nxt],ring[k])
                if j==0 or j==5:
                    cap = mesh.point(x,d*f,.5,-.3 if j==0 else 1.3,shade(straw,.92))
                    for k in range(10):
                        a,b = ring[k],ring[(k+1)%10]
                        mesh.faces.append((a,b,cap) if j==5 else (b,a,cap))
                previous = ring

    timber = (96,73,53)
    # Gaps correspond to actual access from the farm lanes. Use short runs
    # instead of a continuous perimeter that could close off the vista.
    for a,b,n in (((15.,53.),(15.,73.),6), ((15.,82.),(15.,108.),7),
                  ((24.,80.),(43.,80.),6), ((50.,11.),(50.,43.),9),
                  ((57.,46.),(92.,46.),10), ((48.,-46.),(84.,-46.),10),
                  ((-61.,-33.),(-61.,5.),11), ((-38.,48.),(-22.,48.),5),
                  ((120.,114.),(158.,114.),10), ((37.,-55.),(8.,-55.),9)):
        last = None
        for i in range(n+1):
            u,v = (blend(x,y,i/n) for x,y in zip(a,b))
            p = soil(u,v)
            if in_track(u,v) > 0. or in_track(u+.7,v) or in_track(u-.7,v):
                last = None
                continue
            cube(mesh, frame(p,0.),0.,0.,-.19,.068,.068,rng.uniform(1.,1.13),timber)
            if last:
                along = p-last
                run = V(along.x,along.y,0.).unit()
                # Both rails follow the local slope. The hidden face toward
                # the opposite valley is unnecessary on these narrow planks.
                if UP.cross(run).dot(p)>0:
                    start,end = last,p
                else:
                    run = run*(-1.)
                    start,end = p,last
                for level in (.45,.87):
                    s = start+UP*level
                    t = end+UP*level
                    mesh.face(shade(timber, .83),s,t,t+UP*.093,s+UP*.093)
                    edge = UP.cross(run)*-.058
                    mesh.face(timber,s+UP*.093,t+UP*.093,t+UP*.093-edge,s+UP*.093-edge)
            last = p

    for sign in (-1,1):
        for v in (84.,129.,176.,224.):
            p = soil(-12.3,v*sign)
            q = soil(-12.3,(v+1.)*sign)
            heading = atan2(q.y-p.y,q.x-p.x)-pi*.5
            for edge in (-16.36,-8.24):
                at = frame(soil(edge,sign*v),heading)
                cube(mesh,at,0.,0.,-.11,.072,.054,.98,(192,194,182))
                mesh.face((35,38,39),at(-.074,-.057,.54),at(.074,-.057,.59),
                          at(.074,-.057,.85),at(-.074,-.057,.8))
                mesh.face((223,211,172),at(-.036,-.067,.6),at(.036,-.067,.6),
                          at(.036,-.067,.77),at(-.036,-.067,.77))


def trunk(mesh, root, h, rng):
    a = rng.uniform(0., tau)
    aim = radial(a)*(.031*h)+UP*(.58*h)
    tint = rng.choice(((71, 57, 48), (81, 69, 55), (64, 59, 48)))
    size = rng.uniform(.015, .027)*h
    start = len(mesh.vertices)
    for level in range(2):
        for i in range(4):
            d = radial(a+i*pi*.5)
            p = root+aim*level+d*size*(1.-.57*level)
            if not level:
                p -= UP*.61
            mesh.point(p, d, i*.25, 1.-level, tint)
    for i in range(4):
        j = (i+1)%4
        mesh.quad(start+i, start+j, start+j+4, start+i+4)


def spruce(mesh, root, h, radius, rng, distant):
    """The inner boughs remain visible when thin branch masks mip away."""
    angle = rng.uniform(0., tau)
    tint = rng.choice(((39,60,44),(42,63,45),(34,55,43),(48,69,46)))
    lean = radial(angle)*(.19*radius)
    count = 6 if distant else 8
    for j,(base,top,w) in enumerate(((.13,.61,.89),(.32,.76,.74),(.51,.89,.53),(.71,1.,.285))):
        tip = mesh.point(root+lean*top+UP*(h*top),UP,.5,0.,shade(tint,1.08+.047*j))
        ring = []
        for i in range(count):
            d = radial(angle+(i+.39*j)*tau/count+rng.uniform(-.135,.135))
            p = root+lean*base+d*(radius*w*rng.uniform(.72,1.15))
            p += UP*h*(base+rng.uniform(-.072,.053))
            # The different boughs meet at a soft central spine. Give each
            # skirt its own width, lights and overhanging lower tips.
            light = (.71+.052*j)*rng.uniform(.86,1.17)
            ring.append(mesh.point(p,d+UP*.49,i/count,1.,shade(tint,light)))
        for i in range(count):
            mesh.faces.append((ring[i],ring[(i+1)%count],tip))


def crown(mesh, root, h, radius, rng, pine, distant, bush=False):
    """Opaque inner mass. Sunlit new growth sits above the shaded skirt."""
    if pine:
        spruce(mesh,root,h,radius,rng,distant)
        return
    angle = rng.uniform(0., tau)
    count = 5 if distant else 6
    tint = rng.choice(((51,72,41),(62,79,37),(58,81,43),(63,82,39),(51,77,44)))
    light = rng.uniform(.86,1.09)
    base = .026 if bush else rng.uniform(.14,.28) if distant else .34
    outline = ((base,.79,.72),(.59,1.02,.92))
    lean = radial(angle)*(.27*radius)
    ring = []
    for band, (z, width, gain) in enumerate(outline):
        row = []
        for j in range(count):
            d = radial(angle+j*tau/count+rng.uniform(-.13,.13))
            offset = d*width*(.69 if distant else .52)*radius*rng.uniform(.79,1.21)
            p = root+offset+UP*(h*(z+rng.uniform(-.069,.058)))+lean*z
            ink = shade(tint, light*gain*rng.uniform(.89, 1.11))
            row.append(mesh.point(p, d+UP*(.49 if band else -.03), j/count, 1.-band*.5, ink))
        if band:
            for i in range(count):
                j = (i+1)%count
                mesh.quad(ring[i],ring[j],row[j],row[i])
        ring = row
    peak = mesh.point(root+lean+UP*(.81*h),UP,.5,0.,shade(tint,1.07*light))
    for i in range(count):
        mesh.faces.append((ring[i],ring[(i+1)%count],peak))


def spray(mesh, foot, end, outward, width, spin, tint, tile):
    # Branch scans use the two upper or two lower atlas cells, as in MakeTrees.
    # Bend the normals out from the midrib to give individual sprays volume.
    branch = (end-foot).unit()
    lateral = branch.cross(outward).unit()
    across = lateral*cos(spin)+branch.cross(lateral)*sin(spin)
    normal = across.cross(branch)
    first = len(mesh.vertices)
    conifer = mesh.data['id'] == 95
    for sign, upper in ((-1, 0), (1, 0), (1, 1), (-1, 1)):
        p = (end if upper else foot)+across*(width*.5*sign)
        n = normal+across*(.38*sign)+UP*(.15+.16*upper)
        u = (.5*tile+.249+.243*sign)/.495
        v = (.5*int(conifer)+.492-.484*upper)/.495
        mesh.point(p, n, u, v, shade(tint, 1. if upper else .78))
    mesh.quad(first, first+1, first+2, first+3)


def outer_shoots(mesh, p, h, radius, pine, distant, bush=False):
    """Shade the exposed edge of the stand; avoid bare geometric silhouettes."""
    rng = Random(round(p.x*41.+p.y*51.))
    forward = V(-p.x, -p.y, 0.).unit()
    side = UP.cross(forward)
    if pine:
        # Keep the leading shoot narrow. The wide fans at the bottom no
        # longer extend all the way to the top of a spruce like a column.
        for j, (base, top, spread) in enumerate(((.085,.54,1.),(.32,.78,.72),(.59,1.,.39))):
            for i in (-1,1):
                root = p+forward*radius*(.64*spread)+side*radius*(.36*i*spread)
                tip = root+UP*(top*h)-side*(.29*i*spread*radius)
                tint = shade((153,171,168),(.85+.093*j)*rng.uniform(.84,1.1))
                spray(mesh,root+UP*(base*h),tip,forward,radius*1.53*spread,
                      rng.uniform(-.66,.66),tint,int(i>0))
        return
    count = 3 if distant else 5 if bush else 7
    for i in range(count):
        x = i/(count-1)*2.-1.
        height = (.955-.268*x*x)*rng.uniform(.944, 1.051)
        base = .17 if distant else .046 if bush else .315
        root = p+forward*radius*rng.uniform(.55, .91)+side*(x*radius*.23)+UP*(h*base)
        tip = root+side*(x*radius*.64)+UP*(h*(height-base))+forward*radius*rng.uniform(-.37, .22)
        width = radius*rng.uniform(1.05, 1.72) if distant else radius*rng.uniform(.94, 1.36)
        tint = shade((189, 213, 176), rng.uniform(.76, 1.06))
        spray(mesh, root, tip, forward, width, rng.uniform(-.91, .91), tint, i%2)


def tree(wood, leaves, root, h, rng, pine, bush=False):
    outward = V(-root.x, -root.y, 0.).unit()
    reach = h*rng.uniform(*((.134, .198) if pine else (.47, .73) if bush else (.262, .39)))
    if not bush:
        trunk(wood, root, h, rng)
    crown(wood, root, h, reach, rng, pine, False, bush)
    outer_shoots(leaves, root, h, reach, pine, False, bush)
    distance = hypot(root.x, root.y)
    n = 8 if bush else 28 if distance < 116 else 19 if distance < 194 else 12
    phase = rng.uniform(0., tau)
    warm = rng.uniform(-17., 21.)
    if pine:
        spray(leaves,root+UP*(.69*h),root+UP*(1.025*h),outward,
              reach*.88, rng.uniform(-.48,.48), (177, 201, 199), 0)
    for i in range(n):
        t = (i+.35)/n
        d = radial(phase+i*2.39996)
        if pine:
            k = 1.-t*.79
            foot = root+UP*((.29+.57*t)*h)
            tip = foot+d*reach*k*rng.uniform(.88, 1.27)+UP*(h*(.094*t-.092*k))
            width = (.097+.109*k)*h
            tint = (154.+warm+39.*t, 176.+36.*t, 158.+49.*t)
        else:
            # Side branches shorten near the crown. Large variations in fan
            # pitch and roll prevent the scanned stems forming vertical stripes.
            low, length = (.011, .77) if bush else (.266, .529)
            foot = root+UP*((low+t*length*.87)*h)+d*reach*rng.uniform(.02, .38)
            profile = cos((t-.24)*pi*.52)
            tip = foot+d*reach*profile*rng.uniform(.62, .99)+UP*(h*rng.uniform(.184, .298))
            width = reach*rng.uniform(.69, 1.26)
            tint = (182.+warm+54.*t, 205.+39.*t, 181.+44.*t-warm*.5)
        spray(leaves, foot, tip, outward, width, rng.uniform(-1.26, 1.26), tint, i%2)


def woodland(wood, oak, fir):
    rng = Random(8652)
    built = [soil(*uv[:2]) for uv in FARMS]+[soil(*TOWER),soil(*TOWER)+radial(-1.96+pi*.5)*11.]
    cover = {}
    # Leave the road and each hamlet's building footprints open. Plant in
    # stands, each with a characteristic height, depth and conifer fraction.
    def line(a, b, count, height, depth, mix, bush=False, distant=False):
        for i in range(count):
            fraction = (i+rng.uniform(.17, .83))/count
            u, v = (blend(x, y, fraction)+depth*rng.uniform(-.5, .5) for x, y in zip(a, b))
            if -20. < u < -4.6 or (abs(u) < 52. and abs(v) < 54.):
                continue
            if in_track(u,v):
                continue
            foot = soil(u, v)
            if any((foot.x-p.x)**2+(foot.y-p.y)**2 < 11.6**2 for p in built):
                continue
            scale = (.76+.23*sin(fraction*pi)+.125*sin(fraction*15.3))*rng.uniform(.74, 1.18)
            pine = rng.random() < mix
            h = height*scale*(1.18 if pine else 1.)
            influence = 1.65+h*(.44 if pine else .54)
            for x in range(int((u-influence)//8),int((u+influence)//8)+1):
                for y in range(int((v-influence)//8),int((v+influence)//8)+1):
                    cover.setdefault((x,y),[]).append((u,v,influence**2))
            if distant:
                radius = h*rng.uniform(*((.15, .235) if pine else (.23, .36)))
                # Let mature spruces spread at the lower branches instead
                # of extending every crown in proportion to its height.
                if pine and h>13.:
                    age = fade(13.,20.,h)
                    h *= 1.-age*(.185+.127*sin(foot.x*.62+foot.y*.45))
                    radius *= 1.+.21*age
                # A slim bole replaces the block of black foliage that used
                # to reach the soil on the far side of the valley.
                side = UP.cross(foot).unit()*(.017*h)
                at = foot-UP*.42
                wood.face((61,53,43),at+side,at-side,at-side*.55+UP*h*.48,at+side*.55+UP*h*.48)
                crown(wood, foot-UP*.15, h, radius, rng, pine, True)
                outer_shoots(fir if pine else oak, foot, h, radius, pine, True)
            else:
                tree(wood, fir if pine else oak, foot, h, rng, pine, bush)

    # Narrow breaks in the open farmland, fruit trees and hedgerows. Keep the
    # lower pasture between the houses and church clear of taller conifers.
    for a, b, count, h, width, mix in (
        ((70, -23), (79, 4), 6, 8.3, 5., .14),
        ((139, -28), (179, 14), 13, 10.1, 12., .39),
        ((207, 16), (247, 37), 9, 9.8, 11., .16),
        ((231, 43), (251, 96), 12, 4.7, 9., 0.),
        ((216, 79), (225, 125), 12, 8.7, 14., .21),
        ((122, 59), (139, 103), 11, 10.9, 12., .58),
        ((196, 146), (159, 182), 13, 9.1, 12., .22),
        ((119, 191), (109, 245), 12, 11.3, 13., .47),
        ((102, 138), (119, 159), 5, 6.4, 6., 0.),
        ((25, 73), (44, 75), 4, 5.5, 3., 0.),
        ((40, 201), (90, 211), 14, 5.3, 5., .04),
        ((73, 140), (84, 177), 13, 9.1, 8., .24),
        ((44, -177), (66, -188), 9, 8.9, 7., .31),
        ((-139, 93), (-176, 138), 16, 11.6, 9., .53),
        ((68, 122), (39, 156), 9, 9.3, 8., .24),
        ((-25, 151), (-84, 162), 12, 13.7, 11., .3),
        ((-64, 56), (-99, 87), 8, 8.1, 8., .07),
        ((-142, 79), (-174, 4), 18, 12.4, 17., .41),
        ((-91, 24), (-84, -19), 9, 9.1, 9., .19),
        ((-115, -54), (-133, -106), 13, 10.7, 14., .25),
        ((-54, -75), (-42, -144), 12, 7.8, 11., .08),
        ((21, -126), (67, -158), 14, 11.5, 18., .42),
        ((136, -92), (124, -38), 10, 10.9, 11., .57),
        ((76, -71), (44, -77), 6, 8.2, 8., 0.)):
        line(a, b, count, h, width, mix)
    for sign in (-1, 1):
        line((-23., 58*sign), (-23., 161*sign), 11, 7.9, 3.8, .11)
        line((-1., 62*sign), (-1., 177*sign), 13, 8.7, 4.8, .07)
    for a, b, n in (((62, -30), (64, 4), 16), ((95, 18), (112, 43), 15),
                    ((18, 59), (46, 60), 14), ((-65, -24), (-63, 17), 21),
                    ((-31, -62), (-64, -63), 17), ((34, -56), (71, -55), 18)):
        line(a, b, n, 2.85, 2.3, 0., bush=True)

    # Low understorey in the shade of deciduous stands. The wooded margins
    # are staggered so the profiles overlap without forming an opaque wall.
    for a,b in (((48,119),(72,124)), ((62,7),(84,14)), ((-90,44),(-97,74)),
                ((82,159),(99,179)), ((124,97),(141,119)), ((-39,-102),(-51,-119)),
                ((-110,19),(-97,-18)), ((62,-85),(92,-94)), ((177,-42),(205,-56))):
        line(a,b,10,3.8,5.3,.04,bush=True)
    # Dark, continuous woods on the steeper slopes. Multiple uneven edges
    # produce a canopy with depth without hundreds of masked branch layers.
    for i in range(29):
        angle = (i+rng.uniform(-.28, .28))*tau/29
        if .17 < angle < .52:
            continue
        d = radial(angle)
        across = UP.cross(d)
        r = rng.uniform(256., 354.)
        length = rng.uniform(44., 108.)
        height = rng.uniform(9.2, 16.4)
        mix = rng.uniform(.22, .82)
        drift = rng.uniform(-22., 29.)
        for j in range(2):
            edge = d*(r+8.*j)
            wing = across*(length*.5)+d*drift
            line((edge-wing)[:2], (edge+wing)[:2], int(length/4.5), height, 17., mix, distant=True)
    # On south-facing woodland edges the shorter deciduous generation
    # screens the bases of the taller spruces. Keep the meadow in front open.
    for a,b,n,h in (((228,-204),(218,-177),7,8.4), ((214,-167),(232,-146),8,7.3),
                    ((179,-127),(194,-123),4,5.7)):
        line(a,b,n,h,6.1,.05,distant=True)
    # A few orchard groups set the buildings into the hillside. Leave
    # gaps for the approach and the view of the belfry through the valley.
    for a,b,n,h in (((9,214),(14,241),7,7.1), ((36,214),(52,218),5,5.8),
                    ((69,228),(91,233),6,6.6), ((148,174),(174,179),7,5.6)):
        line(a,b,n,h,4.2,0.,distant=True)
    for a,b in (((16,205),(16,219)), ((27,204),(37,208)), ((52,238),(66,238))):
        line(a,b,5,2.7,2.2,0.,bush=True)
    return cover


def margins(mesh):
    """Tussocks on ditch banks, fence lines and a handful of unmown edges."""
    rng = Random(86230)
    for a,b,n in (((-16.66,51.),(-16.66,115.),57), ((-7.82,50.),(-7.82,137.),63),
                  ((-16.66,-51.),(-16.66,-117.),58), ((-7.82,-50.),(-7.82,-117.),51),
                  ((15.1,53.),(15.1,109.),53), ((18.97,49.),(18.97,113.),64),
                  ((23.,54.),(23.,86.),31), ((16.,76.3),(62.,76.3),49),
                  ((50.,9.),(50.,43.),35), ((49.,46.3),(87.,46.3),29),
                  ((50.,-44.),(64.,2.),51), ((47.6,-40.),(76.,-40.),23),
                  ((-61.,-38.),(-61.,5.),35), ((-36.,-56.),(16.,-56.),47)):
        for i in range(n):
            t = (i+rng.random())/n
            if sin(t*31.+a[1])+.8*rng.random() < -.29:
                continue
            u,v = (blend(x,y,t)+rng.uniform(-.29,.29) for x,y in zip(a,b))
            if in_track(u,v):
                continue
            foot = soil(u,v)-UP*.073
            toward = V(-foot.x,-foot.y,0.).unit()
            across = UP.cross(toward)
            colour = rng.choice(((91,104,51),(74,94,46),(134,117,69),(148,133,81)))
            size = rng.uniform(.26,.64)
            for k in range(5):
                origin = foot+across*rng.uniform(-.24,.24)+toward*rng.uniform(-.18,.18)
                top = origin+UP*(size*rng.uniform(.68,1.31))+across*rng.uniform(-.22,.21)
                side = across*rng.uniform(.023,.055)
                broad = (toward*.52+UP).unit()
                start = mesh.point(origin-side,broad,0.,1.,shade(colour,.51))
                mesh.point(origin+side,broad,1.,1.,shade(colour,.73))
                mesh.point(top,broad,.5,0.,shade(colour,1.23))
                mesh.faces.append((start,start+1,start+2))


def build():
    fields_mesh = Mesh(90, 'Ackerland', 'field')
    ridges = Mesh(91, 'IsarInnHuegelland')
    village = Mesh(92, 'Weiler')
    trunks = Mesh(93, 'Waldrand')
    oak = Mesh(94, 'Feldgehoelze', 'foliage')
    fir = Mesh(95, 'Fichtenwald', 'foliage')
    fields(fields_mesh, woodland(trunks, oak, fir))
    for i in range(3):
        ridgeline(ridges, i)
    settlements(village)
    farm_edges(village)
    margins(trunks)
    return {'meshes': [m.validate() for m in (fields_mesh, ridges, village, trunks, oak, fir)]}


if __name__ == '__main__':
    target = Path(__file__).resolve().parents[1]/'SourceArt'/'Models'/'hills.json'
    data = json.dumps(build(), separators=(',', ':'), allow_nan=False)
    target.write_text(data, encoding='utf-8')
    print(target.name, len(data), 'bytes')
