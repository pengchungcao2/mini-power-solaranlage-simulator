"""Rebuild the delivery operator's clothing, boots and two fixed bar grips.

Run Python 3 with Tools/MakeSuit.py. No network or third party packages.
Centimetres, torso faces +Y, joints run along +Z from the lower pivot.
The same palm pattern as the installation gloves is blocked over the
pallet truck's horizontal hand grips before baking the two handed meshes.
"""

import json
from math import cos, sin, sqrt, pi, tau
from pathlib import Path

from MakeGlove import (Mesh, CLOTH, RUBBER, WORK_TAPE, UPPER, sleeve_point,
                       build_palm, knit_cuff, jacket as sleeve, tube, bell, ease,
                       add, sub, mul, lerp, dot, cross, unit)


OUT = Path(__file__).resolve().parents[1] / "SourceArt" / "Models" / "suit.json"

SHELL = (36, 57, 70)
NAVY = (43, 61, 76)
PANEL = (29, 42, 51)
CORD = (62, 78, 86)
HEM = (24, 33, 39)
ORANGE = (241, 130, 28)
OCHRE = (200, 86, 21)
TAPE = WORK_TAPE
STITCH = (108, 124, 125)
SOLE = (25, 30, 33)


def mean(points):
    return tuple(sum(values)/len(values) for values in zip(*points))


def rings(m, stations, n, circumference, point, paint):
    """Closed loft with continuous normals across fabric and colour boundaries."""
    for k, station in enumerate(stations):
        row = [m.node(*point(station, j*tau/n)) for j in range(n)]
        if k:
            m.join(prev, row, k0, station[0], circumference, lambda j: paint(k, (j+.5)*tau/n))
        else:
            m.cap(row, add(mean([m.p[p] for p in row]), (0., 0., -.08)), paint(0, 0.), True)
        prev, k0 = row, station[0]
    m.cap(prev, add(mean([m.p[p] for p in prev]), (0., 0., .08)), paint(k, 0.))


def roundpower(x, power):
    return abs(x)**power * (-1. if x < 0. else 1.)


def patch(m, center, size, tone, power=.46, edge=.25):
    """Gusseted panel with a turned edge, for pockets, lugs and reinforcements."""
    x, y, z = center
    a, b, h = (s*.5 for s in size)
    rim = min(edge, h*.46)
    profile = [(-h, .84), (-h+rim, 1.), (h-rim, 1.), (h, .84)]

    def at(p, t):
        v, w = p
        return (x+w*a*roundpower(cos(t), power), y+w*b*roundpower(sin(t), power), z+v), 1.
    rings(m, profile, 12, 4*(a+b), at, lambda k, t: (CLOTH, tone))


