import * as THREE from 'three';
import { brushedMetal } from './brushed-metal.js';
import { hookBase } from './roof-hooks.js';
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js';
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js';
import { PITCH_GAP, mountingHoles, hardware, wallLayout, wallAnchors, wallBraces, fastenerSet } from './hardware.js';

// Visual reconstructions for the game. Dimensions and limitations in research/mounts.md.
// All angles in the game are measured from horizontal, including balcony modules.
const shop = 'https://miniminipower.com/products/';
const ballast = {
  name: 'KSENG Flachdach-Ballast 20°',
  url: shop + 'kseng-flachdach-ballast-montagesystem-20-fur-pv-module?variant=53638504087899',
  sku: '55102', angle: 20, angles: [20], portrait: false
};
export const MOUNTS = {
  fence: {
    name: 'RENEPV · Bandbefestigung',
    url: shop + 'flexible-solarmodule-renepv-450w-2x225w-n-topcon-fuer-balkonkraftwerk?variant=53621135376731',
    sku: '35100', model: 'RFMM10NH6-250', angle: 90, angles: [90], portrait: false
  },
  balcony: {
    name: 'KSENG Balkon-Set 0°–30°',
    url: shop + 'kseng-balkonkraftwerk-montageset-0-30-verstellbar?variant=53638485508443',
    sku: '55103', angle: 70, angles: [60, 65, 70, 75, 90], portrait: false
  },
  flat: ballast,
  pitch: {
    name: 'KSENG Ziegeldach R059',
    url: shop + 'kseng-ziegeldach-montagesystem-fur-pv-module?variant=53638507528539',
    sku: '55100', angle: 30, angles: [20, 25, 30, 35, 40, 45], portrait: true
  },
  garden: { ...ballast, name: 'KSENG Ballastsystem 20°' },
  wall: {
    name: 'LEVER LV-B094', url: null, model: 'LV-B094',
    sku: 'LV-B094', angle: 70, angles: [60, 65, 70, 75], portrait: false
  }
};

const surfaces = {
  alloy: [0xc5cdd4, 0.72, 0.39],
  steel: [0x9ca9b4, 0.78, 0.35],
  bright: [0xe3e9ee, 0.70, 0.30],
  dark: [0x282f38, 0.02, 0.70],
  stone: [0x525255, 0, 0.95],
  red: [0xbc392a, 0, 0.58],
  coated: [0x30343a, 0.09, 0.48],
  graphite: [0x191d21, 0.22, 0.51],
};
const X = new THREE.Vector3(1, 0, 0);
const Y = new THREE.Vector3(0, 1, 0);
const Z = new THREE.Vector3(0, 0, 1);
const back = new THREE.Vector3(0, 0, -1);
const sides = [-1, 1];

// One small, repeatable aggregate map for every block, including offline scenes.
let concrete;
function aggregate() {
  if (concrete) return concrete;
  const size = 256, data = new Uint8Array(size * size * 4);
  let seed = 55102;
  const random = () => (seed = Math.imul(seed, 1664525) + 1013904223 >>> 0) / 4294967296;
  for (let i = 0; i < data.length; i += 4) {
    const grain = 149 + 62 * random() + 41 * random();
    const chip = random();
    const value = chip < .032 ? grain * .46 : chip > .962 ? 255 : grain;
    data[i] = data[i + 1] = data[i + 2] = value;
    data[i + 3] = 255;
  }
  concrete = new THREE.DataTexture(data, size, size);
  concrete.wrapS = concrete.wrapT = THREE.RepeatWrapping;
  concrete.generateMipmaps = true;
  concrete.minFilter = THREE.LinearMipmapLinearFilter;
  concrete.magFilter = THREE.LinearFilter;
  concrete.needsUpdate = true;
  return concrete;
}

