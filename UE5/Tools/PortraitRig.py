"""Offline authoring helper for this game's freight operator. Requires NumPy.

The local UE 5.9 MetaHuman archetype is an input to the build. It is never
copied into SourceArt. Read the relevant DNA 2.5 geometry, neutral transforms,
skin weights and expression controls using the field order described in
UE's RigLogicLib/Private/dna/DNA.h. This is a small, purpose-specific pose
baker. No RBF, solver, online identity processing or runtime rig is needed.
"""
from dataclasses import dataclass
import json
import os
from pathlib import Path
import struct
import numpy as np


def metahuman_folder():
    candidates = [
        os.environ.get("UE_ROOT"),
        Path.home() / "Epic Games/UE_5.9",
        Path(os.environ.get("ProgramFiles", "C:/Program Files")) / "Epic Games/UE_5.9",
    ]
    for path in filter(None, candidates):
        folder = Path(path) / "Engine/Plugins/MetaHuman"
        if (folder / "MetaHumanCoreTechLib/Content/ArchetypeDNA/SKM_Face.dna").is_file():
            return folder
    raise FileNotFoundError("Set UE_ROOT to the licensed local Unreal Engine 5.9 installation.")


class Reader:
    def __init__(self, path):
        self.data = path.read_bytes()
        if self.data[:7] != b"DNA\x00\x02\x00\x05":
            raise ValueError(f"{path} is not the expected version 2.5 MetaHuman face")
        self.at = 7
        self.layers = {}
        for _ in range(self.u32()):
            tag, version, start, size = struct.unpack_from(">4sIII", self.data, self.at)
            self.at += 16
            if start + size > len(self.data):
                raise ValueError("Invalid DNA layer")
            self.layers[tag.decode()] = (start, size)

    def goto(self, name):
        self.at = self.layers[name][0]

    def u32(self):
        value = struct.unpack_from(">I", self.data, self.at)[0]
        self.at += 4
        return value

    def u16(self):
        value = struct.unpack_from(">H", self.data, self.at)[0]
        self.at += 2
        return value

    def array(self, dtype=">u2"):
        count = self.u32()
        data = np.frombuffer(self.data, dtype=dtype, count=count, offset=self.at)
        self.at += data.nbytes
        return data

    def matrix(self, n=3, dtype=">f4"):
        return np.stack([self.array(dtype) for _ in range(n)], axis=-1)

    def strings(self):
        return [self.array("u1").tobytes().decode() for _ in range(self.u32())]


@dataclass
class Surface:
    points: np.ndarray
    tex: np.ndarray
    layout: np.ndarray
    triangles: np.ndarray
    ids: np.ndarray
    joints: np.ndarray
    weights: np.ndarray

    def deform(self, relative):
        # Linear blend skinning, using the exact influence list at each vertex.
        transforms = relative[self.joints]
        moved = np.einsum("ijk,ik->ij", transforms[:, :3, :3], self.points[self.ids])
        moved += transforms[:, :3, 3]
        out = np.zeros_like(self.points)
        np.add.at(out, self.ids, moved * self.weights)
        return out

    @classmethod
    def read(cls, stream):
        points = stream.matrix().astype(float)
        uv = stream.matrix(2)
        uv[:, 1] = 1. - uv[:, 1]
        stream.matrix()   # We recalculate the normals after the custom sculpt.
        layout = stream.matrix(3, ">u4").astype(int)
        triangles = []
        for _ in range(stream.u32()):
            poly = stream.array(">u4")
            if len(poly) not in (3, 4):
                raise ValueError("Unexpected face topology")
            triangles.append((poly[0], poly[1], poly[2]))
            if len(poly) == 4:
                triangles.append((poly[0], poly[2], poly[3]))
        stream.u16()
        weights, joints, count = [], [], []
        for _ in range(stream.u32()):
            weights.append(stream.array(">f4"))
            joints.append(stream.array())
            count.append(len(joints[-1]))
        ids = np.repeat(np.arange(len(points)), count)
        weights = np.concatenate(weights).astype(float)
        weights /= np.bincount(ids, weights)[ids]
        return cls(points, uv, layout, np.asarray(triangles, dtype=int), ids,
                   np.concatenate(joints), weights[:, None])


