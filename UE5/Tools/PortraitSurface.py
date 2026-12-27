"""Procedural skin, iris and fibre authoring for the freight operator.

All colours are authored in display sRGB. Skin maps use the head's own UVs.
Normals and pose data are linear. No photograph, external file or service.
"""
from pathlib import Path
import struct
import zlib
import numpy as np


ART = Path(__file__).resolve().parents[1] / "SourceArt/Portrait"


def save_map(filename, pixels):
    """Write an RGB(A) 8-bit texture without colour profiles or resampling."""
    rows, cols, nch = pixels.shape
    if nch not in (3, 4) or not np.isfinite(pixels).all():
        raise ValueError(f"Bad texture {filename}")
    data = np.zeros((rows, 1 + cols * nch), dtype=np.uint8)
    data[:, 1:] = np.clip(np.rint(pixels.reshape(rows, -1)), 0, 255).astype(np.uint8)

    def chunk(key, value):
        return struct.pack(">I", len(value)) + key + value + struct.pack(">I", zlib.crc32(key + value))

    header = struct.pack(">IIBBBBB", cols, rows, 8, 2 if nch == 3 else 6, 0, 0, 0)
    body = chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(data.tobytes(), 4)) + chunk(b"IEND", b"")
    ART.mkdir(exist_ok=True, parents=True)
    (ART / filename).write_bytes(b"\x89PNG\r\n\x1a\n" + body)
    print(filename, cols, "x", rows, "channels", nch)


def smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def soft(x):
    return np.exp(-x*x)


def unit(x):
    return x / np.maximum(1e-12, np.linalg.norm(x, axis=-1, keepdims=True))


def shadows(points, normals, triangles):
    """Short-range occlusion around eyelid rims, the ears, mouth and nostrils."""
    i = np.concatenate((triangles[:, 0], triangles[:, 1], triangles[:, 2]))
    j = np.concatenate((triangles[:, 1], triangles[:, 2], triangles[:, 0]))
    rays = unit(points[j] - points[i])
    cavity = np.bincount(i, np.einsum("ni,ni->n", rays, normals[i]), minlength=len(points))
    cavity /= np.maximum(1., np.bincount(i, minlength=len(points)))
    # An additional hemisphere visibility pass; include face centres to fill
    # gaps around the smaller features. Ignore the shoulders inside the coat.
    tri = points[triangles]
    cloud = np.vstack((points, tri.mean(axis=1), (points[i] + points[j])*.5))
    visible = np.zeros(len(points))
    total = np.zeros(len(points))
    for k in range(40):
        phi = k*2.39996323
        z = (k+.5)/20. - 1.
        radial = np.sqrt(1.-z*z)
        axis = np.array([np.sin(phi)*radial, np.cos(phi)*radial, z])
        right = np.array([np.cos(phi), -np.sin(phi), 0.])
        view = np.stack((right, np.cross(axis, right), axis))
        u, v, d = np.einsum("ij,kj->ik", view, cloud)
        uv = np.rint(u*9.).astype(int) + 576*np.rint(v*9.).astype(int) + 166170
        far = np.full(576**2, -100.)
        np.maximum.at(far, uv, d)
        cosine = np.maximum(0., np.einsum("ij,j->i", normals, axis))
        depth = far[uv[:len(points)]] - d[:len(points)]
        visible += cosine * smooth(.14, .35, depth)
        total += cosine
    return np.clip(.94*visible/np.maximum(total, 1.) + .87*np.maximum(0., cavity), 0., 1.)