def jacket():
    m = Mesh()
    # Jacket over a zip-neck fleece. The shoulder plane falls off to the
    # armholes, and the back hem sits below the shorter front hem.
    profile = [
        (-.8, 19.06, 15.07), (-.55, 20.01, 15.27), (.05, 20.25, 15.36),
        (.61, 20.22, 15.33), (1.32, 19.92, 15.13), (2.5, 19.87, 15.03),
        (3.4, 20.06, 15.18), (4.72, 20.3, 15.29), (6.6, 19.84, 15.22),
        (7.94, 19.95, 15.1), (8.47, 19.77, 15.02), (9., 19.76, 15.08),
        (11.4, 19.47, 14.97), (13.7, 19.22, 14.76), (14.28, 19.13, 14.73),
        (15.12, 19.05, 14.55), (16.15, 19.13, 14.66), (17.2, 19., 14.55),
        (18.2, 18.92, 14.42), (18.64, 18.97, 14.45), (20.9, 18.88, 14.34),
        (23.3, 18.92, 14.4), (23.85, 19.04, 14.39), (24.72, 19.1, 14.62),
        (25.97, 19.46, 14.52), (27.33, 19.6, 14.59), (28.67, 19.7, 14.62),
        (30.4, 19.94, 14.86), (32.6, 20.37, 15.2), (34.7, 20.77, 15.46),
        (37.5, 21.23, 15.53), (40.4, 21.55, 15.43), (42.7, 21.6, 15.05),
        (44.1, 21.95, 14.55), (45.55, 22.09, 13.95), (46.66, 21.99, 13.1),
        (47.92, 21.45, 12.21), (48.86, 20.92, 11.46), (49.72, 19.37, 10.74),
        (50.59, 16.97, 9.95), (51.37, 14.1, 9.42), (51.92, 11.27, 8.82),
        (52.19, 8.35, 7.87)]

    # Resolve the narrow edges of the two bands and the rolled join under
    # the yoke. Only these rows need a sub-centimetre spacing.
    edgings = {8.47: (8.71, 8.82), 13.7: (13.88, 13.99),
               18.2: (18.35, 18.46), 23.3: (23.48, 23.59),
               45.55: (45.68, 45.84, 46.02, 46.12)}

    def subdivide(rows):
        for a, b in zip(rows, rows[1:]):
            yield a
            for z in edgings.get(a[0], ()):
                w = (z-a[0])/(b[0]-a[0])
                yield z, a[1]+w*(b[1]-a[1]), a[2]+w*(b[2]-a[2])
            if b[0]-a[0] > 1.8:
                yield mean([a, b])
        yield rows[-1]

    fabric = list(subdivide(profile))
    n = 96

    def surface(station, t):
        z, a, b = station
        u = (t+pi) % tau-pi
        # The ventilated bottom strips follow the hem. Pin the centre
        # zip so its teeth stay on the same line across both transfers.
        band = 11.35 if z < 16.15 else 20.97
        along = z-band
        wrap = (1.-ease(abs(along), 2.45, 4.65))*ease(abs(u), .13, .33)
        slit = (0., .374, -.374)[round(t*n/tau)%3]
        t += wrap*(slit*tau/n+.012*along)
        # Sweep the indigo side panels forward under the armhole, leaving
        # the vertical reflective strips in their original columns.
        inset = ease(z, 23.3, 43.)*(1.-ease(z, 45.55, 50.59))
        t -= .226*sin(2*t)*inset*ease(abs(sin(t)), .69, .92)
        t += .156*max(-1., min(1., u*n/tau))*ease(z, 41.8, 50.3)*(1.-ease(abs(u), .08, .56))
        c, s = cos(t), sin(t)
        side = s*s
        yoke = ease(z, 39., 50.)
        drape = sin(2*t+.45)+.39*cos(3*t-.41)
        belt = 1.-ease(z, .6, 12.5)
        v = z-1.6*drape
        sidefold = z-2.85*c+1.24*sin(3*t-.3)
        crease = (.68*bell(v, 5., 1.29)-.46*bell(v, 6.61, .94)
                  +.49*bell(v, 16.17, 1.07)-.37*bell(v, 17.9, .88)
                  +.65*bell(z+1.25*drape, 26., 1.16)-.47*bell(z+1.31*drape, 27.53, .98)
                  +(.52*bell(sidefold, 31.7, 1.42)-.66*bell(sidefold, 33.65, 1.28))*side)
        rib = .34*sin(7.*t+.074*z)+.27*sin(11.*t-.04*z)+.16*cos(16.*t-.062*z)
        armhole = (-1.09*bell(z+4.52*c, 38.39, 2.51)+.71*bell(z+3.46*c, 35., 1.96))*side
        f = crease*(.57+.75*side)+rib*(.76+.41*side)*(1.-.73*yoke)+armhole
        f *= 1.-.54*ease(c, .95, .998)
        # Light tension folds run from the back scye towards the stand.
        # Keep the centre fronts and the neck opening fixed.
        pull = ease(abs(s), .26, .76)*ease(z, 38., 45.)*(1.-ease(z, 50., 52.))
        q = z+3.26*cos(2*t+.11)+.83*cos(3*t-.13)
        gather = pull*(.33*bell(q, 45.04, 1.21)-.32*bell(q, 46.35, .89)
                       +.14*bell(q, 47.31, .62)+.19*sin(9*t+.33*z))
        d = abs(z-band)-2.34
        piping = (.058*bell(d, .018, .142)-.047*bell(d, .18, .088)
                  +.04*bell(d, .32, .122))
        welt = (-.075*bell(z, 45.55, .108)+.139*bell(z, 45.86, .164)
                +.041*bell(z, 46.19, .23))
        # A shallow edge catches light where the vertical transfer lies on
        # the shell. The rolled shoulder join runs from stand to sleeve.
        stripe = abs(sin(u))
        trim = ease(z, 23.3, 25.97)*(1.-ease(z, 44.1, 45.55))
        rim = trim*(bell(stripe, sin(6*tau/n), .031)+bell(stripe, sin(10*tau/n), .031))
        raised = trim*ease(stripe, .38, .44)*(1.-ease(stripe, .556, .61))
        channel = bell(abs(u), 20*tau/n, .052)*ease(z, 45.55, 48.86)
        f += gather+(welt+piping)*ease(abs(u), .063, .16)+.061*raised-.032*rim-.083*channel
        # Allowances at the waistband cover the seat during a long stride.
        x = -(a+f+.92*belt)*roundpower(s, .94)
        y = (b+f+1.16*belt)*c+.25+.76*ease(z, 26., 43.)-.5*belt
        y -= .32*bell(abs(x), 2., .77)*max(0., c)
        y -= .92*ease(z, 42., 49.65)*ease(c, .86, .997)
        # A dropped armhole sits lower at the rear. Blend it over the
        # chest, then slope the shoulder from the stand over the sleeve.
        scye = ease(abs(s), .34, .898)*ease(z, 24., 44.)*(1.-ease(z, 45.55, 51.25))
        slope = 1.07*ease(abs(x), 8.36, 17.1)*bell(z, 49.94, 3.8)*side
        z += (1.09*c-2.24)*(1.-ease(z, .6, 17.))-.57*drape-2.45*yoke*side
        z += .58*gather-1.42*pull*side*bell(z, 43.5, 4.65)
        z += slope-(.68+2.36*ease(-c, -.4, .48)-.96*s*c)*scye-.104*channel
        z -= ease(c, .77, .97)*yoke*.69
        # A scalloped front clears the raised thigh when stepping down
        # from the tail lift. Leave the sides and dropped back full length.
        relief = 1.-ease(z, .72, 10.6)
        z += 3.14*ease(y, 0., 12.55)*relief
        x *= 1.+.037*relief
        y *= 1.+.045*relief
        gain = 1.+.094*f+.086*crease-.106*yoke*side-.037*belt
        return (x, y, z), gain+.18*gather-.062*rim-.138*channel

    def paint(k, t):
        z = fabric[k][0]
        x = abs(sin(t))
        front = cos(t) > 0.
        if front and x < .051:
            return CLOTH, HEM
        if z <= 3.4:
            return CLOTH, PANEL if z < 2.5 else SHELL
        if 9. < z <= 13.7 or 18.64 < z <= 23.3:
            if int(t*n/tau)%3 == 1 and (not front or x > .31):
                return CLOTH, (194, 99, 34) if x < .922 else SHELL
            return RUBBER, TAPE
        if z > 23.3 and .374 < x < .605 and z <= 45.55:
            return RUBBER, TAPE
        if z in (8.82, 13.99, 18.46, 23.59):
            return CLOTH, (65, 77, 84) if x > .932 else (182, 91, 24)
        if z == 45.68:
            return CLOTH, HEM
        if z == 46.12:
            return CLOTH, (64, 79, 86)
        if z > 45.6 or x > .932:
            return CLOTH, (33, 49, 60) if z > 46.66 else (39, 56, 68)
        if x > .889 or 8.47 < z <= 9. or 18.2 < z <= 18.64:
            return CLOTH, OCHRE
        return CLOTH, ORANGE
    rings(m, fabric, n, 109., surface, paint)

    def line(stations, theta, tone, radius, depth=.08):
        path = []
        for st in subdivide(stations):
            t = theta(st[0])
            path.append(add(surface(st, t)[0], (-sin(t)*depth, cos(t)*depth, 0.)))
        tube(m, path, radius, CLOTH, tone, 6)
        return path

    # Double bound centre zip, a raised pull tab and two slanted zips
    # below the lower band. Keep the hardware attached to the folds.
    for sign in (-1, 1):
        line(profile[4:34], lambda z: sign*tau/n, HEM, .145)
        line(profile[6:12], lambda z: sign*(.49+.061*(z-3.4)), PANEL, .32, .13)
        line(profile[6:12], lambda z: sign*(.52+.061*(z-3.4)), CORD, .096, .11)
        line(profile[6:35], lambda z: sign*18*tau/n, PANEL, .118, .032)
        line(profile[35:], lambda z: sign*20*tau/n, (53, 65, 73), .062, .008)
    line(profile[5:33], lambda z: 0., STITCH, .12, .12)
    x, y, z = surface(profile[32], 0.)[0]
    patch(m, (x, y+.39, z-.44), (1.12, .77, 1.79), CORD)
    tube(m, [(x, y+.65, z), (x+.13, y+1.03, z-.72),
             (x+.5, y+1.42, z-2.22), (x+.55, y+1.46, z-2.54)], .19, CLOTH, HEM)
    patch(m, (x+.55, y+1.47, z-2.76), (.66, .35, 1.09), PANEL)
    patch(m, (x+.55, y+1.63, z-2.91), (.46, .06, .18), OCHRE)

    # Narrow phone pocket, set in vertically alongside the left stripe.
    pocket = line(profile[27:33], lambda z: -.79-.005*(z-33.), PANEL, .37, .16)
    line(profile[27:33], lambda z: -.753-.005*(z-33.), OCHRE, .105, .11)
    x, y, z = pocket[-1]
    tube(m, [(x+.13, y+.19, z), (x+.55, y+.74, z-.62),
             (x+.59, y+.72, z-2.28)], .14, CLOTH, HEM)
    patch(m, (x+.6, y+.73, z-2.39), (.54, .32, .93), PANEL)
    stand_collar(m)
    return m