// Bake static pieces together by finish. Each group remains standalone for glTF export.
function fabrication() {
  const batches = new Map();
  let frame = new THREE.Matrix4();

  function local(x, y, z, angle, draw, axis = X) {
    const outer = frame;
    frame = new THREE.Matrix4().makeRotationAxis(axis, angle).setPosition(x, y, z).premultiply(outer);
    draw();
    frame = outer;
  }
  function part(finish, geometry, x, y, z, angle = 0) {
    if (!batches.has(finish)) batches.set(finish, []);
    if (angle) geometry.rotateX(angle);
    geometry.translate(x, y, z).applyMatrix4(frame);
    batches.get(finish).push(geometry.index ? geometry.toNonIndexed() : geometry);
  }
  function box(finish, x, y, z, w, h, d, angle = 0, fillet = 0) {
    const geo = fillet ? new RoundedBoxGeometry(w, h, d, 1, fillet) : new THREE.BoxGeometry(w, h, d);
    part(finish, geo, x, y, z, angle);
  }
  // Strip between two points in the YZ section, with the broad face across X.
  function strip(finish, x, width, thickness, [y, z], [y2, z2]) {
    box(finish, x, (y + y2) / 2, (z + z2) / 2, width, thickness,
      Math.hypot(y2 - y, z2 - z), Math.atan2(y - y2, z2 - z));
  }
  function bolt(x, y, z, axis = Y, scale = 1, coated = false) {
    const orientation = new THREE.Quaternion().setFromUnitVectors(Y, axis);
    const disk = (finish, r, h, offset, n) => {
      const shape = new THREE.CylinderGeometry(r, r, h, n).translate(0, offset, 0);
      part(finish, shape.scale(scale, scale, scale).applyQuaternion(orientation), x, y, z);
    };
    disk(coated ? 'graphite' : 'steel', 0.0105, 0.002, 0.001, 12);
    disk(coated ? 'coated' : 'bright', 0.0079, 0.006, 0.005, 6);
    disk(coated ? 'graphite' : 'dark', 0.003, 0.0004, 0.008, 6);
  }
  // The R059 section is an approximation of the hollow profile in manual §3.3.
  // Keep the 40 mm contact envelope and the two open channels for the jaws.
  function roofRail(length, ends) {
    const contour = points => points.map(([u, v]) => new THREE.Vector2(u / 1000, v / 1000));
    const shell = new THREE.Shape(contour([
      [-20, 20], [-5, 20], [-5, 18], [-8, 18], [-8, 10], [-5, 10], [-5, 5],
      [5, 5], [5, 10], [8, 10], [8, 18], [5, 18], [5, 20], [20, 20], [20, -20],
      [7, -20], [7, -18], [9, -18], [9, -7], [-9, -7], [-9, -18], [-7, -18], [-7, -20], [-20, -20],
    ]));
    for (const side of sides) {
      const voids = [[18, 18], [10, 18], [10, 8], [7, 8], [7, 3], [1, 3], [1, -5], [11, -5], [11, -18], [18, -18]];
      shell.holes.push(new THREE.Path(contour(voids.map(([u, v]) => [side * u, v]))));
      if (side < 0 ? ends.left : ends.right) continue;
      const x = side * length / 2;
      box('dark', x + side * .0022, 0, 0, .0044, .041, .041, 0, .0014);
      box('steel', x + side * .00455, 0, 0, .0003, .031, .031);
      box('dark', x + side * .00485, 0, 0, .0003, .029, .029);
    }
    const profile = new THREE.ExtrudeGeometry(shell, { depth: length, bevelEnabled: false });
    part('alloy', profile.rotateY(Math.PI / 2), -length / 2, 0, 0);
    box('steel', 0, .0051, 0, length, .0002, .0099);
    for (const d of sides) box('bright', 0, .0182, d * .0201, length, .0028, .0002);
  }
  function rail(x, y, z, length, angle = 0, caps = false) {
    local(x, y, z, angle, () => {
      if (caps) return roofRail(length, caps);
      box('steel', 0, 0, 0, length, 0.012, 0.039);
      for (const side of sides) {
        box('alloy', 0, 0, side * 0.015, length, 0.039, 0.010);
        for (const face of sides) {
          box('bright', 0, face * 0.018, side * 0.0125, length, 0.004, 0.015);
        }
      }
    });
  }
  function finish(group) {
    for (const [kind, pieces] of batches) {
      const [color, metalness, roughness] = surfaces[kind];
      const mat = new THREE.MeshStandardMaterial({ color, metalness, roughness });
      if (kind === 'alloy' || kind === 'steel') brushedMetal(mat);
      if (kind === 'stone') {
        mat.map = mat.bumpMap = aggregate();
        mat.bumpScale = .00055;
      }
      mat.name = group.name + '_' + kind;
      const mesh = new THREE.Mesh(mergeGeometries(pieces), mat);
      mesh.name = group.name + '_' + kind;
      mesh.castShadow = mesh.receiveShadow = true;
      group.add(mesh);
    }
  }
  return { local, part, box, strip, bolt, rail, finish };
}

