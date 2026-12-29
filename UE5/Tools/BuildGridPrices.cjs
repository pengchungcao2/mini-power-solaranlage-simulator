// node UE5/Tools/BuildGridPrices.cjs [source.csv] [--check]
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');

const args = process.argv.slice(2);
const csv = args.find(arg => arg !== '--check') ||
    path.resolve(__dirname, '../../research/spec/smard/smard-de-lu-2025.csv');
const out = path.resolve(__dirname, '../Source/Solarwerk/SolarGridPrices.inl');
const lines = fs.readFileSync(csv, 'utf8').trimEnd().split(/\r?\n/);
assert.equal(lines.shift(), 'start_utc,start_local,price_eur_per_mwh');
assert.equal(lines.length, 8760);

// DE/LU calendar 2025 only. Never let the OS timezone pick a repeated hour.
const hour = 3600000;
const iso = ms => new Date(ms).toISOString().slice(0, 19);
let above = -Infinity, below = Infinity, sum = 0, negative = 0;
const values = lines.map((line, i) => {
    const utc = Date.UTC(2024, 11, 31, 23) + i * hour;
    const offset = utc >= Date.UTC(2025, 2, 30, 1) && utc < Date.UTC(2025, 9, 26, 1) ? 2 : 1;
    const fields = line.split(',');
    assert.equal(fields.length, 3);
    assert.equal(fields[0], iso(utc) + 'Z', 'gap, duplicate or wrong UTC at line ' + (i + 2));
    assert.equal(fields[1], iso(utc + offset * hour) + '+0' + offset + ':00', 'wrong local hour at line ' + (i + 2));
    assert.match(fields[2], /^-?\d+\.\d\d$/);
    const cents = Number(fields[2].replace('.', ''));
    assert.ok(Number.isSafeInteger(cents));
    below = Math.min(below, cents);
    above = Math.max(above, cents);
    sum += cents;
    if (cents < 0) ++negative;
    return cents;
});
assert.deepEqual([below, above, sum, negative], [-25032, 58340, 78245995, 573]);
assert.equal((sum / values.length / 100).toFixed(2), '89.32');
const rows = [
    '// Bundesnetzagentur | SMARD.de · CC BY 4.0 · https://creativecommons.org/licenses/by/4.0/',
    '// https://www.smard.de/home/downloadcenter/download-marktdaten DE/LU Day-Ahead 2025, retrieved 2026-12-28.',
    '// Converted to cents/MWh in UTC order by UE5/Tools/BuildGridPrices.cjs from research/spec/smard/smard-de-lu-2025.csv.'
];
for (let i=0; i<values.length; i+=16) rows.push('    ' + values.slice(i,i+16).join(',') + ',');
const result = rows.join('\n') + '\n';
if (args.includes('--check')) assert.equal(fs.readFileSync(out,'utf8').replace(/\r\n/g,'\n'),result);
else fs.writeFileSync(out,result);
console.log('SMARD DE/LU 2025 validated: 8760 hours, 89.32 EUR/MWh, 573 negative hours.');
