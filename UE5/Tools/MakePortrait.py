"""Build the freight operator's customised head, eyes, hair and eight poses.

Run with Python + NumPy and UE_ROOT pointing to an existing UE 5.9 install.
All source data stays local. This produces the six meshes in portrait.json
and the texture sources for MakeComplexion.py, without touching the old
MakeHuman fallback. Dimensions are centimetres, +Y forward and +Z up.

This is a custom character built from the licensed local MetaHuman archetype,
not a MetaHuman Creator assembly or a facial capture. The game uses selected
joint poses baked into an animation texture, not the editor plugins.
"""
import argparse
import json
from pathlib import Path
import numpy as np
from PortraitRig import Rig
from PortraitSurface import ART, complexion, eye_map, save_map, skin_maps, smooth, soft, unit


MODELS = ART.parent / "Models"
IDENTITY = dict(mouthCornerPullL=.045, mouthCornerPullR=.064, mouthLipsPress=.065,
                mouthStretch=.038, eyeRelax=.13, eyeLowerLidUp=.036, eyeLidPress=.035,
                browDownL=.13, browDownR=.083,
                browRaiseOuterR=.037, noseNasolabialDeepen=.065, jawClench=.061)
# Corresponds to the eight weights in OperatorExpression() in SolarArt.cpp.
# A two-stage blink wraps the lids around the globe, avoiding linear clipping.
POSES = {
    "BlinkHalf": dict(eyeBlink=.5, eyeRelax=.046, eyeLowerLidUp=.012, eyeLidPress=.023),
    "BlinkShut": dict(eyeBlink=1., eyeRelax=0., eyeLowerLidUp=0., eyeLidPress=.125),
    "Effort": dict(jawClench=.63, mouthLipsPress=.42, mouthCornerDepress=.12,
                   browDownL=.53, browDownR=.49, eyeSquintInner=.24,
                   eyeLidPress=.18, noseNostrilDilate=.22, mouthDimple=.12),
    "Breathe": dict(jawOpen=.146, mouthLipsPress=0., mouthLowerLipDepress=.031,
                    noseNostrilDilate=.19, neckThroatExhale=.27),
    "Acknowledge": dict(mouthCornerPullL=.34, mouthCornerPullR=.42, mouthDimple=.1,
                        eyeCheekRaise=.31, browRaiseOuterR=.19, browDownL=0.,
                        browDownR=0., mouthLipsPress=.019, noseNasolabialDeepen=.13),
    "Attention": dict(browRaiseOuterL=.24, browRaiseOuterR=.16, browRaiseIn=.32,
                      browDownL=0., browDownR=0., eyeWiden=.094),
    "LookDown": dict(eyeLookDown=.46, eyeWiden=.021),
    "LookLeft": dict(eyeLookLeft=.43),
}


def sculpt(coords):
    """Match the helmet, collar and glasses while giving the face an identity."""
    x = -coords[..., 0]
    y = coords[..., 2]-.44
    z = coords[..., 1]-148.70
    a = np.abs(x)
    face = smooth(4.4, 8.82, y)
    jaw = soft((z+7.98)/3.45)
    chin = soft(a/2.1)*soft((z+9.32)/1.69)*face
    cheek = soft((a-4.9)/1.69)*soft((z+2.81)/2.05)*face
    nose = soft(a/1.49)*soft((z+3.16)/1.53)*smooth(9.08, 11., y)
    brow = soft((a-2.85)/2.9)*soft((z-2.01)/.79)*face
    lowerlid = soft((a-3.04)/1.77)*soft((z+.59)/.57)*face
    lips = soft(a/2.47)*soft((z+6.32)/1.09)*face
    # Wider jaw and narrower temples, asymmetric bridge, heavier brow ridge,
    # shallow chin cleft, and a slight roll of the cheek under the eye.
    xx = x*(1.068+.059*jaw-.045*smooth(6.3, 8.8, a))
    xx -= .125*nose-.059*chin
    yy = y+.29*jaw*face+.22*chin-.15*chin*soft((x+.08)/.235)
    yy += .13*cheek+.17*brow+.071*lowerlid-.155*lips
    yy += .15*nose+.124*soft((z+.79)/1.62)*soft(a/.49)*face
    zz = z*1.019-.105*chin-.081*nose+.017*x*brow
    zz -= (z+6.32)*.11*lips
    # Keep one continuous jaw, nape and throat. Taper only where the
    # original clavicles would otherwise break through the jacket collar.
    taper = np.interp(z, [-19,-18,-17,-16,-15,-14,-13,-12,-10],
                      [.405,.46,.52,.62,.75,.88,1.02,1.07,1.12])
    xx += (x*taper-xx)*smooth(-10., -13., z)
    yy -= .6*smooth(-10., -14., z)+.6*smooth(-15., -18., z)
    return np.stack((xx, yy, zz), axis=-1)