// The same operations produce the targets and the geometry. Only the displayed
// pieces allocate meshes. Coordinates include the roof pitch, never the slot yaw.
function rackAssembly(site, w, h, angle, t, options, parts) {
  const pitch = site === 'pitch', { only, progress } = options;
  const counts = {}, points = [];
  function add(kind, label, x, y, z, draw, detail = {}) {
    const index = counts[kind] ?? 0;
    counts[kind] = index + 1;
    if (!parts) {
      const p = new THREE.Vector3(x, y, z);
      if (pitch) p.applyAxisAngle(X, angle);
      if (pitch && detail.seats) {
        detail.seats = detail.seats.map(v => new THREE.Vector3(...v).applyAxisAngle(X, angle).toArray());
      }
      points.push({ kind, index, label, x: p.x, y: p.y, z: p.z, ...detail });
      return;
    }
    if (only) {
      if (only.kind !== kind || only.index !== index) return;
    } else if (progress && index >= (progress[kind] ?? 0)) return;
    if (index < (options.skipProgress?.[kind] ?? 0)) return;
    if (pitch && options.hookStage) {
      if ((kind === 'hooks') !== (options.hookStage === 'hooks')) return;
      if (kind === 'hooks' && index < options.skipHooks) return;
    }
    if (pitch && kind === 'hooks') points.push(new THREE.Vector3(x, 0, z).applyAxisAngle(X, angle).toArray());
    if (pitch) parts.local(0, 0, 0, angle, () => draw(parts));
    else draw(parts);
  }
  const centerY = (pitch ? tileFrame : ballastFrame)(add, w, h, angle, t, options);
  return { centerY, points };
}

const staged = site => ['pitch', 'flat', 'garden', 'park'].includes(site);

/** Ordered placement targets in metres from the rack origin. Index is zero-based
 * within each kind. End caps belong to the rail, module screws belong to hardware().
 */
export function mountPoints(site, w, h, angle = MOUNTS[site]?.angle, thickness = .030, options = {}) {
  if (!staged(site)) return [];
  angle ??= MOUNTS[site === 'park' ? 'garden' : site].angle;
  return rackAssembly(site, w, h, THREE.MathUtils.degToRad(angle), thickness, options).points;
}

// Rounded steel seat with the module hole left open for the separate frame bolt.
function ballastSeat({ part }, offset, length) {
  const plate = new THREE.Shape();
  const a = offset - length / 2, b = offset + length / 2;
  plate.moveTo(-.0355, a).lineTo(.0355, a).quadraticCurveTo(.0395, a, .0395, a + .004)
    .lineTo(.0395, b - .004).quadraticCurveTo(.0395, b, .0355, b)
    .lineTo(-.0355, b).quadraticCurveTo(-.0395, b, -.0395, b - .004)
    .lineTo(-.0395, a + .004).quadraticCurveTo(-.0395, a, -.0355, a);
  const slot = new THREE.Path();
  slot.absarc(0, -.003, .0045, Math.PI, 2 * Math.PI, false);
  slot.absarc(0, .003, .0045, 0, Math.PI, false);
  slot.closePath();
  plate.holes.push(slot);
  const shape = new THREE.ExtrudeGeometry(plate, { depth: .005, bevelEnabled: false, curveSegments: 4 });
  part('bright', shape, 0, 0, 0, Math.PI / 2);
}