def stand_collar(m):
    # A fleece crew under the opened jacket. Its inside edge disappears
    # into the neck below the exposed skin rather than filling the collar.
    crew = [(49.41, 8.27), (51.25, 8.08), (52.19, 7.61), (52.48, 7.55),
            (52.69, 7.61), (53.61, 7.36), (53.82, 7.28), (53.95, 7.11),
            (53.94, 6.85), (53.75, 6.55), (53.24, 5.94)]

    def fleece(st, t):
        z, r = st
        r += .059*cos(32.*t)+.113*sin(3*t+.57)
        z += .13*sin(3.*t+.08)-1.77*max(cos(t), 0.)**3
        return (-r*sin(t), (r+.29)*cos(t)+1.2, z), .89+.06*sin(32*t)
    rings(m, crew, 64, 46., fleece, lambda k, t: (CLOTH, HEM if k in (3, 8, 9, 10) else SHELL))

    # Sweep a folded section from one side of the open zip, round the
    # nape, back to the other. The top has a true returned lip and lining.
    # Each tuple is elevation, shell offset and the finish of the next seam.
    curve = [(0., -1.03, HEM), (.17, -.88, HEM), (.69, -.94, PANEL),
             (.91, -.88, PANEL), (1., -.72, PANEL), (1.02, -.48, NAVY),
             (1., -.16, CORD), (.97, -.025, NAVY), (.927, -.032, SHELL),
             (.904, -.081, PANEL), (.871, -.047, SHELL), (.72, .023, SHELL),
             (.58, .014, SHELL), (.44, -.094, SHELL), (.31, .038, SHELL),
             (.245, .054, CORD), (.231, .052, SHELL), (.21, .031, PANEL),
             (.17, -.057, SHELL), (.091, -.06, SHELL), (.01, -.27, HEM)]
    def fold(t, h, depth):
        f = max(0., cos(t))**3
        # The two facing edges spread as they turn up towards the jaw.
        angle = t+(.106+.305*h)*(1.-t/pi)*(1.-ease(min(t, tau-t), .0, 1.04))
        low = 48.51-6.49*f+.14*sin(2*t+.8)
        high = 55.65-4.47*f-.55*cos(t)+.38*sin(2.*t-.35)+.21*cos(4.*t+.17)
        z = low+(high-low)*h
        roll = (.18*sin(4*t+2.2*h)+.145*cos(7*t-1.15*h)
                +.16*sin(2.4*tau*h+1.23*sin(3*t))*bell(h, .39, .286))
        # The facing stays taut at the zip and upper lip. Below it the
        # outer cloth puckers gently where the stand is sewn into the yoke.
        crease = h+.123*cos(3*t-.37)-.082*sin(6*t+.38)
        roll += ((.18*bell(crease, .29, .137)-.17*bell(crease, .467, .108))
                 *ease(abs(sin(t)), .17, .68)*ease(depth, -.62, -.18)
                 *ease(h, .02, .24)*(1.-ease(h, .58, .84)))
        r = (1.-h)*(10.88+3.64*f)+h*(8.47+3.31*f)+depth+roll
        return (-r*sin(angle), (r+.44)*cos(angle)+1.12, z), 1.+.33*roll

    count = 64
    for i in range(count+1):
        a = i*tau/count
        row = [m.node(*fold(a, h, d)) for h, d, _ in curve]
        if i:
            m.join(prev, row, (i-1)*tau*9.5/count, a*9.5, 15.6,
                   lambda k: (CLOTH, curve[k][2]))
        if i in (0, count):
            # Walk from the base to the rounded lip joining opposite
            # layers. A flat centre fan would fold over on this curved zip.
            inner, outer = 0, len(row)-1
            while outer > inner+1:
                if curve[inner+1][0] <= curve[outer-1][0]:
                    tri = [inner, inner+1, outer]
                    inner += 1
                else:
                    tri = [inner, outer-1, outer]
                    outer -= 1
                if not i:
                    tri.reverse()
                m.tri([row[k] for k in tri], [(curve[k][0], curve[k][1]*.1) for k in tri],
                      CLOTH, HEM)
            track = [fold(a, h/12., .076)[0] for h in range(13)]
            tube(m, track, .122, CLOTH, HEM, 6)
        prev = row