def normals(points, indices):
    a, b, c = points[indices].transpose(1, 0, 2)
    raw = np.cross(b-a, c-a)
    result = np.zeros_like(points)
    for k in range(3):
        np.add.at(result, indices[:, k], raw)
    return unit(result)


def indexed(points, tex, colors, layout, triangles, motion, keep=None):
    """Share normals across UV seams and retain separate texture coordinates."""
    order = layout[triangles, 0]
    n = normals(points, order)
    if keep is not None:
        triangles = triangles[np.all(keep[order], axis=1)]
    rows, indices = np.unique(triangles.ravel(), return_inverse=True)
    ids = layout[rows, 0]
    return (points[ids], n[ids], tex[layout[rows, 1]], colors[ids],
            indices.reshape(-1, 3), motion[ids] if motion is not None else None)


class Atlas:
    """One exact, nearest-sampled texel per animated vertex per pose."""
    def __init__(self):
        self.offset = 0
        self.blocks = []

    def store(self, vectors):
        if vectors.shape[1:] != (8, 3):
            raise ValueError(f"Bad pose dimensions {vectors.shape}")
        start = self.offset
        self.offset += len(vectors)
        if self.offset > 256*256:
            raise ValueError("Exceeded animated vertex budget")
        self.blocks.append(vectors)
        return np.arange(start, self.offset)

    def save(self):
        data = np.concatenate(self.blocks, axis=0)
        if not np.isfinite(data).all():
            raise ValueError("Non-finite pose value")
        full_range = np.maximum(.016, np.max(np.abs(data), axis=(0, 2)))
        scale = full_range/127.
        grid = np.full((512, 1024, 3), 128, dtype=np.uint8)
        rmse = []
        for i, name in enumerate(POSES):
            value = data[:, i]
            coded = np.rint(value/scale[i])+128.
            assert np.min(coded) >= 1. and np.max(coded) <= 255.
            y, x = i//4*256, i % 4*256
            pos = np.arange(len(coded))
            grid[y+pos//256, x+pos % 256] = coded.astype(np.uint8)
            error = (coded-128.)*scale[i]-value
            rmse.append(float(np.sqrt(np.mean(error**2))))
            print(name, "max cm", round(float(full_range[i]), 4), "rms mm", round(10*rmse[-1], 5))
        save_map("OperatorMotion.png", grid)
        meta = dict(poses=list(POSES), decode=(255.*scale).tolist(),
                    animatedVertices=self.offset, rmsMillimetres=[v*10. for v in rmse])
        (ART/"OperatorMotion.json").write_text(json.dumps(meta, indent=2)+"\n", encoding="ascii")


class Model:
    def __init__(self, number, name, material):
        self.number, self.name, self.material = number, name, material
        self.sections, self.faces, self.count = [], [], 0

    def append(self, points, normals_, uv, color, indices, atlas_ids=None):
        data = [np.asarray(points), np.asarray(normals_), np.asarray(uv), np.rint(np.clip(color, 0, 255))]
        if atlas_ids is not None:
            data.extend([((atlas_ids % 256+.5)/1024.)[:, None], ((atlas_ids//256+.5)/512.)[:, None]])
        rows = np.hstack(data)
        if not np.isfinite(rows).all():
            raise ValueError(self.name+" contains invalid geometry")
        self.sections.append(rows)
        self.faces.append(indices+self.count)
        self.count += len(points)

    def export(self):
        v = np.concatenate(self.sections)
        faces = np.concatenate(self.faces)
        if np.max(np.abs(np.linalg.norm(v[:, 3:6], axis=1)-1.)) > 1e-4:
            raise ValueError(self.name+" has non-unit normals")
        a, b, c = v[faces, :3].transpose(1, 0, 2)
        n = np.cross(b-a, c-a)
        if self.number in (100, 102):
            reverse = np.einsum("ij,ij->i", n, v[faces, 3:6].mean(axis=1)) < 0
            faces[reverse] = faces[reverse, ::-1]
        valid = np.einsum("ij,ij->i", n, n) > 1.e-14
        faces = faces[valid]
        if len(faces) == 0 or np.min(faces) < 0 or np.max(faces) >= len(v):
            raise ValueError(self.name+" has invalid triangles")
        print(self.number, self.name, len(v), "vertices", len(faces), "triangles")
        v[:, :8] = np.round(v[:, :8], 6)
        return dict(id=self.number, name=self.name, finish=self.material, vertices=v.tolist(), triangles=faces.tolist())


def nose_to_ear_deformation(rig):
    rest = rig.pose(**IDENTITY)
    transforms = [rig.pose(**(IDENTITY | profile)) for profile in POSES.values()]
    parts = {}
    for key in ("head", "teeth"):
        mesh = rig.meshes[key]
        base = sculpt(mesh.deform(rest))
        delta = np.stack([sculpt(mesh.deform(x))-base for x in transforms], axis=1)
        parts[key] = (base, delta)
    return parts


def hair_ribbons(mesh, roots, bends, tips, normal, width, tint, ids):
    """Tapered, two-segment fibres. Endpoint motion can differ from the root."""
    if len(roots) == 0:
        return
    across = unit(np.cross(tips-roots, normal))
    wr = across*width[:, None]
    points = np.stack((roots-wr, roots+wr, bends-wr*.64, bends+wr*.64, tips), axis=1)
    tris = np.array([[0, 1, 2], [1, 3, 2], [2, 3, 4]])+np.arange(len(roots))[:, None, None]*5
    uv = np.tile([[0., 0.], [1., 0.], [.16, .5], [.84, .5], [.5, 1.]], (len(roots), 1))
    value = np.asarray([.84, .93, .97, 1., 1.09])
    color = tint[:, None, :]*value[None, :, None]
    mesh.append(points.reshape(-1, 3), np.repeat(normal, 5, axis=0), uv, color.reshape(-1, 3),
                tris.reshape(-1, 3), ids.ravel())


def fuzz(mesh, atlas, rng, points, n, faces, motion, density, scalp):
    a, b, c = points[faces].transpose(1, 0, 2)
    area = np.linalg.norm(np.cross(b-a, c-a), axis=1)*.5
    rate = density[faces].mean(axis=1)*area
    rate *= np.maximum(0., n[faces].mean(axis=1)[:, 1]+.84).clip(0, 1) if not scalp else 1.
    rate *= (a[:, 2] > -11.71) & (a[:, 2] < (4.11 if scalp else -.8))
    count = int(rate.sum()*(14. if scalp else 32.))
    ids = rng.choice(len(faces), count, p=rate/rate.sum())
    selected = faces[ids]
    weights = rng.dirichlet([1., 1., 1.], count)
    local = np.einsum("ij,ijk->ik", weights, points[selected])
    normal = unit(np.einsum("ij,ijk->ik", weights, n[selected]))
    shifts = np.einsum("ij,ijkm->ikm", weights, motion[selected])
    uv = atlas.store(shifts)
    # The grain follows the jaw rather than radiating uniformly from a sphere.
    comb = np.tile([0., -.6 if scalp else .05, -1.], (count, 1))
    comb[:, 0] = rng.normal(0., .19 if scalp else .32, count)
    comb[:, 0] += .33*np.tanh(local[:, 0]/1.25)
    comb[:, 1] -= .34*smooth(3., 6., np.abs(local[:, 0]))
    comb -= np.einsum("ij,ij->i", comb, normal)[:, None]*normal
    comb = unit(comb)
    root = local+normal*.002
    length = rng.uniform(.19, .45, (count, 1)) if scalp else rng.uniform(.037, .127, (count, 1))
    bend = root+length*(.45*comb+.36*normal)
    tip = root+length*(.91*comb+(.43 if scalp else .31)*normal)
    salt = rng.random(count) < (.103 if scalp else .081)
    color = np.tile([54., 41., 34.] if scalp else [70., 54., 45.], (count, 1))*rng.uniform(.65, 1.39, (count, 1))
    color[salt] = np.array([139., 118., 101.])*rng.uniform(.67, 1.27, (int(salt.sum()), 1))
    width = rng.uniform(.013, .028, count) if scalp else rng.uniform(.006, .013, count)
    hair_ribbons(mesh, root, bend, tip, normal, width, color, np.repeat(uv[:, None], 5, axis=1))


def line_sample(coords, index, weights):
    return coords[index]*(1.-weights[:, None])+coords[index+1]*weights[:, None]


def along(ids, points, n, motion, t):
    curve = points[ids]
    lengths = np.r_[0., np.linalg.norm(np.diff(curve, axis=0), axis=1).cumsum()]
    lengths /= lengths[-1]
    index = np.clip(np.searchsorted(lengths, t, side="right")-1, 0, len(ids)-2)
    weights = (t-lengths[index]) / np.maximum(lengths[index+1]-lengths[index], 1.e-8)
    q = line_sample(curve, index, weights)
    N = unit(line_sample(n[ids], index, weights))
    delta = line_sample(motion[ids].reshape(len(ids), -1), index, weights).reshape(-1, 8, 3)
    return q, N, delta


def brows(rig, hair, atlas, rng, points, n, motion):
    for side in ("l", "r"):
        ids = rig.curve("brow_middle_line_"+side)[:29]
        count = 570
        t = rng.uniform(.008, .99, count)**1.17
        q, normal, shift = along(ids, points, n, motion, t)
        end, _, _ = along(ids, points, n, motion, np.minimum(.995, t+.051))
        tangent = unit(end-q)
        d = unit(np.cross(normal, tangent))*np.sign(q[:, :1])*-1.
        thick = (.041+.241*(1.-t)**.76)*smooth(-.095, .081, t)
        root = q+d*(rng.uniform(-1.04, .94, count)*thick)[:, None]+normal*.011
        length = rng.uniform(.27, .61, (count, 1))*(1.-.49*t[:, None])
        direction = rng.normal(.01, .165, (count, 1))+.91*soft(t[:, None]/.19)
        bend = root+length*(.48*tangent+(.15+direction*.58)*d+.076*normal)
        tip = root+length*(.93*tangent+direction*d+.032*normal)
        color = rng.uniform(.75, 1.36, (count, 1))*np.array([65., 50., 39.])
        width = rng.uniform(.007, .016, count)
        slot = atlas.store(shift)
        hair_ribbons(hair, root, bend, tip, normal, width, color, np.repeat(slot[:, None], 5, axis=1))


def eyelids(rig, hair, wet, atlas, rng, points, n, motion):
    for side in ("left", "right"):
        for margin in ("upper", "lower"):
            top = margin == "upper"
            ids = rig.curve("crv_outer_eyelid_edge_"+side+"_"+margin)
            ids = ids[np.argsort(np.abs(points[ids, 0]))]
            count = 114 if top else 65
            t = np.linspace(.139, .976, count)+rng.uniform(-.002, .002, count)
            q, normal, shifts = along(ids, points, n, motion, t)
            roots = q + np.array([0., .004, .0])
            outward = np.sign(roots[:, 0])
            length = rng.uniform(.26, .54, count) if top else rng.uniform(.104, .245, count)
            length *= np.sin(np.pi*t)**.54
            fall = np.full(count, .22 if top else -.61)
            spread = ((t-.36)*.76+rng.normal(0., .1, count))*outward
            offset = unit(np.stack((spread, np.ones(count), fall), axis=-1))*length[:, None]
            tips = roots+offset
            tips[:, 2] += length*(.22 if top else -.19)
            bends = roots+.54*offset
            bends[:, 2] -= .096*length
            end = shifts.copy()
            if top:
                # The upper lashes roll downward as the lid closes.
                end[:, 0, 2] -= length*.43
                end[:, 1, 2] -= length*.93
                end[:, 1, 1] -= length*.08
                end[:, 6, 2] -= length*.17
            r = atlas.store(shifts)
            b = atlas.store((shifts+end)*.5)
            e = atlas.store(end)
            color = np.array([52., 36., 31.])*rng.uniform(.68, 1.16, (count, 1))
            width = rng.uniform(.006, .012, count)*(.72 if not top else 1.)
            hair_ribbons(hair, roots, bends, tips, normal, width, color,
                         np.stack((r, r, b, b, e), axis=1))
            # The actual tear meniscus follows the eyelid. Keep the rim
            # narrow and low-contrast to avoid a drawn eyeliner appearance.
            t = np.linspace(.05, .96, 46)
            q, normal, shifts = along(ids, points, n, motion, t)
            lane = np.sin(np.pi*t)**.43
            section = np.array([[0., .0, -.021], [0., .017, .0], [0., .0, .022]])
            row = q[:, None, :] + lane[:, None, None]*section[None, :, :]
            color = np.tile([82., 42., 33.] if top else [166., 92., 79.], (len(t)*3, 1))
            uv = np.stack((np.repeat(t, 3), np.tile([0., .5, 1.], len(t))), axis=-1)
            tris = np.array([[0, 3, 1], [1, 3, 4], [1, 4, 2], [2, 4, 5]])
            tris = tris+np.arange(len(t)-1)[:, None, None]*3
            normal = unit(normal+np.array([0., 1.43, 0.]))
            wet.append(row.reshape(-1, 3), np.repeat(normal, 3, axis=0), uv, color,
                       tris.reshape(-1, 3), np.repeat(atlas.store(shifts), 3))


def eyes(rig, models):
    for i, eye in enumerate(("eyeLeft", "eyeRight")):
        m = rig.meshes[eye]
        pivot = sculpt(rig.pivots[i])
        print(eye, "pivot", pivot.round(6))
        # Retain the natural corneal bulge but tuck the back of the globe
        # under the eyelid. The iris rotates with this object's own pivot.
        p = sculpt(m.points)-pivot
        p[:, 1] *= .972
        u = np.clip(.5+p[:, 0]/2.8, .006, .994)
        # Compensate for the sculpt's upper lid asymmetry while retaining
        # the same look-at angles and convergence around both eye joints.
        v = np.clip(.5-(p[:, 2]+.026)/2.8, .006, .994)
        color = np.full((len(p), 3), 255.)
        layout = m.layout.copy()
        layout[:, 1] = layout[:, 0]
        models[4+i].append(*indexed(p, np.stack((u, v), axis=1), color, layout, m.triangles, None))


def build(textures):
    rig = Rig()
    models = [
        Model(99, "OperatorFace", "dermis"),
        Model(100, "OperatorHair", "strands"),
        Model(101, "OperatorTeeth", "enamel"),
        Model(102, "OperatorWaterline", "lacrimal"),
        Model(103, "OperatorLeftEye", "cornea"),
        Model(104, "OperatorRightEye", "cornea"),
    ]
    rng = np.random.default_rng(907)
    atlas = Atlas()
    parts = nose_to_ear_deformation(rig)
    p, motion = parts["head"]
    m = rig.head
    faces = m.layout[m.triangles, 0]
    n = normals(p, faces)
    color, beard, crop, lip, ao = complexion(rig, p, n, faces)
    print("head bounds", p[p[:, 2] > -12.91].min(axis=0).round(2), p.max(axis=0).round(2))
    print("mean cavity", round(float(ao.mean()), 3), "lip vertices", int(lip.sum()))
    model = models[0]
    ids = atlas.store(motion)
    model.append(*indexed(p, m.tex, color, m.layout, m.triangles, ids, p[:, 2] > -19.1))
    # Short crop, beard, brows and mobile lashes all share the skin's
    # displacement field, including asymmetric cheek and lip movement.
    hair = models[1]
    hair_color = np.array([47., 37., 31.])*rng.uniform(.76, 1.36, (len(p), 1))
    shell = p+n*(.132*crop[:, None]-.029)
    hair.append(*indexed(shell, m.tex, hair_color, m.layout, m.triangles, ids, crop > .16))
    fuzz(hair, atlas, rng, p, n, faces, motion, beard, False)
    fuzz(hair, atlas, rng, p, n, faces, motion, crop, True)
    brows(rig, hair, atlas, rng, p, n, motion)
    eyelids(rig, hair, models[3], atlas, rng, p, n, motion)

    p, motion = parts["teeth"]
    m = rig.meshes["teeth"]
    enamel = np.isin(m.joints, [rig.joints.index("FACIAL_C_Teeth"+s) for s in ("Upper", "Lower")])
    tooth = np.bincount(m.ids, enamel*m.weights[:, 0])
    color = np.array([79., 39., 37.])+np.array([107., 130., 109.])*tooth[:, None]
    color *= (.27+.41*smooth(7.13, 10.11, p[:, 1]))[:, None]
    models[2].append(*indexed(p, m.tex, color, m.layout, m.triangles, atlas.store(motion)))
    eyes(rig, models)
    atlas.save()
    if textures:
        skin_maps(rig, beard)
        eye_map()
    return dict(meshes=[m.export() for m in models])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mesh-only", action="store_true", help="Reuse existing skin and iris textures")
    flags = parser.parse_args()
    output = build(not flags.mesh_only)
    document = json.dumps(output, separators=(",", ":"), allow_nan=False)
    (MODELS/"portrait.json").write_text(document+"\n", encoding="ascii")