def complexion(rig, points, normals, faces):
    x, y, z = points.T
    a = np.abs(x)
    front = smooth(4.5, 8., y)
    ao = shadows(points, normals, faces)
    color = np.tile([178., 124., 99.], (len(points), 1))

    def layer(tint, alpha):
        color[:] += (np.asarray(tint) - color) * np.clip(alpha[:, None], 0., 1.)

    # Sun exposure and capillary-rich areas, without directional lighting.
    layer((190., 135., 102.), .38 * soft((z-2.)/4.5))
    layer((177., 114., 89.), .45 * soft((a-5.)/2.5) * soft((z+4.8)/2.5))
    cheeks = soft((a-4.9)/2.) * soft((z+2.25)/1.9) * front
    ear = smooth(6.88, 8., a)*smooth(2., .5, y)*smooth(-3.1, -1.6, y)
    nose = smooth(10., 11.78, y)*soft((z+3.35)/1.52)
    layer((191., 101., 87.), .63*cheeks+.84*ear+.74*nose)
    bridge = soft(a/.65)*soft((z+.52)/1.42)*front
    layer((201., 142., 110.), .36*bridge)
    # A warmer eyelid over a slightly cool, dark lower orbit.
    socket = front*soft((a-3.18)/2.03)*soft((z-.62)/1.48)
    lid = front*soft((a-3.19)/1.59)*soft((z-.92)/.73)
    layer((130., 82., 72.), socket*.69)
    layer((169., 104., 87.), lid*.72)
    layer((135., 94., 88.), front*.62*soft((a-3.38)/1.58)*soft((z+.55)/.54))

    # Inner lip faces and oral mucosa use different values from the exposed
    # vermilion surface. The actual upper/lower boundaries follow the rig.
    inner = rig.landmarks["inner_lips"]
    regions = []
    for side in ("upper", "lower"):
        mask = np.zeros(len(points))
        mask[inner[side+"lip_region"]] = 1.
        regions.append(mask)
    upper, lower = regions
    lip = np.maximum(upper, lower)
    # Diffuse only the colour boundary through the skin topology. Preserve
    # the sharp inner contact line, philtrum shape and beard exclusion.
    links = faces.ravel()
    neighbour = np.roll(faces, -1, axis=1).ravel()
    degree = np.maximum(1., np.bincount(links, minlength=len(points)))

    def vermilion(region):
        soft_edge = region.copy()
        for _ in range(5):
            avg = np.bincount(links, soft_edge[neighbour], minlength=len(points))/degree
            soft_edge += .72*(avg-soft_edge)
        return soft_edge

    layer((147., 83., 72.), vermilion(upper)*.84)
    layer((169., 100., 85.), vermilion(lower)*.82)
    oral = smooth(10.47-.219*a*a, 9.79-.19*a*a, y)*smooth(3.13, 2.45, a)
    oral *= smooth(7.7, 9.22, y)*smooth(-8.1, -7.23, z)*smooth(-4.89, -5.69, z)
    layer((62., 26., 25.), np.maximum(oral, lip*smooth(10.5, 9.03, y)*.8))
    # Colour the wet margins, tear duct, upper lash roots and inset crease.
    for side in ("l", "r"):
        for feature, rgb, t in [
            ("crv_eyelid_upper", (95., 41., 36.), .83),
            ("crv_eyelid_lower", (155., 79., 68.), .86),
            ("crv_eyecrease", (89., 51., 46.), .39),
            ("eye_plica_semilunaris", (179., 78., 71.), .91),
        ]:
            ids = rig.curve(feature+"_"+side)
            color[ids] = color[ids]*(1.-t)+np.array(rgb)*t
    nostril = soft((a-1.02)/.58)*soft((z+3.68)/.44)*smooth(9.71, 10.77, y)
    layer((61., 32., 25.), nostril*1.65)
    under = soft((a-2.8)/1.65)*soft((z+.65-.13*(a-2.)**2)/.3)*front
    fold = soft((a-2.9+.5*(z+4.64))/.205)*soft((z+5.19)/1.78)*front
    color *= (1.-.094*under-.109*fold)[:, None]

    # Stubble density ramps up under the jaw, fades into the cheek and
    # stays away from the moist lip border and the nostrils.
    jaw = smooth(-.15, 2.35, y)*smooth(-11.82, -9.83, z)
    boundary = -7.85 + 6.21*smooth(11.25, 1.36, y) + .11*np.sin(4.5*a+2.4*y)
    jaw *= smooth(boundary+1.1, boundary-1.31, z)
    chin = smooth(-7.65+.14*a, -8.63+.14*a, z)*smooth(3.4, 8.6, y)
    chin *= smooth(-11.77, -10.14, z)
    upperlip = smooth(-4.05-.21*a, -4.74-.21*a, z)*smooth(-5.52-.265*a, -5.1-.245*a, z)
    upperlip *= smooth(3.32, 2.46, a)*smooth(8.86, 10.46, y)*(.48+.52*smooth(0., .55, a))
    sides = smooth(2.27, 3.06, a)*smooth(4.61, 3.81, a)
    sides *= smooth(-4.91, -6.68, z)*smooth(6.11, 8.34, y)*smooth(-10.2, -9.2, z)
    patch = soft((z+7.82)/.45)*soft(a/.87)*smooth(8.79, 10.05, y)
    beard = np.maximum.reduce((chin, jaw, upperlip*.88, sides*.87, patch))
    beard *= 1.-lip
    beard *= 1.-front*smooth(3.1, 2.3, a)*smooth(-7.87+.28*a, -7.32+.25*a, z)*smooth(-5.58-.24*a, -5.93-.21*a, z)
    beard *= np.clip(.89+.06*np.sin(3.35*x+y)+.04*np.sin(3.6*z-7.3*y), .72, 1.)
    layer((70., 54., 48.), beard*.62)

    # Tight haircut with sideburns in front of the ears, hairline behind.
    line = 1.85+4.4*smooth(2.88, 6., y)-7.96*smooth(-.94, -4., y)
    line -= 4.5*soft((y-1.96)/.745)*smooth(5.47, 7.1, a)
    line += .14*np.sin(5.3*x+2.7*y)
    crop = smooth(line-.24, line+.31, z)*smooth(8., 7.05, a)
    layer((51., 40., 33.), crop*.91)
    # Contact from the helmet band and the underside of the lower lip.
    shadow = (1.-(.81-.19*ear)*ao)*(1.-.21*smooth(1.95, 4.3, z))
    shadow *= 1.-.16*smooth(-.24, -.82, normals[:, 2])
    shadow *= 1.-.13*soft((z+7.87-.09*a*a)/.27)*soft(a/1.82)*front
    shadow *= 1.-.11*soft((z+10.41)/2.8)*(1.-front)
    color *= shadow[:, None]
    return np.clip(color, 4., 255.), beard, crop, lip, ao