def trousers(kind, side=1):
    m = Mesh()
    if kind == "seat":
        rows = [(-11.89, 9.88, 7.9), (-10.21, 14.55, 11.54), (-8., 17.7, 13.),
                (-4., 19.36, 14.34), (0., 19.65, 14.54), (4., 18.81, 13.99), (6., 18.14, 13.52)]
    elif kind == "thigh":
        rows = [(-6.48, 3.04, 3.56), (-5.74, 4.42, 5.19), (-4.2, 6.22, 6.01),
                (-1.1, 7.42, 7.85), (1.01, 7.66, 7.86), (3.2, 7.74, 7.99),
                (4.12, 7.75, 8.08), (4.92, 7.78, 8.04), (5.78, 7.73, 7.94),
                (6.86, 7.82, 8.19), (7.96, 7.61, 8.1), (9., 7.77, 8.18),
                (10.4, 7.88, 8.41), (12., 7.88, 8.56), (14., 7.98, 8.83),
                (17.9, 8.26, 9.21), (23., 8.86, 9.83), (28.5, 9.21, 10.65),
                (30.1, 9.41, 10.95), (31.7, 9.52, 11.3), (33.09, 9.63, 11.45),
                (34., 9.72, 11.74), (35., 9.81, 11.88), (36.14, 9.73, 11.83),
                (37.21, 9.61, 11.78), (38.1, 9.4, 11.71), (39.51, 9.31, 11.58),
                (41., 9.16, 11.38), (44., 8.87, 10.71), (48.2, 8.21, 9.44),
                (50.73, 6.63, 7.87)]
    else:
        rows = [(-.31, 6.35, 6.47), (.02, 6.92, 7.05), (.41, 7.1, 7.17),
                (.96, 7.1, 7.1), (1.4, 6.89, 6.96), (2., 6.93, 7.09), (2.93, 7., 7.08),
                (3.92, 7.08, 7.17), (4.62, 7.11, 7.22), (5.46, 6.99, 7.23),
                (6.9, 7.06, 7.21), (7.73, 7.04, 7.31), (8.48, 6.92, 7.22),
                (9.74, 6.88, 7.19), (11.6, 6.96, 7.3), (12.36, 7., 7.34),
                (12.91, 7.07, 7.39), (14.6, 7.23, 7.63), (16.29, 7.34, 7.81),
                (17.85, 7.4, 7.92), (18.23, 7.42, 7.96), (20., 7.51, 8.08), (23.1, 7.8, 8.44),
                (28.08, 8.06, 8.91), (30.81, 8., 8.84), (33.5, 7.87, 8.61),
                (34.76, 7.78, 8.34), (35.65, 7.68, 8.22), (36.44, 7.52, 8.08),
                (37.64, 7.58, 7.94), (38.49, 7.53, 7.88), (39.51, 7.59, 7.79),
                (42.83, 7.58, 7.8), (45.3, 7.35, 7.23), (48.31, 5.66, 5.55),
                (50., 3., 2.89)]

    def shape(p, t):
        z, a, b = p
        if kind == "calf":
            dist = abs(z-15.38)
            spacing = (0., .38, -.38)[round(t*36/tau)%3]
            t += (1.-ease(dist, 2.48, 4.5))*(spacing*tau/36+.032*(z-15.38))
        c, s = cos(t), sin(t)
        if kind == "seat":
            return (.94*a*c, .94*b*s-1.07, z-.47*sin(3*t)), .98-.107*ease(z, -5., 1.)
        if kind == "thigh":
            h = z-1.91*c+.92*sin(2*t)
            hip = z-3.85*s+1.57*cos(2*t)
            crease = ((.75*bell(h, 6.21, 1.3)-.64*bell(h, 7.73, .92)
                       +.51*bell(h, 9.31, 1.25)-.32*bell(h, 11., .94))*(.5+.55*c*c)
                      +(.43*bell(hip, 32.95, 1.36)-.56*bell(hip, 34.58, 1.17)
                        +.46*bell(hip, 36.1, 1.48))*(.42+.54*s*s))
            offset = -.67*ease(z, 14., 41.)
            hem = 0.
        else:
            h = z-1.09*sin(2.*t)-.43*cos(3.*t-.43)
            crease = (.64*bell(h, 4.4, 1.)-.46*bell(h, 5.5, .76)
                      +.43*bell(h, 6.5, .86)-.39*bell(z+.94*c, 8.63, .79)
                      +(.64*bell(z-1.76*c, 36.44, 1.18)
                        -.55*bell(z-1.57*c, 37.91, .97))*(.72-.45*s))
            offset = -.72*bell(z, 26., 14.)
            # Let the front hem drape onto the laces. The long back
            # covers the padded heel collar even in plantar flexion.
            hem = (1.-ease(z, 1., 9.))*(1.38*max(0., s)**2-.22)
            b += .45*(1.-ease(z, .6, 7.))
        wave = .22*sin(5*t-.12*z)+.131*cos(8*t+.09*z)+.21*sin(3*t+.131*z)
        d = crease+wave
        light = 1.+.153*d+.125*crease
        x, y = (a+d)*c, (b+d)*s+offset
        z += hem+.46*cos(2*t+.14*z)
        if kind == "thigh":
            # Narrow into the shared seat under the hem, keeping full
            # volume below the hip crease and at the knee.
            tuck = ease(z, 27., 34.)
            x *= 1.-.112*tuck
            y -= (.214*y+.56)*tuck
            light *= 1.-.161*ease(z, 27., 37.5)
        return (x, y, z), light

    def fabric(k, t):
        z = rows[k][0]
        if kind == "calf":
            if 12.91 < z <= 17.85:
                return CLOTH, TAPE if int(t*36/tau)%3 != 1 else CORD
            if z < 1. or 12.36 < z <= 12.91 or 17.85 < z <= 18.23:
                return CLOTH, HEM
        if abs(sin(t)) < .1 and kind != "seat":
            return CLOTH, PANEL
        if (kind == "thigh" and z < 9.) or (kind == "calf" and z > 34.):
            return CLOTH, PANEL
        return CLOTH, NAVY
    rings(m, rows, 36 if kind == "calf" else 32, 54., shape, fabric)
    if kind == "thigh":
        cargo_pocket(m, rows, shape, side)
    if kind == "calf":
        for sign in (-1, 1):
            tube(m, [add(shape(p, 0. if sign > 0 else pi)[0], (.06*sign, 0., 0.))
                     for p in rows[20:31]], .079, CLOTH, CORD, 5)
    return m