function ballastFrame(add, w, h, angle, t, options) {
  const c = Math.cos(angle), s = Math.sin(angle);
  // KSENG drawing 002. At 1134 × 30 mm the extreme heights are 50 and 466 mm.
  const cy = 0.05 + (h * s + t * c) / 2;
  const contact = z => [cy - z * s - t / 2 * c, z * c - t / 2 * s];
  const holes = mountingHoles(w, h, options.model);
  const front = contact(holes.y), rear = contact(-holes.y);
  const toeZ = front[1] - 0.058, heelZ = rear[1] + 0.083;
  const mid = (heelZ + toeZ) / 2;
  for (const side of sides) {
    const x = side * holes.x;
    const label = side < 0 ? 'Ständer links' : 'Ständer rechts';
    add('stands', label, x, .020, mid, parts => {
      const { local, box, bolt, strip } = parts;
      box('alloy', x, 0.011, mid, 0.081, 0.006, toeZ - heelZ);
      for (const end of sides) {
        const z = end > 0 ? toeZ : heelZ;
        box('dark', x, .004, z - end * .098, .09, .008, .202, 0, .002);
      }
      box('steel', x, .017, mid, .074, .006, .2);
      box('dark', x, .0201, mid, .009, .0004, .157);
      for (const d of sides) bolt(x, .0205, mid + d * .025);
      const toeContact = [front[0] + .027 * s - .0025 * c, front[1] - .027 * c - .0025 * s];
      strip('alloy', x, .079, .005, [.011, toeZ], toeContact);
      local(x, front[0], front[1], angle, () => ballastSeat(parts, -.009, .052));

      // Inclined rear blade with overlapping four-bolt heel plate and side pivot.
      const tipY = rear[0] - .024 * s - .0035 * c;
      const tipZ = rear[1] + .024 * c - .0035 * s;
      const length = Math.hypot(tipY - .012, heelZ - tipZ);
      const lean = Math.atan2(tipZ - heelZ, tipY - .012);
      local(x, .012, heelZ, lean, () => {
        box('alloy', 0, length / 2, 0, .079, length, .006, 0, .001);
        box('steel', 0, .048, -.0055, .079, .091, .005, 0, .0015);
        for (const d of sides) {
          for (const y of [.033, .075]) bolt(d * .021, y, -.008, back);
          box('steel', d * .038, .023, .018, .004, .044, .034, 0, .0013);
        }
        bolt(.040, .019, .021, X);
      });
      local(x, rear[0], rear[1], angle, () => ballastSeat(parts, .008, .049));
    }, { side, seats: [[x, 0, heelZ + .098], [x, 0, toeZ - .098]] });
  }

  // Illustrative blocks sit flush on the two feet, clear of the central bolts.
  // Their count and appearance say nothing about the ballast required on site.
  for (const side of sides) for (const end of sides) {
    const x = side * holes.x;
    const z = end > 0 ? toeZ - .197 : heelZ + .197;
    const label = 'Ballaststein ' + (side < 0 ? 'links ' : 'rechts ') + (end < 0 ? 'hinten' : 'vorn');
    add('stones', label, x, .088, z, ({ part }) => {
      const stone = new RoundedBoxGeometry(.230, .074, .282, 1, .0045);
      const { position, normal, uv } = stone.attributes;
      for (let i = 0; i < position.count; i++) {
        const u = Math.abs(normal.getX(i)) > .7 ? position.getZ(i) : position.getX(i);
        const v = Math.abs(normal.getY(i)) > .7 ? position.getZ(i) : position.getY(i);
        uv.setXY(i, (u + x) * 4, (v + z) * 4);
      }
      part('stone', stone, x, .051, z);
    }, { side, end });
  }
  return cy;
}

const railTop = .133;

// RH-0067. The flange sits on the exposed timber. Only the upright passes
// through the shaped edge of the reinstated tile. The rail seat stays at 93 mm.
function tileHook({ box, bolt, part }, x, z) {
  const top = hookBase + .006;
  box('steel', x, hookBase + .003, z - .077, .142, .006, .065);
  for (const d of sides) {
    bolt(x + d * .048, top, z - .079, Y, .9);
    box('dark', x + d * .026, top + .0002, z - .091, .011, .0004, .019);
  }
  const bend = new THREE.Shape();
  bend.moveTo(-.058, top).lineTo(-.058, .064).quadraticCurveTo(-.058, .070, -.052, .070)
    .lineTo(.047, .070).quadraticCurveTo(.050, .070, .050, .073)
    .lineTo(.050, .078).quadraticCurveTo(.050, .081, .047, .081)
    .lineTo(-.025, .081).lineTo(-.025, .087).lineTo(.050, .087)
    .quadraticCurveTo(.056, .087, .056, .081).lineTo(.056, .070)
    .quadraticCurveTo(.056, .064, .050, .064).lineTo(-.049, .064)
    .quadraticCurveTo(-.052, .064, -.052, .061).lineTo(-.052, top).closePath();
  const strap = new THREE.ExtrudeGeometry(bend, { depth: .034, bevelEnabled: false, curveSegments: 4 });
  part('bright', strap.rotateY(-Math.PI / 2), x + .017, 0, z);
  bolt(x, .075, z + .056, Z, .78);
  // Fixed jaw below the rail. The moving jaw arrives in the joints phase.
  box('alloy', x, .090, z + .011, .047, .006, .072, 0, .001);
  part('dark', new THREE.CylinderGeometry(.0041, .0041, .0003, 10), x, .093, z + .037);
  box('steel', x, .099, z - .023, .047, .012, .006);
  box('steel', x, .095, z, .043, .004, .008);
}

function adapter({ box, part, strip, bolt }, x, z, looseHead) {
  box('alloy', x, .107, z + .022, .043, .021, .004);
  strip('steel', x, .038, .003, [.094, z + .043], [.103, z + .052]);
  strip('bright', x, .038, .003, [.103, z + .052], [.110, z + .045]);
  box('bright', x, .110, z + .033, .038, .004, .026);
  for (const d of sides) box('steel', x + d * .014, .104, z + .026, .003, .010, .006);
  part('steel', new THREE.CylinderGeometry(.004, .004, .034, 10), x, .095, z + .037);
  part('steel', new THREE.CylinderGeometry(.009, .009, .006, 6), x, .081, z + .037);
  if (!looseHead) bolt(x, .112, z + .037);
}

