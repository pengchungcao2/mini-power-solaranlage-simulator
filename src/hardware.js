import * as THREE from 'three';
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js';
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js';

// Coordinates in metres relative to the centre of the module. Positive Z faces the sun.
// The point is the OUTER face of the screw head / buckle, not the attachment surface.
export const PITCH_GAP = 0.022;
const SIDES = [-1, 1];
const HEAD = 0.008;
const RIM = 0.003; // The frame protrudes above the glass in the game model.
const PAD = 0.001;
const CAP = 0.004;
const sideKey = side => side < 0 ? 'L' : 'R';
const rowKey = row => row < 0 ? 'B' : 'T';
const pointId = (kind, side, row) => kind + ':' + sideKey(side) + ':' + rowKey(row);

// The manual release zone starts at .52, auto-stop at .70. Finish seating
// before either can fire, so a valid early release never skips the insertion.
export function fasteningMotion(kind, progress) {
  const ramp = THREE.MathUtils.smoothstep;
  const anchor = kind === 'anchor', clamp = kind === 'end' || kind === 'mid';
  if (anchor && progress < .26) {
    const bore = ramp(progress, .044, .167);
    const tip = .036 - .048 * ramp(progress, 0, .044) - .032 * bore + .106 * ramp(progress, .174, .258);
    const spin = -Math.PI * (8.5 * ramp(progress, .012, .18) + 1.5 * ramp(progress, .165, .241));
    const cut = ramp(progress, .044, .065) * (1 - ramp(progress, .169, .204));
    return { drill: true, bore, cut, tip, spin, head: 0, bridge: 0,
      verb: progress < .044 ? 'Bohrer ansetzen' : progress < .174 ? 'In die Wand bohren' : 'Bohrer zurückziehen' };
  }
  const start = anchor ? .26 : 0, t = (progress - start) / (.52 - start);
  const fit = ramp(t, 0, .195), release = ramp(progress, .555, .69);
  const bridge = clamp ? .024 * (1 - ramp(t, .045, .315)) : 0;
  const turn = .92 * ramp(t, .33, .85) + .08 * ramp(t, .82, 1);
  const insert = (anchor ? .032 : clamp ? .003 : .005) * (1 - ramp(t, .18, .33));
  const head = bridge + insert + .005 * (1 - turn);
  const tip = head + (anchor ? .025 : .032) * (1 - fit) - .0021 * fit + .055 * release;
  const verb = t < .33 ? (anchor ? 'Spreizanker einsetzen' : clamp ? 'Klemme aufsetzen' : 'Schraube ansetzen')
    : progress < .52 ? 'Festziehen' : 'Sitzt fest · loslassen';
  return { drill: false, bore: anchor ? 1 : 0, cut: 0, tip, spin: -8 * Math.PI * turn, head, bridge, verb };
}

// Outer pairs of holes on the three rigid module drawings. The lateral spacings
// in the KSENG ballast sketch are illustrative and differ slightly from the modules.
export function mountingHoles(w, h, model) {
  const key = model?.id ?? model?.model ?? model;
  const distance = ['joly', 'JW-HD108N-R2'].includes(key) ? 1.090
    : ['aiko', 'A480-MCE54Db', 'AIKO-A480-MCE54Db'].includes(key) ? 1.095
    : ['ulica', 'UL-450M-108BDGN'].includes(key) ? 1.094
    : Math.abs(w - 1.960) < 0.001 ? 1.090 : 1.094;
  return { x: Math.min(w / 2 - 0.04, 0.700), y: Math.min(h / 2 - 0.018, distance / 2) };
}