def cargo_pocket(m, trouser, shape, side):
    """Sewn to the trouser panel, with rolled edges and a pleated gusset."""
    front = [(-1., .17), (-.981, .49), (-.92, .72), (-.856, .689),
             (-.798, .94), (-.68, 1.), (-.51, 1.), (-.26, 1.), (0., 1.),
             (.24, 1.), (.49, 1.), (.68, 1.), (.798, .94), (.856, .689),
             (.92, .72), (.981, .49), (1., .17)]
    section = front+[(u, -.29) for u, _ in reversed(front)]

    def seam(row, lower):
        # Stitch each edge to the matching point on the curved backing.
        # A fan would cut across the convex surface of the thigh.
        for j in range(len(front)-1):
            ids = [row[j], row[j+1], row[-2-j], row[-1-j]]
            if lower:
                ids.reverse()
            u, v = front[j][0], front[j+1][0]
            m.tri(ids[:3], ((u,0.), (v,0.), (v,.14)), CLOTH, PANEL)
            m.tri([ids[0], ids[2], ids[3]], ((u,0.), (v,.14), (u,.14)), CLOTH, PANEL)
    courses = [(14.83, .85, .27), (15.24, .93, 1.16), (15.82, .97, 1.48),
               (16.88, 1., 1.67), (18.71, 1., 1.47), (21.4, 1., 1.32),
               (23.73, 1., 1.28), (25.69, 1., 1.09), (26.98, 1., .99),
               (27.33, 1.04, 1.56), (27.75, 1.04, 1.64), (28.19, 1.04, 1.51),
               (29.4, 1.03, 1.29), (30.51, 1.02, .89), (31.08, .98, .21)]
    stitch = []
    for i, (z, width, depth) in enumerate(courses):
        a, b = next((a,b) for a,b in zip(trouser, trouser[1:]) if a[0] <= z <= b[0])
        coords = lerp(a, b, (z-a[0])/(b[0]-a[0]))
        row = []
        for u, weight in section:
            t = -.08+.684*u*width
            p, light = shape(coords, t)
            dart = .16*sin(5.*u+.23*z)*bell(z, 20.4, 4.53)
            sag = (.45*bell(z, 27.5, 1.64)+.51*bell(z, 15.8, 2.22))*u*u
            amount = depth*weight+dart if weight>0. else weight
            q = add(p, (amount*cos(t), amount*sin(t), sag))
            row.append(m.node(q, light*(.91+.14*weight+.264*dart-.18*bell(z, 26.98, .34))))
        if i:
            def finish(j):
                if j in (2, 3, 12, 13):
                    return CLOTH, HEM
                if i == 10:
                    return CLOTH, CORD
                if i > 10:
                    return CLOTH, OCHRE if i == 12 and j == 11 else PANEL
                if i == 9 or i <= 2:
                    return CLOTH, PANEL
                if side < 0 and j in (5, 6, 7):
                    return CLOTH, (31, 49, 58)
                return CLOTH, SHELL
            m.join(prev, row, courses[i-1][0], z, 32., finish)
        else:
            seam(row, True)
        if side < 0 and 1 <= i <= 8:
            stitch.append(m.p[row[8]])
        prev = row
    seam(prev, False)
    if stitch:
        tube(m, stitch, .092, CLOTH, CORD, 5)


def knee():
    # A two-dart knee patch: shallow channels flex above and below the
    # kneecap while the top and bottom fade back inside the trouser leg.
    m = Mesh()
    profile = [(-10.02, 4.3, 3.2), (-9.12, 5.69, 4.91), (-7.81, 6.26, 5.61),
               (-6.14, 6.56, 6.21), (-5.31, 6.71, 6.46), (-4.65, 6.81, 6.62),
               (-3.81, 6.95, 6.78), (-1.9, 7.17, 7.02), (.5, 7.37, 7.08),
               (1.9, 7.32, 7.01), (3.64, 7.31, 6.79), (4.38, 7.22, 6.59),
               (5.17, 7.17, 6.42), (6.11, 7.09, 6.17), (7.81, 6.73, 5.76),
               (9.14, 5.79, 4.98), (9.91, 4.39, 3.24)]

    def panel(st, t):
        z, w, h = st
        s, c = sin(t), cos(t)
        dart = bell(abs(z), 4.53, .58)*max(s, 0.)**2
        y = 2.21+h*roundpower(s, .88)-.29*dart
        z += .53*s+1.04*c*c*(z/8.)
        return (w*roundpower(c, .91), y, z), .98-.21*dart+.054*sin(5.*t+.37*z)
    rings(m, profile, 28, 43., panel, lambda k, t: (CLOTH, (28, 38, 44) if sin(t) > .55 else PANEL))
    for sign in (-1., 1.):
        path = [panel(p, pi*.5+sign*2.*pi/7)[0] for p in profile[1:-1]]
        tube(m, path, .085, CLOTH, (54, 68, 74), 5)
    return m