function splicePlate({ box, bolt }, x, z) {
  // A pair of fishplates grips the two profiles at the butt joint (§3.5).
  for (const d of sides) {
    box('steel', x, railTop - .020, z + d * .022, .153, .033, .004, 0, .001);
    for (const dx of [-.059, -.026, .026, .059])
      bolt(x + dx, railTop - .020, z + d * .024, d < 0 ? back : Z, .72);
  }
}

// Game cable path, separate from the KSENG hardware. The pair starts at the
// two model plugs and exits together at the lower edge for the outside conduit.
function leadPair({ box, part }, h, t, origin, saddle) {
  const lower = origin + h / 4, below = railTop - .052;
  const start = railTop + t / 2 - .032, exit = railTop + t / 2 - .060;
  const clip = lower + .034;
  for (const side of sides) {
    const x = .05 + side * .0075, run = saddle + side * .0075;
    const points = [
      [x, start, origin + .20], [x, start - .007, origin + .23],
      [run + .013, below + .009, lower - .115], [run, below, lower - .046],
      [run, below, clip], [run + .018, below, lower + .14],
      [x + .023, below - .005, origin + h / 2 - .13], [x, exit, origin + h / 2],
    ].map(v => new THREE.Vector3(...v));
    const path = new THREE.CatmullRomCurve3(points);
    part(side > 0 ? 'red' : 'dark', new THREE.TubeGeometry(path, 32, .0038, 7), 0, 0, 0);
    part('dark', new THREE.CylinderGeometry(.006, .006, .026, 10), x, start - .003, origin + .212, Math.PI / 2 + .22);
    part(side > 0 ? 'red' : 'alloy', new THREE.CylinderGeometry(.0063, .0063, .003, 10), x, start - .004, origin + .218, Math.PI / 2 + .22);
  }
  part('dark', new THREE.CylinderGeometry(.012, .012, .026, 12), .05, exit, origin + h / 2 - .013, Math.PI / 2);
  // U-shaped saddle under the lower rail, suspended from its bottom groove.
  box('steel', saddle, .095, lower, .026, .008, .012);
  box('steel', saddle, .0965, lower, .026, .003, .017);
  box('bright', saddle, .090, lower + .017, .024, .003, .046);
  for (const side of sides) box('steel', saddle + side * .013, .082, clip, .003, .019, .012);
  box('bright', saddle, .074, clip, .029, .003, .012);
}

function tileFrame(add, w, h, angle, t, options) {
  const cy = (railTop + t / 2) / Math.cos(angle);
  const { rowIndex: index, rowCount: count } = options;
  const continuous = Number.isInteger(count) && count > 1 && Number.isInteger(index)
    && index >= 0 && index < count;
  // Drawing 001 uses two rail lengths and four hooks per rail for four modules.
  // Build each half under its own panel so either neighbour can be placed first.
  const splice = options.right && (options.spliceRight ?? (!continuous || index % 2 === 1));
  const step = continuous ? Math.min(1.400 - w - PITCH_GAP, .732 / (count - 1)) : 0;
  const hooks = continuous ? [(index - (count - 1) / 2) * step] : sides.map(side => side * w * .31);
  const left = options.left ? PITCH_GAP / 2 : .040;
  const right = options.right ? PITCH_GAP / 2 : .040;
  const center = (right - left) / 2;
  const origin = -cy * Math.sin(angle), railZ = row => origin - row * h / 4;
  const rows = [1, -1], rowName = row => row > 0 ? 'oben' : 'unten';
  const positionName = (row, x) => rowName(row) + (continuous ? '' : x < 0 ? ' links' : ' rechts');
  for (const row of rows) for (const x of hooks) {
    const z = railZ(row);
    add('hooks', 'Dachhaken ' + positionName(row, x), x, .093, z,
      parts => tileHook(parts, x, z), { row });
  }
  for (const row of rows) {
    const z = railZ(row);
    add('rails', 'Profilschiene ' + rowName(row), center, railTop - .015, z,
      parts => parts.rail(center, railTop - .020, z, w + left + right, 0, options),
      { row, seats: hooks.map(x => [x, .093, z + .014]) });
  }
  for (const row of rows) for (const x of hooks) {
    const z = railZ(row);
    add('joints', 'Schienenadapter ' + positionName(row, x), x, .120, z + .037,
      parts => adapter(parts, x, z, options.only && options.looseHead), { row, splice: false });
  }
  const joints = [];
  if (options.spliceLeft) joints.push(-w / 2 - left);
  if (splice) joints.push(w / 2 + right);
  for (const joint of joints) for (const row of rows) {
    const z = railZ(row);
    add('joints', 'Schienenverbinder ' + rowName(row), joint, railTop - .020, z + .024,
      parts => splicePlate(parts, joint, z), { row, splice: true });
  }
  // Keep the jacket and saddle clear of the lower hook's return and jaw.
  // Only the run beneath the rail moves. Both connectors remain fixed.
  const guard = hooks.find(x => Math.abs(x - .05) < .058);
  const saddle = guard == null ? .05 : guard > .05 ? -.016 : .116;
  add('leads', 'Leitungspaar mit Clip', saddle, .0915, railZ(-1) + .034,
    parts => leadPair(parts, h, t, origin, saddle));
  return cy;
}