def field(seed, n, spacing):
    """Bicubic-like smooth lattice noise with seamless boundaries."""
    dim = (n+spacing-1)//spacing
    sample = seed.standard_normal((dim, dim), dtype=np.float32)
    if spacing == 1:
        return sample
    coord = np.arange(n, dtype=np.float32) / spacing
    i = coord.astype(int)
    a = smooth(0., 1., coord-i).astype(np.float32)
    j = (i+1) % dim
    sample = sample[:, i]*(1.-a)+sample[:, j]*a
    return sample[i]*(1.-a[:, None])+sample[j]*a[:, None]


def stamp(field_, xs, ys, width, gain, length=0., dx=0.):
    """Deposit subpixel pores or tapering fibres across a UV island."""
    n = len(field_)
    count = np.size(xs)
    x0, y0 = np.floor(xs).astype(int), np.floor(ys).astype(int)
    radius = int(np.ceil(1.9*np.max(width)))
    for k in range(int(np.max(length))+1):
        progress = np.minimum(1., k/(np.asarray(length)+1.e-6))
        if k:
            valid = k <= np.broadcast_to(length, (count,))
            if not np.any(valid):
                break
        for b in range(-radius, radius+1):
            for a in range(-radius, radius+1):
                u, v = x0+a, y0+b+k
                dd = (u-xs-progress*dx)**2 + (v-ys-k)**2
                dab = gain*soft(np.sqrt(dd)/width)*(1.-.88*progress)
                if k:
                    dab = dab*valid
                np.add.at(field_, (v % n, u % n), dab)