function strapPoints(w, h, t, site) {
  const points = [];
  function loop(x, y, edge, index, rotation) {
    points.push({ site, kind: 'strap', id: 'strap:' + edge + ':' + index,
      label: 'Halteband', side: Math.sign(x), row: Math.sign(y), edge, axis: 1,
      x, y, z: t / 2 + 0.00755, t, rotation, direction: [0, 0, 1] });
  }
  for (const d of SIDES) {
    const xs = [-w / 2 + 0.035, -w * 0.16, w * 0.16, w / 2 - 0.035];
    xs.forEach((x, i) => loop(x, d * (h / 2 + 0.005), d > 0 ? 'top' : 'bottom', i, d > 0 ? 0 : Math.PI));
    [-0.18 * h, 0.18 * h].forEach((y, i) => loop(d * (w / 2 + 0.005), y,
      d > 0 ? 'right' : 'left', i, -d * Math.PI / 2));
  }
  return points;
}

/** left/right only describe aligned R059 neighbours on the same pair of rails.
 * By default the module to the left owns the joint. During assembly the caller
 * can request all points and assign the shared pair to whichever module arrives last.
 */
export function hardware(site, w, h, ang, t = site === 'fence' ? 0.0025 : 0.030, options = {}) {
  if (site === 'park') site = 'garden';
  if (!['fence', 'pitch', 'wall', 'balcony', 'flat', 'garden'].includes(site)
      || ![w, h, t].every(n => Number.isFinite(n) && n > 0)) throw new RangeError('Ungültige Befestigungsdaten');
  if (site === 'fence' || (site === 'balcony' && options.model === 'flex')) return strapPoints(w, h, t, site);
  const holes = mountingHoles(w, h, options.model);
  const points = [];
  for (const side of SIDES) {
    const shared = site === 'pitch' && !!(side < 0 ? options.left : options.right);
    if (shared && side < 0 && !options.includeShared) continue;
    for (const row of [1, -1]) {
      if (site === 'pitch' || (site === 'balcony' && row < 0 && ang === 90)) {
        const kind = shared ? 'mid' : 'end';
        const x = side * (w / 2 + (shared ? PITCH_GAP / 2 : 0.015));
        const y = site === 'pitch' ? row * h / 4 : h / 2 + 0.075 - 0.919;
        const lowSeat = site === 'balcony';
        points.push({ site, kind, id: pointId(kind, side, row), side, row, axis: 1, shared,
          label: shared ? 'Mittelklemme' : 'Endklemme', direction: [0, 0, 1],
          x, y, z: lowSeat ? -t / 2 + CAP + HEAD : t / 2 + RIM + PAD + CAP + HEAD,
          t, gauge: lowSeat ? 0.018 : t + RIM + PAD + CAP + 0.011 });
        continue;
      }
      const hook = site === 'balcony' && row > 0;
      const gauge = site === 'wall' ? 0.004 : site === 'balcony' ? (hook ? 0.002 : 0.006) : 0.005;
      const label = site === 'wall' ? 'Rahmenschraube M8' : hook ? 'J-Haken am Rahmen'
        : site === 'balcony' ? 'Teleskoparm am Rahmen' : row > 0 ? 'Hintere Aufnahme' : 'Vordere Aufnahme';
      const head = hook ? 0.006 : HEAD;
      points.push({ site, kind: 'bolt', id: pointId('bolt', side, row), side, row, axis: -1,
        label, direction: [0, 0, -1], x: side * holes.x, y: row * holes.y, z: -t / 2 - gauge - head,
        t, gauge, head, hook });
    }
  }
  return points;
}

// KSENG 55103, pp. 8 and 14. Only the rail-side connections are made
// after hanging the module. Return the pivot heads in module coordinates.
export function balconyBases(w,h,ang,t=.030,options={}) {
  if (ang === 90) return hardware('balcony',w,h,ang,t,options).filter(q=>q.kind==='end');
  const a=THREE.MathUtils.degToRad(ang),s=Math.sin(a),c=Math.cos(a);
  const y=(h/2+.075)*s-(.027+t/2)*c-.919;
  const z=-(h/2+.075)*c-(.027+t/2)*s-.023+.030+.048;
  const dx=mountingHoles(w,h,options.model).x+.034+.021+HEAD;
  return SIDES.map(side=>({
    site:'balcony',kind:'bolt',id:'pivot:'+sideKey(side),label:'Teleskoparm an der Kurzschiene',
    side,row:-1,axis:-1,t,gauge:.042,rail:true,direction:[side,0,0],
    x:side*dx,y:y*s-z*c,z:y*c+z*s
  }));
}

