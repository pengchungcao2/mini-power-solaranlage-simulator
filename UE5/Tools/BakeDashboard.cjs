// Render the original web component at build time. The game supplies its
// four readings, direction of travel and graph from the live meter.
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const sharp = require('sharp');
const source = fs.readFileSync(path.join(__dirname, '../../src/phone.js'), 'utf8');
const a = source.indexOf('function landscape(');
const b = source.indexOf('function flow(', a);
if (a < 0 || b <= a) throw Error('Missing web energy diagram');
const landscape = vm.runInNewContext('(' + source.slice(a,b).trim() + ')', {});
const output = path.join(__dirname, '../SourceArt/Dashboard');
fs.mkdirSync(output, { recursive: true });
async function bake(night) {
    const readings = { irradiation: night ? 0 : 1, pv: 0, grid: 0, feed: 0, load: 0, battery: 0 };
    const svg = landscape('mini', readings, 'normal', true)
        .replace('<svg ', '<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="872" ');
    const name = night ? 'Night' : 'Day';
    const info = await sharp(Buffer.from(svg)).png().toFile(path.join(output, 'Flow'+name+'.png'));
    console.log(name, info.width, info.height);
}
Promise.all([bake(false),bake(true)]).catch(e => { console.error(e); process.exitCode = 1; });