def skin_maps(rig, beard):
    # A local albedo multiplier, around 0.5 in linear light. Include some
    # characteristic colour structure on the face even at the lower mips.
    n = 2048
    rng = np.random.default_rng(18060)
    x = (np.arange(n, dtype=np.float32)[None, :]+.5)/n-.5
    a = np.abs(x)
    v = (np.arange(n, dtype=np.float32)[:, None]+.5)/n
    red = field(rng, n, 32)*4.1 + field(rng, n, 8)*2.8
    tone = field(rng, n, 64)*3.2 + field(rng, n, 16)*3.6 + field(rng, n, 4)*3.3
    grain = field(rng, n, 1)
    pores = field(rng, n, 2)
    height = .052*grain+.097*pores+.042*field(rng, n, 4)
    variation = tone+2.6*pores+2.1*grain
    # The low-frequency root shadow follows the same arch as the 3D fibres.
    # It survives minification when individual hairs become sub-pixel.
    anchor_uv = np.zeros((len(rig.head.points), 2))
    anchor_uv[rig.head.layout[:, 0]] = rig.head.tex[rig.head.layout[:, 1]]
    arch = anchor_uv[rig.curve("brow_middle_line_l")[:29]]
    brow = np.interp(a, arch[:, 0]-.5, arch[:, 1]).astype(np.float32)
    brow += .004*smooth(.161, .19, a)
    brow = brow + .00093*field(rng, n, 16)
    bweight = smooth(.033, .052, a)*smooth(.198, .156, a)
    eyebrow = soft((v-brow)/(.011-.006*smooth(.09, .19, a)))*bweight
    variation -= 74.*eyebrow
    # Lateral orbital creases, the lower eyelid fold, glabellar lines and
    # forehead creases. The same field changes colour and the normal map.
    crease = np.zeros((n, n), dtype=np.float32)
    wrinkle = .00069*field(rng, n, 8)+.00092*field(rng, n, 32)
    for k in range(3):
        length = smooth(.158+.004*k, .181, a)*smooth(.213+.014*k, .181, a)
        y = .382 + (k-1)*.49*(a-.15)+.15*(a-.165)
        crease += .75*soft((v-y-wrinkle)/.0012)*length
        y = .256-k*.014+.38*x*x+.0022*np.sin(64.*x+1.7*k)
        crease += .44*soft((v-y-wrinkle)/.0016)*soft(x/.162)
    crease += soft((v-.41+2.82*(a-.112)**2-wrinkle)/.00155)*soft((a-.116)/.045)
    crease += .67*soft((v-.417+3.1*(a-.114)**2-wrinkle)/.0013)*soft((a-.119)/.045)
    crease += .59*soft((a-.011-.16*(.316-v)-wrinkle)/.0019)*soft((v-.298)/.023)
    crease += .44*soft((a-.1-.32*(v-.52)+.77*(v-.53)**2-wrinkle)/.0024)*soft((v-.521)/.045)
    variation -= 24.*crease
    height -= .22*crease
    # Vertical epithelial texture confined to the lips.
    lips = soft((a/.076)**4)*soft((v-.586)/.034)
    lines = np.sin(x*1140.+field(rng, n, 16)+v*56.)*lips
    variation += 6.7*lines
    height += .093*lines

    # Pigment flecks concentrate along the cheeks and under the eyes.
    count = 1560
    xx = rng.uniform(-.234, .234, count)
    yy = rng.normal(.452, .041, count)
    freckles = np.zeros_like(variation)
    stamp(freckles, n*(.5+xx), n*yy, rng.uniform(.68, 2.2, count),
          rng.uniform(5., 35., count)*soft((np.abs(xx)-.128)/.096))
    # Stubble is baked in UV space from actual surface samples. The wider,
    # low-contrast follicle is visible even as the fine geometry recedes.
    m = rig.head
    uv = m.tex[m.layout[:, 1]]
    trig = m.triangles
    pos = m.points[m.layout[:, 0]]
    p, q, s = pos[trig].transpose(1, 0, 2)
    area = np.linalg.norm(np.cross(q-p, s-p), axis=1)*.5
    rate = np.mean(beard[m.layout[trig, 0]], axis=1) * area
    count = int(rate.sum()*107.)
    ids = rng.choice(len(trig), count, p=rate/rate.sum())
    coords = np.einsum("ij,ijk->ik", rng.dirichlet([1., 1., 1.], count), uv[trig[ids]])*n
    follicles = np.zeros_like(variation)
    stamp(follicles, coords[:, 0], coords[:, 1], rng.uniform(.68, 1.18, count), rng.uniform(13., 57., count),
          rng.uniform(1., 4.8, count), rng.uniform(-1.3, 1.3, count)-np.sign(coords[:, 0]-n*.5)*.51)
    variation -= np.minimum(104., follicles)
    height += np.minimum(.51, .0042*follicles)
    height -= .004*freckles
    # Higher oil content at the centre of the face and the lower lip.
    oil = soft(a/.075)*soft((v-.454)/.096)+.37*soft((v-.282)/.063)
    rough = 142.-24.*oil-35.*lips+tone*.84+grain*5.2+pores*3.47+crease*16.
    rgba = np.stack((187.+variation+red*.37-freckles*.71,
                     187.+variation-red*.67-freckles,
                     187.+variation-red*.51-freckles*1.12, rough), axis=-1)
    save_map("OperatorSurface.png", rgba)
    del rgba
    dy, dx = np.gradient(height)
    normals = unit(np.stack((-dx, -dy, np.ones_like(dx)), axis=-1))
    save_map("OperatorPores.png", (normals+1.)*127.5)


