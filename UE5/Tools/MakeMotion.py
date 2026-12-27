"""Build SolarMotionData.h from the five cited CMU Vicon trials, Python 3.9+.

No imports outside the standard library. The game uses only this small baked
set of contact-space curves. No files are fetched without --fetch, and no
downloaded code is executed. See SourceArt/Motion.md for the source terms.
"""
import argparse
import hashlib
import math
from pathlib import Path
import tempfile
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "Source" / "Solarwerk" / "SolarMotionData.h"
COMMIT = "09a07f54f3bbb58797325f009282d0b2048a2871"
MIRROR = f"https://raw.githubusercontent.com/una-dinosauria/cmu-mocap/{COMMIT}/data"
TRIALS = {
    "143_39": "8f6f21c7d2767ac9ccdf0901a4868afbf7a9724d34bf59409f101ff51bc314fe",
    "81_07": "5e966204fdeaa6ddb2ade0fdcd2aafefb5d82962df7df161ee899a6ee0a1d056",
    "14_34": "bdde09bd3994ff198c3a0a5b4bf46238fc03bb8fd5dc6e9220a0b32ed23e5c60",
    "143_11": "a0a8c2c13a0870596abfb7410da3551a060e991f4ec51fe85a6c09009083ce33",
    "143_32": "e555e80b39c89537238516d8fb17128b72f82d0d600853ddadd22145c5d31641",
}
CM = 2.54 / 0.45
SIDES = ("Right", "Left")


def trial(cache, key, fetch):
    path = cache / f"{key}.bvh"
    if path.is_file():
        source = path.read_bytes()
    elif fetch:
        url = f"{MIRROR}/{int(key.split('_')[0]):03d}/{key}.bvh"
        with urllib.request.urlopen(url, timeout=30) as reply:
            source = reply.read(2_000_000)
    else:
        raise SystemExit(f"Missing {path}. Supply the exact file or use --fetch.")
    digest = hashlib.sha256(source).hexdigest()
    if digest != TRIALS[key]:
        raise SystemExit(f"Unexpected SHA-256 for {key}: {digest}. Cache left untouched.")
    if not path.is_file():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(source)
    return source.decode("ascii")


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def plus(a, b):
    return tuple(x+y for x, y in zip(a, b))


def scale(a, k):
    return tuple(x*k for x in a)


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def mix(a, b, t):
    return tuple(x+(y-x)*t for x, y in zip(a, b))


def rotation(angles):
    # The channel order is intrinsic Z, Y, X for this specific conversion.
    z, y, x = map(math.radians, angles)
    a, b, c = math.cos(x), math.cos(y), math.cos(z)
    d, e, f = math.sin(x), math.sin(y), math.sin(z)
    return ((b*c, d*e*c-a*f, a*e*c+d*f), (b*f, d*e*f+a*c, a*e*f-d*c), (-e, b*d, b*a))


def capture(text, first, last):
    """Forward kinematics, indexed by AMC frame. BVH frame 0 is an added T-pose."""
    hierarchy, motion = text.split("MOTION")
    nodes, stack = [], []
    channels = 3
    for line in hierarchy.splitlines():
        p = line.split()
        if not p:
            continue
        if p[0] in ("ROOT", "JOINT", "End"):
            stack.append(p[1])
        elif p[0] == "OFFSET":
            offset = scale(map(float, p[1:]), CM)
        elif p[0] == "CHANNELS":
            expected = ["Zrotation", "Yrotation", "Xrotation"]
            if len(stack) == 1:
                expected = ["Xposition", "Yposition", "Zposition"] + expected
            if p[2:] != expected or int(p[1]) != len(expected):
                raise ValueError(f"Unknown joint order {p}")
            nodes.append((stack[-1], stack[-2] if len(stack) > 1 else None, offset, channels))
            channels += 3
        elif p[0] == "}":
            stack.pop()
    lines = motion.strip().splitlines()
    if (stack or int(lines[0].split()[-1]) != len(lines)-2 or not (1 <= first < last < len(lines)-2)
            or abs(float(lines[1].split()[-1])-1/120) > 1.e-6):
        raise ValueError("Invalid trial header, frame range or timebase")
    result = {}
    for frame in range(first, last+1):
        keys = list(map(float, lines[2+frame].split()))
        if len(keys) != channels:
            raise ValueError(f"Incomplete frame {frame}")
        position, basis = {}, {}
        for name, parent, offset, i in nodes:
            if "Finger" in name or "Thumb" in name or "Index" in name:
                continue  # These channels were not captured.
            local = rotation(keys[i:i+3])
            if not parent:
                position[name] = scale(keys[:3], CM)
                basis[name] = local
            else:
                position[name] = plus(position[parent], tuple(dot(r, offset) for r in basis[parent]))
                basis[name] = tuple(tuple(dot(row, col) for col in zip(*local)) for row in basis[parent])
        result[frame] = position
    return result