// Shared by the folding bracket, the separate anchor stage and the two arm pivots.
export function wallLayout(w, h, ang, t = 0.030) {
  const a = THREE.MathUtils.degToRad(ang), s = Math.sin(a), c = Math.cos(a);
  const cy = 1.18, depth = t / 2 + 0.018, railLength = 1.150, uprightLength = 0.905;
  const hinge = railLength / 2 - 0.018, armOffset = hinge - 0.91;
  const topY = cy + hinge * s - depth * c, topZ = -hinge * c - depth * s, wallZ = topZ - 0.026;
  const bottomY = topY + 0.017 - uprightLength, startY = bottomY + 0.018;
  const endY = cy + armOffset * s - depth * c, endZ = -armOffset * c - depth * s;
  const span = Math.hypot(endY - startY, endZ - topZ);
  const local = (x, y, z) => ({ x, y: (y - cy) * s - z * c, z: (y - cy) * c + z * s });
  return { x: mountingHoles(w, h).x, cy, depth, railLength, uprightLength, armOffset,
    topY, topZ, wallZ, bottomY, startY, endY, endZ, s, c, span, local };
}

export function wallAnchors(w, h, ang, t = 0.030) {
  const f = wallLayout(w, h, ang, t);
  return SIDES.flatMap(side => [1, -1].map(row => ({
    site: 'wall', kind: 'anchor', id: pointId('anchor', side, row), label: 'Wandanker',
    side, row, axis: 1, t, gauge: 0.004, direction: [0, -f.c, f.s],
    ...f.local(side * f.x, f.bottomY + (row > 0 ? 0.785 : 0.120), f.wallZ + 0.004 + HEAD)
  })));
}

export function wallBraces(w, h, ang, t = 0.030) {
  const f = wallLayout(w, h, ang, t);
  return SIDES.map(side => ({
    site: 'wall', kind: 'brace', id: 'brace:' + sideKey(side), label: 'Gelenk der Teleskopstrebe',
    side, row: 0, axis: -1, t, gauge: 0.042, direction: [side, 0, 0],
    ...f.local(side * (f.x + 0.021 + HEAD), f.startY, f.topZ)
  }));
}

const metal = new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 0.38, metalness: 0.55 });
const strapMaterial = new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 0.74, metalness: 0.06 });
const zinc = 0xbbc5d0, bright = 0xe7ecf0, black = 0x30363c, recess = 0x14191c;
const prototypes = new Map();
const Z = new THREE.Vector3(0, 0, 1);
function pieces() {
  const buffers = [];
  function add(shape, color, x, y, z, angle = 0) {
    const g = shape.index ? shape.toNonIndexed() : shape;
    if (angle) g.rotateX(angle);
    g.translate(x, y, z);
    const rgb = new THREE.Color(color), attr = g.attributes.position;
    const colors = new THREE.BufferAttribute(new Float32Array(attr.count * 3), 3);
    for (let i = 0; i < attr.count; i++) colors.setXYZ(i, rgb.r, rgb.g, rgb.b);
    g.setAttribute('color', colors);
    buffers.push(g);
  }
  function box(color, x, y, z, w, h, d, radius = 0) {
    const geo = radius ? new RoundedBoxGeometry(w, h, d, 1, radius) : new THREE.BoxGeometry(w, h, d);
    add(geo, color, x, y, z);
  }
  function disk(color, radius, depth, z, n = 16) {
    add(new THREE.CylinderGeometry(radius, radius, depth, n), color, 0, 0, z, Math.PI / 2);
  }
  return { box, disk, add, geometry: () => buffers.length ? mergeGeometries(buffers) : null };
}