def eye_map():
    """Concentric iris sphincter, crypts, limbal border and a vascular sclera."""
    n = 512
    rng = np.random.default_rng(8945)
    x = ((np.arange(n)[None, :]+.5)/n-.5)*2.8
    z = (.5-(np.arange(n)[:, None]+.5)/n)*2.8
    r = np.hypot(x, z)
    angle = np.arctan2(z, x)
    ambient = .86-.41*smooth(-.035, .67, z)
    edge = smooth(.72, 1.32, r)
    color = np.zeros((n, n, 3))
    color[:] = [200., 193., 184.]
    color -= np.array([42., 67., 64.])*edge[:, :, None]
    vessel = np.zeros_like(r)
    for _ in range(30):
        side = rng.choice([-1., 1.])
        path = rng.uniform(-.81, .58)+rng.uniform(-.48, .57)*(x*side-.56)
        path += .019*np.sin(x*rng.uniform(17., 27.)+rng.uniform(0., 6.283))
        path += .007*np.sin(65.*x+5.*rng.random())
        vessel += soft((z-path)/rng.uniform(.0045, .012))*smooth(.54, 1.23, side*x)
    color -= np.array([9., 39., 34.])*vessel[:, :, None]
    # The limbus has irregular thickness. Keep radial striations continuous
    # across the polar seam and the brown collarette around the pupil.
    beta = angle+.039*np.sin(17.*angle+r*8.)+.042*np.sin(7.*angle-.3)
    ray = np.zeros_like(r)
    for rate in (21, 43, 62, 103, 121, 205, 250):
        ray += np.sin(rate*beta+rng.uniform(-7., 8.)*r+rng.uniform(0., 6.283))
    ray += field(rng, n, 3)*.65
    iris = np.array([54., 81., 81.]) + np.array([8., 10., 10.])*ray[:, :, None]
    gold = smooth(.48, .275, r+.021*np.sin(24.*angle))
    iris += np.array([42., 12., -18.])*gold[:, :, None]
    iris *= (1.-.58*smooth(.481, .564, r+.003*ray))[:, :, None]
    iris = np.maximum(iris, [17., 21., 24.])
    iris += (np.array([8., 10., 12.])-iris)*smooth(.247, .217, r+.002*ray)[:, :, None]
    color += (iris-color)*smooth(.617, .57, r+.0018*ray)[:, :, None]
    color *= ambient[:, :, None]
    # Weak sky fill. The primary glint is view dependent in MakeComplexion.
    fill = soft((x+.174)/.112)*soft((z-.107)/.054)
    color += np.array([66., 76., 84.])*fill[:, :, None]
    save_map("OperatorIris.png", color)