// The return of the hook wraps a round handrail. Slots are actual openings.
function balconyHook(parts, locked) {
  const { part, box, bolt } = parts;
  const arch = (finish, radius, gauge) => {
    const path = new THREE.Shape();
    path.absarc(0, 0, radius, 0, Math.PI, false);
    path.absarc(0, 0, radius - gauge, Math.PI, 0, true);
    path.closePath();
    const section = new THREE.ExtrudeGeometry(path, { depth: 0.038, bevelEnabled: false, curveSegments: 18 });
    part(finish, section.rotateY(-Math.PI / 2), 0.019, 0, 0);
  };
  arch('dark', 0.025, 0.002);
  arch('bright', 0.027, 0.002);
  const leg = (z, length, slots) => {
    const shape = new THREE.Shape();
    shape.moveTo(-0.019, 0).lineTo(0.019, 0).lineTo(0.019, -length)
      .lineTo(-0.019, -length).closePath();
    for (const y of slots) {
      const hole = new THREE.Path();
      hole.absarc(0, -y - 0.007, 0.004, Math.PI, 2 * Math.PI, false);
      hole.absarc(0, -y + 0.007, 0.004, 0, Math.PI, false);
      hole.closePath();
      shape.holes.push(hole);
    }
    const plate = new THREE.ExtrudeGeometry(shape, { depth: 0.002, bevelEnabled: false, curveSegments: 5 });
    part('alloy', plate, 0, 0, z - 0.001);
  };
  leg(-0.026, 0.055, [0.037]);
  leg(0.026, 0.182, [0.037, 0.094, 0.129, 0.164]);
  for (const d of sides) {
    for (const y of [0.094, 0.129, 0.164]) box('steel', d * 0.016, -y, 0.023, 0.003, 0.021, 0.004);
  }
  if (!locked) return;
  part('steel', new THREE.CylinderGeometry(0.003, 0.003, 0.075, 10), 0, -0.037, 0, Math.PI / 2);
  bolt(0, -0.037, -0.027, back, 0.81);
  bolt(0, -0.037, 0.027, Z, 0.81);
}