function screw(head, p) {
  const scale = (p.head ?? HEAD) / HEAD, coated = p.site === 'wall';
  const length = p.gauge + (p.kind === 'anchor' ? .034 : 0);
  head.disk(coated ? recess : zinc, 0.0098 * scale, 0.002 * scale, -0.007 * scale);
  head.disk(coated ? black : zinc, 0.0038 * scale, length, -HEAD * scale - length / 2, 10);
  if (p.kind === 'anchor') {
    head.disk(zinc, .0048, .027, -.0285, 14);
    for (let i = 0; i < 4; i++) head.disk(black, .0049, .00065, -.039 + .003 * i, 14);
  }
  // The head faces local +Z, then the entire head assembly turns toward the tool.
  const cap = new THREE.Shape();
  for (let i = 0; i < 16; i++) {
    const a = i * Math.PI / 8;
    cap[i ? 'lineTo' : 'moveTo'](Math.cos(a) * 0.0069 * scale, Math.sin(a) * 0.0069 * scale);
  }
  cap.closePath();
  const hex = new THREE.Path();
  for (let i = 0; i < 6; i++) {
    const a = -i * Math.PI / 3;
    hex[i ? 'lineTo' : 'moveTo'](Math.cos(a) * 0.0034 * scale, Math.sin(a) * 0.0034 * scale);
  }
  hex.closePath();
  cap.holes.push(hex);
  head.add(new THREE.ExtrudeGeometry(cap, { depth: 0.006 * scale, bevelEnabled: false, curveSegments: 8 }),
    coated ? 0x494e53 : bright, 0, 0, -0.006 * scale);
  head.disk(recess, 0.00345 * scale, 0.001 * scale, -0.0035 * scale, 6);
}

function clamp(body, p) {
  const mid = p.kind === 'mid', sign = p.side, depth = p.t + RIM;
  // The straight balcony bracket has a stepped return. Its screw sits directly
  // above the short rail. The lip sits one frame height higher than the foot.
  if (p.site === 'balcony') {
    const foot = -HEAD - CAP, seat = foot + depth;
    body.box(zinc, -sign * 0.0015, 0, foot + CAP / 2, 0.026, 0.030, CAP, 0.0004);
    body.box(zinc, -sign * 0.013, 0, foot + (depth + PAD) / 2, 0.003, 0.030, depth + PAD);
    body.box(zinc, -sign * 0.01775, 0, seat + PAD + CAP / 2, 0.0125, 0.030, CAP, 0.0005);
    body.box(black, -sign * 0.0195, 0, seat + PAD / 2, 0.009, 0.029, PAD);
    body.box(black, 0, 0, foot - 0.011, 0.017, 0.018, 0.005, 0.0008);
    return;
  }
  const seat = -HEAD - CAP - PAD, foot = seat - depth, flange = 0.040;
  // The aperture is centred in the panel gap. The lips overlap each metal rim by 9 mm.
  const offset = mid ? PITCH_GAP / 2 : 0.015;
  const centre = mid ? 0 : -sign * .006, bevel = .0003;
  const half = (mid ? .020 : .018) - bevel, face = flange / 2 - bevel;
  const lip = new THREE.Shape(), aperture = new THREE.Path();
  lip.moveTo(centre - half, -face).lineTo(centre + half, -face)
    .lineTo(centre + half, face).lineTo(centre - half, face).closePath();
  aperture.absarc(0, 0, .0045 + bevel, 0, Math.PI * 2, true);
  lip.holes.push(aperture);
  body.add(new THREE.ExtrudeGeometry(lip, { depth: CAP - 2 * bevel, bevelEnabled: true,
    bevelSegments: 1, bevelSize: bevel, bevelThickness: bevel, curveSegments: 6 }),
    0x424950, 0, 0, -HEAD - CAP + bevel);
  for (const side of mid ? SIDES : [-sign]) {
    // The grooves identify the load-bearing wing on the outer clamp and
    // both wings on a shared seam, including a head-on close-up.
    for (const inset of [.002, .0045, .007])
      body.box(0x646e78, side * (offset + inset), 0, -HEAD + .0003, .0008, .039, .0006);
    body.box(black, side * (offset + 0.0045), 0, seat + PAD / 2, 0.009, flange - 0.001, PAD);
    body.box(zinc, side * (offset - 0.002), 0, seat - (depth - PAD) / 2, 0.003, flange - 0.004, depth + PAD);
  }
  body.box(zinc, mid ? 0 : -sign * 0.003, 0, foot + 0.0015,
    mid ? 0.020 : 0.023, flange - 0.004, 0.003);
  body.box(black, 0, 0, foot - 0.009, 0.017, 0.018, 0.005, 0.0008);
}