def filtered(rows, loop=False):
    """A symmetric binomial filter removes marker jitter without delaying peaks."""
    count = len(rows)
    def row(j):
        return rows[j % count] if loop else rows[min(count-1, max(0, j))]
    return [tuple((a+4*b+6*c+4*d+e)/16 for a, b, c, d, e in zip(*(row(i+k) for k in range(-2, 3))))
            for i in range(count)]


def resample(frames, cuts, samples, feature, loop=False):
    """Align the foot/hand events, removing net translation and cycle drift."""
    result = []
    for a, b in zip(cuts, cuts[1:]):
        for i in range(samples):
            t = a + (b-a)*i/samples
            k = int(t)
            result.append(mix(feature(frames[k]), feature(frames[k+1]), t-k))
    result.append(feature(frames[cuts[-1]]))
    if loop:
        count = len(result)-1
        result = [sub(p, mix(result[0], result[-1], i/count)) for i, p in enumerate(result[:-1])]
        baseline = tuple(sum(col)/count for col in zip(*result))
        result = [sub(p, baseline) for p in result]
    return filtered(result, loop)


def center(frame, joint):
    return mix(frame["Left"+joint], frame["Right"+joint], .5)


def across(frame, joint):
    return sub(frame["Left"+joint], frame["Right"+joint])


def yaw_and_roll(delta):
    x, y, z = delta
    return math.atan2(-x, z), math.atan2(y, math.hypot(x, z))


def knees(p, side):
    thigh = sub(p[side+"Leg"], p[side+"UpLeg"])
    axis = sub(p[side+"Foot"], p[side+"UpLeg"])
    bend = sub(thigh, scale(axis, dot(axis, thigh)/dot(axis, axis)))
    return math.atan2(bend[2], -bend[0])


def body(p):
    # Actor walks backwards along +X. +Z points towards the actor's left.
    hip = center(p, "UpLeg")
    lean = sub(center(p, "Arm"), hip)
    return (*hip, *yaw_and_roll(across(p, "UpLeg")), lean[0], lean[2],
            *yaw_and_roll(across(p, "Arm")), *(knees(p, s) for s in SIDES))


def load(p):
    lean = sub(center(p, "Arm"), center(p, "UpLeg"))
    elbows = [sub(p[s+"ForeArm"], p[s+"Arm"]) for s in SIDES]
    return (lean[0], lean[2], *yaw_and_roll(across(p, "Arm")), *(e[0] for e in elbows))


def shoe(p, side):
    ankle = p[side+"Foot"]
    x, y, z = sub(p[side+"ToeBase"], ankle)
    return (*ankle, math.atan2(y, math.hypot(x, z)), math.atan2(z, -x))


def norm(value, low, high):
    return min(1., max(0., (value-low)/(high-low)))


def travel(rows, axis):
    """Keep plant and release exact, preserve asymmetric swing and toe angles."""
    result = []
    start, end = rows[0], rows[-1]
    previous = 0.
    for p in rows:
        t = max(previous, norm(p[axis], start[axis], end[axis]))
        previous = t
        residual = sub(p, mix(start, end, t))
        result.append((t, *residual[:axis], *residual[axis+1:]))
    return result


def ladder(p, side):
    hand, elbow = p[side+"Hand"], p[side+"ForeArm"]
    return (*hand, elbow[0]-hand[0], hand[1]-elbow[1])


def carry(p):
    # After picking up the box, the actor walks along +X. Subtract the head
    # position so the same motion is not applied twice to the held object.
    x, y, z = sub(center(p, "Hand"), p["Head"])
    return x, z, y, across(p, "Hand")[1], p["Head"][1]