def shoulder():
    """Set-in delivery sleeve. Circumferential rows follow the curved yoke
    seam over the deltoid and turn down at the front and back armholes.
    The tape, welt and its topstitch are part of the continuous cloth.
    """
    m = Mesh()
    n = 48
    stations = [x for x, _ in UPPER if x <= 15.74]
    stations += [15.83, 16., 16.11, 16.24, 17.35, 18.58, 19.87, 20.98,
                 21.11, 21.22, 21.39, 21.48, 21.94, 22.67, 23.45, 24.28,
                 25.11, 25.97, 26.83, 27.63, 28.41, 28.93, 29.24, 29.41,
                 29.53, 29.71, 29.87, 29.96, 30.31, 30.87, 31.66, 32.55,
                 33.43, 34.21, 34.93, 35.56, 36.14, 36.45]

    def at(u, j):
        # Pin the braid at the elbow and the turned lip at the sleeve head.
        a = tau*j/n+.05*sin(.21*u)
        band = ease(u, 13., 16.11)*(1.-ease(u, 21.11, 24.47))
        a += band*(0., .365, -.365)[j%3]*tau/n
        a += .043*min(2.5, max(-2.5, u-18.61))*ease(u, 10., 16.)*(1.-ease(u, 23., 30.))
        c, s = cos(a), sin(a)
        bias = max(0., min(1., (u-21.48)/6.93, (35.56-u)/5.25))
        x = u+bias*(-1.32+3.73*c+.72*cos(2*a+.19)+1.81*bell(c, -.41, .63))
        for (lo, r0), (hi, r1) in zip(UPPER, UPPER[1:]):
            if x <= hi:
                radius = r0+(r1-r0)*(x-lo)/(hi-lo)
                break
        (z, lateral, width), gain = sleeve_point(x, radius, a, True)
        # Cloth pulls diagonally from the sleeve head, with short, softer
        # compression folds confined to the free fabric above the band.
        free = ease(u, 21.22, 22.84)*(1.-ease(u, 28.5, 29.41))
        h = x+3.42*s-1.23*c+.29*cos(3*a)
        fan = (.38*bell(h, 26.88, 1.03)-.33*bell(h, 28.19, .82)
               +.14*bell(h, 29.27, .96))*(.21+.79*max(0., c))
        fall = (.22*sin(4*a+.24*x)+.13*sin(7*a+.41*x)
                -.24*bell(s+.095*(x-26.), -.57, .25)*max(0., c))
        # Edge of a doubled yoke. The bottom of the fold is recessed,
        # the outer layer rolls over it, then lies flat under the stitch.
        d = u-29.41
        welt = (.075*bell(d, -.52, .33)-.136*bell(d, -.041, .152)
                +.135*bell(d, .31, .19)+.047*bell(d, .69, .25))
        edge = abs(u-18.61)-2.5
        binding = (.066*bell(edge, -.119, .173)-.054*bell(edge, .096, .095)
                   +.038*bell(edge, .301, .126))
        dent = free*(bell(a, .88, .082)+bell(a, 4.26, .091))
        relief = free*(fan+fall)+welt+binding-.117*dent
        lateral += relief*c-.28*ease(x, 23., 29.)*max(c, 0.)**2*bell(x, 28., 4.)
        width = width*(1.-.062*ease(x, 20., 26.))+relief*s
        # Turn the sleeve allowance in under the yoke as the arm swings.
        tuck = ease(x, 34.93, 36.45)
        lateral -= .88*ease(x, 31.4, 36.45)+.96*tuck
        z += (.28*bell(x, 32.6, 2.4)-1.13*ease(x, 32.65, 36.45))*ease(x, 22., 28.)-1.21*tuck
        gain *= (.901+.099*ease(x, 1.21, 6.53))*(1.+.245*relief-.117*dent)
        return (lateral, width, z), gain

    def cloth(u, j):
        if 16.11 < u <= 21.11:
            if j%3 == 1:
                return (59, 73, 79)
            return (122, 139, 143) if u in (16.24, 21.11) else TAPE
        if u in (15.83, 21.48, 29.96):
            return (67, 82, 88)
        if u in (16.11, 21.22, 29.41, 29.53):
            return HEM
        return (33, 49, 60) if u > 29.53 else (36, 57, 70)

    paths = [[], [], [], []]
    for k, u in enumerate(stations):
        row = [m.node(*at(u, j)) for j in range(n)]
        if k:
            m.join(prev, row, stations[k-1], u, 40., lambda j: (CLOTH, cloth(u, j)))
        else:
            m.cap(row, (0., 0., u-.17), (CLOTH, PANEL), True)
        if 1.2 <= u <= 15.74 or 21.48 <= u <= 29.24:
            for i, j in enumerate((7, 33)):
                paths[i+(2 if u > 21. else 0)].append(m.p[row[j]])
        prev = row
    m.cap(prev, add(mean([m.p[p] for p in prev]), (0., 0., .13)), (CLOTH, SHELL))
    for path in paths:
        tube(m, path, .062, CLOTH, (47, 63, 71), 5)
    return m