function balconyFrame(parts, group, w, h, angle, t, options) {
  const { local, box, rail, bolt } = parts;
  if (options.model === 'flex') {
    // The laminate is strapped directly against the balustrade. Its
    // reference line is independent of the height of the rigid modules.
    const railZ = -0.027 - t / 2;
    Object.assign(group.userData, { centerY: .63, railY: 1.261, railZ, barsZ: railZ - .023 });
    return;
  }
  const s = Math.sin(angle), c = Math.cos(angle);
  const straight = Math.abs(c) < 0.0001;
  const pivotY = h + 0.127;
  const pivotZ = -(h / 2 + 0.075) * c - (0.027 + t / 2) * s;
  const cy = pivotY - (h / 2 + 0.075) * s + (0.027 + t / 2) * c;
  const barsZ = pivotZ - 0.023;
  const holes = mountingHoles(w, h, options.model);
  Object.assign(group.userData, { centerY: cy, railY: pivotY, railZ: pivotZ, barsZ });
  // KSENG 55103, pp. 5–8 and 10–14. The short rails stay on the
  // balustrade. Only the J hooks and (for inclined panels) arms travel.
  const stage = options.balconyStage;
  const bench = stage === 'hooks', carried = stage === 'carry', rails = stage === 'rails';
  group.userData.balconyStage = stage || 'installed';
  for (const side of sides) {
    const holeX = side * holes.x;
    const loose = bench && !(options.hookMask & (side < 0 ? 1 : 2));
    if (!rails) local(holeX, pivotY, pivotZ - (loose ? .052 : 0), angle - Math.PI / 2,
      () => balconyHook(parts, !bench && !carried));
    if (bench) continue;

    // The vertical version uses side clamps on short rails and has no telescopic arms.
    // On the inclined version the arm folds alongside the frame screw (manual p. 13).
    const x = holeX + side * 0.034;
    const postX = straight ? side * (w / 2 - 0.095) : x;
    const y = pivotY - 0.919;
    const z = barsZ + 0.03;
    if (!carried) rail(postX, y, z, 0.300, Math.PI / 2);
    if (!carried) for (const u of sides) {
      const xm = postX + u * 0.063;
      box('steel', xm, y, barsZ - 0.0125, 0.08, 0.028, 0.005);
      for (const v of sides) {
        bolt(xm + v * 0.026, y, barsZ - 0.015, back);
        box('bright', xm + v * 0.026, y, barsZ, 0.006, 0.006, 0.026);
      }
    }
    if (straight) continue;

    const startZ = z + 0.048;
    const endY = cy - holes.y * s - (t / 2 + 0.024) * c;
    const endZ = holes.y * c - (t / 2 + 0.024) * s;
    const length = Math.hypot(endY - y, endZ - startZ);
    if (!carried) box('alloy', x, y, z + 0.023, 0.09, 0.039, 0.006);
    if (!carried) for (const d of sides) {
      bolt(x + d * 0.033, y, z + 0.026, Z);
      box('steel', x + d * 0.019, y, startZ - 0.006, 0.004, 0.038, 0.04);
    }
    if (rails) continue;
    if (!carried && stage !== 'base') bolt(x + side * 0.021, y, startZ, side < 0 ? X.clone().negate() : X);
    local(x, y, startZ, Math.atan2(y - endY, endZ - startZ), () => {
      box('alloy', 0, 0, length * 0.28, 0.033, 0.033, length * 0.56, 0, 0.0018);
      box('bright', 0, 0, length * 0.777, 0.026, 0.026, length * 0.446, 0, 0.0015);
      box('steel', 0, 0, length * 0.56, 0.035, 0.035, 0.009);
      for (const p of [0.18, 0.365]) box('steel', 0, 0.0166, length * p, 0.008, 0.0004, 0.113 * length);
      bolt(0, 0.0165, length * 0.49);
    });
    local(x, endY, endZ, angle - Math.PI / 2, () => {
      box('alloy', -side * 0.014, 0, 0.021, 0.068, 0.036, 0.006);
      for (const d of sides) box('steel', d * 0.015, 0, 0.003, 0.004, 0.034, 0.036);
      bolt(0.017, 0, 0, X);
    });
  }
}

// The bands themselves are detachable parts, separate from the fence reference plane.
function fenceBands(parts, group, w, h, angle, t) {
  const cy = group.userData.centerY = 0.805;
  group.userData.railY = cy + h / 2;
  group.userData.lowerRailY = cy - h / 2;
  group.userData.railZ = -t / 2 - 0.016;
}

// LV-B094 wall configuration. The folding arms are absent during rear-frame assembly.
function wallFrame(parts, group, w, h, angle, t, options) {
  const { local, box, bolt, part } = parts;
  const layout = wallLayout(w, h, group.userData.angle, t);
  const { cy, depth, railLength, uprightLength, armOffset, topY, topZ, wallZ,
    bottomY, startY, endY, endZ, s, c, span } = layout;
  Object.assign(group.userData, { centerY: cy, wallZ });
  const sleeve = Math.min(0.25, span);
  const blackBolt = (x, y, z, axis) => bolt(x, y, z, axis, 1, true);
  for (const side of sides) {
    const x = layout.x * side;
    // Cutaway at the workbench keeps the four rear fasteners visible.
    if (!options.preassembly) {
      // The visible channel already has two slots. Leave the line of the bit
      // open through the steel, all the way to the face of the masonry.
      const plate = new THREE.Shape();
      plate.moveTo(-.021, 0).lineTo(.021, 0).lineTo(.021, uprightLength).lineTo(-.021, uprightLength).closePath();
      for (const height of [.120, .785]) {
        const hole = new THREE.Path();
        hole.absarc(0, height - .004, .006, Math.PI, 2 * Math.PI, false);
        hole.absarc(0, height + .004, .006, 0, Math.PI, false);
        hole.closePath();
        plate.holes.push(hole);
      }
      part('coated', new THREE.ExtrudeGeometry(plate, { depth: .004, bevelEnabled: false, curveSegments: 6 }),
        x, bottomY, wallZ);
      // Chamfer the leading corner so that the upright clears the rotating panel.
      const cheek = new THREE.Shape();
      cheek.moveTo(0.022, bottomY).lineTo(-0.019, bottomY).lineTo(-0.019, topY - 0.012)
        .lineTo(-0.009, topY + 0.017).lineTo(0.022, topY + 0.017).closePath();
      for (const d of sides) {
        const plate = new THREE.ExtrudeGeometry(cheek, { depth: 0.004, bevelEnabled: false });
        part('coated', plate.rotateY(Math.PI / 2), x + d * 0.019 - 0.002, 0, topZ);
      }
    }
    blackBolt(x + (options.preassembly ? 0.016 : 0.021), topY, topZ, X);
    if (options.anchorView) continue;

    // Folded, open-sided section directly beneath the module frame.
    local(x, cy - depth * c, -depth * s, angle - Math.PI / 2, () => {
      box('coated', 0, 0, 0.016, 0.032, railLength, 0.004);
      for (const d of sides) {
        box('coated', d * 0.0145, 0, -0.002, 0.003, railLength, 0.032);
      }
      if (options.braced !== false) blackBolt(0.016, armOffset, 0, X);
    });
    if (options.braced === false) continue;
    // Nested telescopic members with visible adjustment holes on both faces.
    local(x, startY, topZ, Math.atan2(startY - endY, endZ - topZ), () => {
      box('coated', 0, 0, sleeve / 2, 0.027, 0.030, sleeve, 0, 0.001);
      box('graphite', 0, 0, span - sleeve / 2, 0.022, 0.023, sleeve, 0, 0.001);
      for (const p of [0.28, 0.52, 0.76]) {
        part('graphite', new THREE.CylinderGeometry(0.004, 0.004, 0.0274, 10).rotateZ(Math.PI / 2), 0, 0, p * sleeve);
      }
      blackBolt(0.0135, 0, sleeve - 0.022, X);
    });
  }
}