def rotate_xyz(euler):
    x, y, z = np.deg2rad(euler.T)
    cx, cy, cz = np.cos([x, y, z])
    sx, sy, sz = np.sin([x, y, z])
    return np.stack((
        cy*cz, cz*sy*sx-cx*sz, cz*sy*cx+sx*sz,
        cy*sz, sz*sy*sx+cx*cz, sz*sy*cx-cz*sx,
        -sy, cy*sx, cy*cx
    ), axis=1).reshape(-1, 3, 3)


class Rig:
    def __init__(self):
        folder = metahuman_folder()
        path = folder / "MetaHumanCoreTechLib/Content/ArchetypeDNA/SKM_Face.dna"
        landmarks = folder / "MetaHumanCharacter/Content/Face/IdentityTemplate/face_landmarks.json"
        self.landmarks = json.loads(landmarks.read_text(encoding="utf-8-sig"))
        stream = Reader(path)
        stream.goto("defn")
        for _ in range(4):   # Skip LOD tables, these close-ups use the top LOD.
            stream.array()
            for _ in range(stream.u32()):
                stream.array()
        _, raw, self.joints, _, _, names = [stream.strings() for _ in range(6)]
        self.channels = {ctrl.split(".")[-1]: i for i, ctrl in enumerate(raw)}
        stream.array()
        stream.array()
        self.parents = stream.array()
        self.translation = stream.matrix().astype(float)
        self.rotation = rotate_xyz(stream.matrix().astype(float))
        if (len(raw), len(self.joints), names[0]) != (263, 870, "head_lod0_mesh"):
            raise ValueError("Unexpected archetype, check your engine installation")
        self.meshes = {}
        stream.goto("geom")
        for i in range(stream.u32()):
            size = stream.u32()
            end = stream.at + size
            if names[i] in ("head_lod0_mesh", "teeth_lod0_mesh", "eyeEdge_lod0_mesh",
                            "eyeLeft_lod0_mesh", "eyeRight_lod0_mesh"):
                self.meshes[names[i].split("_")[0]] = Surface.read(stream)
            stream.at = end
        self.head = self.meshes["head"]
        if len(self.head.points) != 24049:
            raise ValueError("Unsupported head topology")
        stream.goto("bhvr")
        stream.u16()   # GUI sliders are not needed for authored raw channels.
        for fmt in [">u2"] * 2 + [">f4"] * 4:
            stream.array(fmt)
        self.psd = stream.array(), stream.array(), stream.array(">f4")
        self.rows, self.cols = stream.u16(), stream.u16()
        self.groups = []
        for _ in range(stream.u32()):
            stream.array()
            channels, slots, basis = stream.array(), stream.array(), stream.array(">f4")
            stream.array()
            if len(channels):
                self.groups.append((channels, slots, basis.reshape(len(slots), len(channels))))
        self.rest = self.transforms()
        self.inverse = np.linalg.inv(self.rest)
        self.pivots = np.asarray([
            self.rest[self.joints.index("FACIAL_" + side + "_Eye"), :3, 3]
            for side in "LR"
        ])
        if np.max(np.abs(self.head.deform(self.rest @ self.inverse) - self.head.points)) > 1e-6:
            raise ValueError("Neutral pose validation failed")

    def transforms(self, **face):
        rows, cols, coeff = self.psd
        values = np.zeros(max(int(cols.max()) + 1, self.cols))
        for name, strength in face.items():
            controls = [name] if name in self.channels else [name + side for side in "LR"]
            for control in controls:
                values[self.channels[control]] = strength
        values[rows] = 1.
        np.multiply.at(values, rows, values[cols] * coeff)
        values[rows] = np.clip(values[rows], 0., 1.)
        delta = np.zeros(self.rows)
        for channels, targets, block in self.groups:
            delta[targets] = np.einsum("ij,j->i", block, values[channels])
        delta = delta.reshape(-1, 9)
        result = np.zeros((len(self.joints), 4, 4))
        result[:, 3, 3] = 1.
        result[:, :3, 3] = self.translation + delta[:, :3]
        result[:, :3, :3] = (self.rotation @ rotate_xyz(delta[:, 3:6])) * (1. + delta[:, None, 6:])
        for i in range(1, len(result)):
            if self.parents[i] >= i:
                raise ValueError("Unexpected joint order")
            result[i] = result[self.parents[i]] @ result[i]
        return result

    def pose(self, **face):
        return self.transforms(**face) @ self.inverse

    def curve(self, label):
        values = self.landmarks[label]
        if values.get("mesh", "head_lod0_mesh") != "head_lod0_mesh":
            raise ValueError(label)
        return np.asarray(values["vIDs"])