def boot():
    m = Mesh()
    # Left last. Width changes from the heel cup through the instep and
    # broadens under the metatarsal heads. The sole rolls up at both ends.
    rows = [(.62, 5.55, -8.13, 19.42), (.88, 6.17, -8.64, 20.04),
            (1.74, 6.34, -8.77, 20.27), (2.22, 6.39, -8.83, 20.32),
            (2.48, 6.4, -8.86, 20.41), (2.77, 6.37, -8.79, 20.42),
            (3.1, 6.27, -8.68, 20.34), (3.54, 6.24, -8.56, 20.12),
            (3.83, 6.16, -8.47, 19.95), (4.14, 6.06, -8.39, 19.86),
            (5.69, 5.99, -8.18, 19.31), (6.81, 5.86, -7.89, 18.44),
            (7.69, 5.76, -7.69, 16.92), (8.32, 5.66, -7.54, 14.81),
            (8.93, 5.53, -7.45, 12.16), (9.9, 5.47, -7.41, 9.62),
            (11.11, 5.61, -7.3, 8.17), (12.47, 5.83, -7.18, 7.23),
            (13.42, 6., -7.16, 6.78), (14.71, 6.16, -7.21, 6.53),
            (15.21, 6.13, -7.18, 6.41), (15.51, 5.65, -6.99, 6.19)]

    def shoe(p, t):
        z, width, lo, hi = p
        # The boundary of the moulded toe bumper stays on a particular
        # mesh column. On the curved vamp, a simple Y cutoff leaves stairs.
        if sin(t) > 0. and z > 3.54:
            turn = (-.27+.54*ease(z, 5.54, 8.67))*ease(z, 3.54, 4.12)
            t += sin(2.*t)*turn*(1.-ease(z, 8.24, 9.12))
        s = roundpower(sin(t), .84)
        c = roundpower(cos(t), .71)
        y = lo+(hi-lo)*(.5+.5*s)
        front = ease(y, 4., 18.)*(1.-ease(z, 8., 14.))
        x = width*c*(1.-.11*bell(y, -.54, 5.67))-.91*front
        z += 1.02*ease(y, 14., 20.)*(1.-ease(z, 3., 8.))+.57*ease(-y, 6., 9.)
        shade = 1.-.12*bell(z, 4.22, .61)-.17*ease(z, 9.2, 14.5)
        if z > 5.6:
            # Compression across the instep and behind the ankle padding.
            shade += .073*cos(3.13*z+.47*y)*bell(y, 4.32, 4.16)
        return (x, y, z), shade

    def tone(k, t):
        if k == 5:
            return CLOTH, (68, 78, 82)
        if k <= 6 or k >= 19:
            return CLOTH, SOLE
        if k == 7 or k == 18:
            return CLOTH, (48, 57, 61)
        if k <= 9:
            return CLOTH, HEM
        if k <= 13 and sin(t) > sin(.2*pi):
            return CLOTH, (33, 39, 43)
        if sin(t) < -.81:
            return CLOTH, SOLE
        if k > 13 and sin(t) > .86:
            return CLOTH, (37, 43, 47)
        return CLOTH, (62, 59, 56)
    rings(m, rows, 40, 67., shoe, tone)
    for y, width in [(-6.07, 7.8), (-3.92, 9.15), (-1.68, 9.58),
                     (4.23, 10.52), (6.46, 11.08), (8.69, 11.45),
                     (10.97, 11.37), (13.23, 10.72), (15.45, 9.49), (17.51, 7.16)]:
        for s in (-1., 1.):
            z = .61+.56*ease(y, 14., 19.)
            patch(m, (s*width*.254-.68*ease(y, 9., 16.), y, z), (width*.465, 1.79, 1.14), SOLE, edge=.12)
    def normal(i, t):
        u = sub(shoe(rows[i], t+.03)[0], shoe(rows[i], t-.03)[0])
        v = sub(shoe(rows[i+1], t)[0], shoe(rows[i-1], t)[0])
        return unit(cross(u, v))

    def foot(i, t, offset):
        return add(shoe(rows[i], t)[0], mul(normal(i,t), offset))

    # Anchor both eyestays and the laces to the actual last. Cross the
    # laces at two heights, following the rising padded tongue in between.
    for sign in (-1., 1.):
        angle = pi*.5+sign*.15*pi
        stay = [foot(i, angle, .036) for i in range(14, 20)]
        tube(m, stay, .46, CLOTH, (29, 34, 37), 6)
        for i in range(14, 19):
            u = unit(sub(foot(i, angle+.05, .0), foot(i, angle-.05, .0)))
            v = cross(normal(i, angle), u)
            hole = foot(i, angle, .452)
            loop = [add(add(hole, mul(u, .269*cos(j*pi/4))), mul(v, .26*sin(j*pi/4)))
                    for j in range(9)]
            tube(m, loop, .071, CLOTH, (99, 102, 98), 5)
            if i == 18:
                continue
            path = []
            for j in range(7):
                t = j/6.
                theta = angle-sign*.3*pi*t
                d = .445+(.02+.155*sign)*sin(t*pi)
                path.append(lerp(foot(i, theta, d), foot(i+1, theta, d), t))
            tube(m, path, .143, CLOTH, (90, 92, 85), 6)
        # Backstays and a stitched rand over the forefoot.
        seam = [foot(i, pi*.5+sign*.3*pi, .032) for i in range(9,14)]
        tube(m, seam, .096, CLOTH, SOLE, 6)
        seam = [foot(i, pi*.5+sign*(.39+.031*(i-10))*pi, .04) for i in range(10,18)]
        tube(m, seam, .117, CLOTH, (71, 79, 81), 6)
    tube(m, [foot(13, j*pi/20, .015) for j in range(4,17)], .098, CLOTH, SOLE, 6)
    tube(m, [(-.72, -7.08, 12.09), (-.72, -8.24, 14.63), (0., -8.34, 15.88),
             (.72, -8.24, 14.63), (.72, -7.08, 12.09)], .35, CLOTH, OCHRE)
    return m


def neck():
    """Blend into the nape under both nod and axial rotation of the skull."""
    m = Mesh()
    # The upper centre moves anteriorly inside the skull. The face is
    # already offset in its pivot frame; a plumb cylinder shows its lid
    # through the nape when the operator looks over his shoulder.
    rows = [(-3., 8.53, 7.72, 0.), (-1., 7.92, 7.16, 0.),
            (.61, 7.27, 6.63, -.14), (1.84, 6.75, 6.18, -.19),
            (3.21, 6.18, 5.85, -.16), (4.24, 5.84, 5.54, -.06),
            (5.14, 5.57, 5.26, .08), (5.73, 5.45, 5.11, .23),
            (6.36, 5.36, 4.98, .36), (7.12, 5.26, 4.81, .49),
            (8., 5.13, 4.63, .67), (9., 4.94, 4.44, .85),
            (10., 4.64, 4.24, .97), (11.08, 4.24, 3.98, 1.08),
            (12., 3.68, 3.43, 1.23), (12.95, 3.08, 2.92, 1.38)]

    def skin(p, t):
        z, w, h, cy = p
        c, s = cos(t), sin(t)
        # Oblique sternocleidomastoid pair, small throat relief, and
        # broad upper trapezius where the fleece touches the neck.
        muscle = .32*bell(c, .83-.082*z, .207)*bell(z, 6., 4.04)
        throat = .34*bell(c, 1., .069)*bell(z, 5.36, 1.33)
        nape = .36*bell(c, -.57, .41)*bell(z, 1.44, 2.7)
        r = muscle+throat+nape
        shadow = (.944-.241*ease(z, 5.25, 8.86)-.22*(1.-ease(z, 2.55, 5.95))
                  -.081*ease(c, .11, .93)+.093*r)
        return (-(w+r)*s, cy+(h+r)*c, z), shadow
    rings(m, rows, 48, 37., skin, lambda k, t: (CLOTH, (172, 119, 94)))
    return m