/** Metres, Y up. Place the centred module at (0, centerY, 0) and rotate X by angle−90 degrees.
 * For R059 and 55102, progress gives installed counts by kind (missing means zero).
 * only: { kind, index } isolates one piece in its final position. Omit both for the complete mount.
 */
export function createMount(site, w, h, angle = MOUNTS[site]?.angle, thickness = site === 'fence' ? 0.0025 : 0.030, options = {}) {
  if (site === 'park') site = 'garden';
  if (site === 'wall') {
    if (options.anchorView) options = { ...options, preassembly: false, braced: false, anchored: false, fasteners: false };
    else if (options.preassembly) options = { ...options, braced: false, anchored: false };
  }
  angle ??= MOUNTS[site]?.angle;
  if (!Object.hasOwn(MOUNTS, site) || ![w, h, angle, thickness].every(Number.isFinite)
    || w <= 0 || h <= 0 || thickness <= 0) throw new RangeError('Ungültige Halterungsdaten');
  const group = new THREE.Group();
  const kit = site === 'balcony' && options.model === 'flex' ? 'fence' : site;
  const brand = kit === 'wall' ? 'LEVER' : kit === 'fence' ? 'RENEPV' : 'KSENG';
  group.name = brand + '_' + (MOUNTS[kit].model ?? MOUNTS[kit].sku);
  group.userData = { site, sku: MOUNTS[kit].sku, angle };
  const parts = fabrication();
  const radians = THREE.MathUtils.degToRad(angle);
  const partial = staged(site) && (options.only || options.progress || options.hookStage);
  let anchors;
  if (staged(site)) {
    const rack = rackAssembly(site, w, h, radians, thickness, options, parts);
    group.userData.centerY = rack.centerY;
    if (site === 'pitch' && rack.points.length) anchors = rack.points;
  } else {
    const draw = { fence: fenceBands, balcony: balconyFrame, wall: wallFrame }[site];
    draw(parts, group, w, h, radians, thickness, options);
  }
  parts.finish(group);
  // Keep the placement metadata on the actual fabrication. The enclosing
  // rack's dimensions and public userData are identical at every step.
  if (anchors) {
    const data = group.children[0].userData;
    data.roofHooks = anchors;
    // The survey reserves the module footprint on the roof. Measure from
    // each actual hook to its uphill boundary along the slope.
    data.roofMargins = anchors.map(([, , z]) => h / 2 + z / Math.cos(radians));
  }
  const points = options.fasteners === false || partial ? [] : hardware(site, w, h, angle, thickness, options);
  if (site === 'wall') {
    const braced = options.braced !== false;
    if (options.anchored ?? braced) points.push(...wallAnchors(w, h, angle, thickness));
    if (braced && options.braceHeads !== false) points.push(...wallBraces(w, h, angle, thickness));
  }
  if (points.length) {
    const fixed = fastenerSet(points);
    fixed.geometry.rotateX(THREE.MathUtils.degToRad(angle - 90)).translate(0, group.userData.centerY, 0);
    group.add(fixed);
  }
  return group;
}