def clip(key, a, b, args):
    print(f"CMU {key} | {a}-{b} at 120 Hz | {TRIALS[key]}")
    return capture(trial(args.cache, key, args.fetch), a, b)


def curves(args):
    reverse = clip("143_39", 251, 398, args)
    steps = (251, 287, 323, 360, 398)
    yield "Back", "143_39, hip XYZ, pelvis yaw/roll, lean XZ, chest yaw/roll, knee R/L", (
        resample(reverse, steps, 20, body, True))
    for k, (a, b) in enumerate(zip(steps, steps[1:])):
        path = resample(reverse, [a, b], 20, lambda p: shoe(p, SIDES[k % 2]))
        yield f"Boot{k}", f"143_39 {a}-{b}, travel, lift, side, pitch, yaw", travel(path, 0)
    pull = clip("81_07", 680, 1090, args)
    yield "Pull", "81_07, trunk XZ, chest yaw/roll, elbows R/L", (
        resample(pull, (680, 875, 1090), 20, load, True))

    climb = clip("14_34", 446, 678, args)
    yield "Ladder", "14_34, head XYZ relative to rising baseline", (
        resample(climb, (446, 558, 678), 20, lambda p: p["Head"], True))
    for side, a, b in (("Left", 455, 538), ("Right", 590, 664)):
        path = resample(climb, [a, b], 24, lambda p: ladder(p, side))
        yield "Reach"+side, f"14_34 {a}-{b}, rise, side, draw, elbow X/Y", travel(path, 1)

    pickup = clip("143_11", 211, 429, args)
    path = resample(pickup, [211, 257], 24,
                    lambda p: (p["LeftHand"][1], p["RightHand"][1], across(p, "Hand")[2]))
    approach = [tuple(norm(v, start, end) for v, start, end in zip(p, path[0], path[-1])) for p in path]
    yield "Pickup", "143_11, reach L/R, grip narrowing", approach
    lift = resample(pickup, [258, 311], 24, lambda p: (center(p, "Hand")[1], p["Head"][1]))
    yield "Raise", "143_11, two-hand lift, trunk rise", [
        tuple(norm(v, start, end) for v, start, end in zip(p, lift[0], lift[-1])) for p in lift]
    yield "Carry", "143_11, wrist offset XYZ, height difference, head rise", (
        resample(pickup, (364, 398, 429), 16, carry, True))

    forward = clip("143_32", 81, 221, args)
    yield "Walk", "143_32, head rise during unloaded walking", (
        resample(forward, (81, 116, 151, 186, 221), 16, lambda p: (p["Head"][1],), True))


def build(args):
    out = ["#pragma once", "", "// Generated by Tools/MakeMotion.py. See SourceArt/Motion.md.",
           "// CMU Graphics Lab Motion Capture Database, NSF EIA-0196217.",
           "// Distances in cm, rotations in radians, contact progress in [0,1].",
           "namespace solarmotion::data", "{"]
    for name, desc, samples in curves(args):
        out.extend([f"// {desc}", f"inline constexpr double {name}[][{len(samples[0])}] = {{"])
        for row in samples:
            if not all(math.isfinite(x) for x in row):
                raise ValueError(f"Non-finite motion sample {name}")
            out.append("    {"+",".join(f"{x:.6f}" if abs(x) > .0000005 else "0." for x in row)+"},")
        out.extend(["};", ""])
    out.append("}")
    return ("\n".join(out)+"\n").encode("ascii")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=Path(tempfile.gettempdir()) / "Solarwerk-CMU")
    parser.add_argument("--fetch", action="store_true", help="Download missing pinned BVH files only")
    parser.add_argument("--check", action="store_true", help="Compare the existing C++ data without writing it")
    args = parser.parse_args()
    output = build(args)
    if args.check:
        if HEADER.read_bytes().replace(b"\r\n", b"\n") != output:
            raise SystemExit("Motion curves differ from the checked-in header")
    else:
        HEADER.write_bytes(output)
    print(f"{HEADER.name} {len(output)} bytes | {hashlib.sha256(output).hexdigest()}")