def grip():
    # Lock contact to the 28 mm grip. Translate the palm pattern so the
    # tool's rotational axis is local Y. The origin lies on the handle.
    m = Mesh()
    build_palm(m, "Wrench")
    for i, (x, y, z) in enumerate(m.p):
        dx, dz = x-1.30, z+3.47
        r = sqrt(dx*dx+dz*dz)
        if r < 2.19:
            touch = 1.402+.075*(r-1.44)
            k = (touch+(r-touch)*ease(r, 1.56, 2.19))/r
            dx, dz = k*dx, k*dz
        m.p[i] = dx, y, dz
    return m


def tiller():
    """Axis of the two grips is X. The pump stem enters at Z = -18.24 cm."""
    m = Mesh()
    right = [(19.29, 0., 0.), (19.65, 0., 0.)]
    for j in range(1, 13):
        a = j*7*pi/144
        right.append((19.65+2.53*sin(a), 0., 2.53*(cos(a)-1.)))
    for j in range(10):
        a = 7*pi/12+j*5*pi/108
        right.append((15.8+3.*sin(a), 0., -15.24+3.*cos(a)))
    tube(m, right+[(-x, y, z) for x, y, z in reversed(right)], 1.78, CLOTH, SOLE, 24)

    def cylinder(x1, x2, radius, tone):
        tube(m, [(x1, 0., 0.), (x1+.061, 0., 0.), (x2-.061, 0., 0.),
                 (x2, 0., 0.)], radius, CLOTH, tone, 24)
    cylinder(-9.02, 9.02, 1.56, PANEL)
    for side in (-1, 1):
        for a, b, r, tone in [(8.18, 8.67, 1.72, SOLE), (8.63, 8.92, 1.73, CORD),
                               (8.84, 19.64, 1.4, HEM), (19.49, 19.81, 1.84, CORD),
                               (19.76, 20.09, 1.86, SOLE)]:
            x1, x2 = sorted((side*a, side*b))
            cylinder(x1, x2, r, tone)
    # Moulded joint where the wide cross tube meets the steering shaft.
    patch(m, (0., 0., -18.27), (7.19, 5.78, 4.88), HEM, .77, .76)
    return m


def release():
    bracket = Mesh()
    tube(bracket, [(0., 0., z) for z in (-18.64, -18., -6.11, -5.15)], .99, CLOTH, STITCH, 16)
    patch(bracket, (0., 0., -5.37), (3.4, 3.16, 3.13), CORD, .68, .69)
    for s in (-1., 1.):
        tube(bracket, [(0., s*y, -5.23) for y in (1.33, 1.5, 1.88, 1.98)], .86, CLOTH, STITCH, 12)
        tube(bracket, [(0., s*y, -5.23) for y in (1.87, 1.92, 2., 2.06)], .41, CLOTH, PANEL, 6)
    paddle = Mesh()
    tube(paddle, [(x, 0., z) for x, z in ((.8, 0.), (1.18, 0.), (2.31, -.11),
                                          (5.1, -.28), (8.17, -.23), (9.67, -.02),
                                          (10.04, .16), (10.27, .33))],
         .94, CLOTH, (170, 35, 18), 16)
    return bracket, paddle


def single(mesh, ident, name, finish=CLOTH, flip=False):
    piece, = mesh.parts(ident, name)
    piece.update(name=name, finish=finish)
    if flip:
        for v in piece["vertices"]:
            v[0], v[3] = -v[0], -v[3]
        for face in piece["triangles"]:
            face.reverse()
    return piece


def pieces():
    fabric, tape = jacket().parts(70, "WorkVest")
    fabric.update(name="WorkVest")
    tape.update(name="SilverBands", finish="plain")
    yield fabric
    yield tape
    yield single(trousers("seat"), 72, "Trousers")
    yield single(trousers("thigh"), 73, "CargoLeft")
    yield single(trousers("thigh", -1), 74, "CargoRight", flip=True)
    yield single(trousers("calf"), 75, "Shin")
    last = boot()
    yield single(last, 76, "BootLeft", RUBBER)
    yield single(last, 77, "BootRight", RUBBER, True)
    yield single(shoulder(), 78, "Shoulder")
    yield single(sleeve(False, delivery=True), 79, "Forearm")
    yield single(knit_cuff(), 80, "Cuff")
    palm = grip()
    yield from palm.parts(81, "TillerRight")
    yield from palm.parts(83, "TillerLeft", mirror=True)
    yield single(neck(), 85, "Neck", "skin")
    yield single(knee(), 86, "KneeGuard")
    yield single(tiller(), 87, "Tiller", RUBBER)
    bracket, paddle = release()
    yield single(bracket, 88, "ReleasePivot", "metal")
    yield single(paddle, 89, "ReleaseLever", RUBBER)


if __name__ == "__main__":
    meshes = list(pieces())
    assert [m["id"] for m in meshes] == list(range(70, 90))
    total = 0
    for mesh in meshes:
        verts, tris = mesh["vertices"], mesh["triangles"]
        assert all(abs(dot(v[3:6], v[3:6])-1.) < .00004 for v in verts)
        assert all(len(set(t)) == 3 and min(t) >= 0 and max(t) < len(verts) for t in tris)
        total += len(tris)
        print(mesh["id"], mesh["name"], len(verts), "vertices", len(tris), "triangles")
    data = json.dumps(dict(meshes=meshes), separators=(",", ":"), allow_nan=False)
    OUT.write_text(data+"\n", encoding="ascii")
    print("Saved", len(meshes), "meshes,", total, "triangles,", OUT.stat().st_size, "bytes")