function band(body, head, t, site) {
  const front = -0.00555, behind = front - t - (site === 'balcony' ? 0.067 : 0.036);
  // Centre on the lock, 5 mm beyond the edge. The oblong slot is 15 mm inboard.
  body.box(black, 0, -0.020, front - 0.0016, 0.032, 0.009, 0.001, 0.00045);
  body.box(recess, 0, -0.020, front - 0.001, 0.027, 0.006, 0.0004);
  const path = [[-0.020, front], [0.007, front], [0.013, front - 0.006],
    [0.013, behind + 0.006], [0.007, behind], [-0.017, behind],
    [-0.023, behind + 0.006], [-0.023, front - 0.008], [-0.020, front]];
  for (let i = 1; i < path.length; i++) {
    const [y, z] = path[i - 1], [y2, z2] = path[i];
    body.add(new THREE.BoxGeometry(0.009, 0.0016, Math.hypot(y2 - y, z2 - z)), 0x4e5660, 0,
      (y + y2) / 2, (z + z2) / 2, Math.atan2(y - y2, z2 - z));
  }
  head.box(black, 0, 0, -0.00455, 0.014, 0.011, 0.008, 0.001);
  head.box(0x505b66, 0, 0, -0.00035, 0.009, 0.0035, 0.0007);
}

/** The named head is separately rotatable about its local Z. No world transforms here. */
export function makeFastener(point, { atOrigin = false } = {}) {
  const p = point;
  const key = [p.kind, p.site, p.t, p.head, p.gauge, p.kind === 'end' ? p.side : 0].join('/');
  if (!prototypes.has(key)) {
    const head = pieces(), body = pieces();
    if (p.kind === 'strap') band(body, head, p.t, p.site);
    else {
      if (p.kind === 'mid' || p.kind === 'end') clamp(body, p);
      screw(head, p);
    }
    prototypes.set(key, { head: head.geometry(), body: body.geometry() });
  }
  const g = new THREE.Group();
  g.name = p.id;
  g.userData = { kind: p.kind, id: p.id, axis: p.axis };
  if (!atOrigin) g.position.set(p.x, p.y, p.z);
  if (p.rotation) g.rotation.z = p.rotation;
  for (const [part, geometry] of Object.entries(prototypes.get(key))) {
    if (!geometry) continue;
    const mesh = new THREE.Mesh(geometry, p.kind === 'strap' ? strapMaterial : metal);
    mesh.name = part;
    if (part === 'head') mesh.quaternion.setFromUnitVectors(Z, new THREE.Vector3(...p.direction));
    mesh.castShadow = mesh.receiveShadow = true;
    g.add(mesh);
  }
  return g;
}

/** Completed mounts share one hardware draw call, even on large arrays. */
export function fastenerSet(points) {
  const geometries = [];
  for (const point of points) {
    const fastener = makeFastener(point);
    fastener.updateMatrixWorld(true);
    for (const part of fastener.children) geometries.push(part.geometry.clone().applyMatrix4(part.matrixWorld));
  }
  const mesh = new THREE.Mesh(mergeGeometries(geometries), points[0].kind === 'strap' ? strapMaterial : metal);
  mesh.name = 'Fasteners';
  mesh.castShadow = mesh.receiveShadow = true;
  return mesh;
}
