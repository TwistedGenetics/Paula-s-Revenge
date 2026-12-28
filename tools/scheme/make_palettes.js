// Palettes made by TG CHROMA's OWN code (docs/design/tg-chroma), written as its Export button writes them, for ui2_test (pw9Files):  node tools/scheme/make_palettes.js
// And the other way round:  node tools/scheme/make_palettes.js check <file the app exported>...  runs the tool's own import test on them
const fs = require('fs'), path = require('path'), root = path.join(__dirname, '..', '..');
const L = fs.readFileSync(path.join(root, 'docs/design/tg-chroma/TG_CHROMA_v1.3.html'), 'utf8').split('\n');
const i = L.findIndex(l => l.includes('const Chroma=(()=>{')), j = L.findIndex((l, k) => k > i && l.startsWith('})();'));
const C = new Function(L.slice(i, j + 1).join('\n').replace(/^.*<script>/, '') + '\nreturn Chroma;')();
const meta = L.find(l => l.startsWith('const META=')); let M; { let d = 0, s = false, k = 11; for (; k < meta.length; ++k) { const c = meta[k]; if (s) { if (c === '\\') ++k; else if (c === '"') s = false; } else if (c === '"') s = true; else if (c === '{') ++d; else if (c === '}' && --d === 0) break; } M = JSON.parse(meta.slice(11, k + 1)); }
if (process.argv[2] === 'check') {
  let bad = 0;
  for (const f of process.argv.slice(3)) { const t = fs.readFileSync(f, 'utf8'), d = JSON.parse(t), ok = t.length <= 100000 && d.format === 'Paula POLAR palette' && d.version === 1 && C.validate(d.colours, M.defaults); console.log((ok ? 'TG CHROMA takes it: ' : 'REFUSED: ') + path.basename(f)); if (!ok) ++bad; }
  process.exit(bad || process.argv.length < 4 ? 1 : 0);
}
const out = path.join(__dirname, 'palettes'); fs.mkdirSync(out, { recursive: true });
const save = (n, p) => fs.writeFileSync(path.join(out, n.replace(/[^a-z0-9_-]+/gi, '_') + '_POLAR.json'), JSON.stringify({ format: 'Paula POLAR palette', version: 1, name: n, colours: p }, null, 2));
save('POLAR original', M.defaults); const sums = {};
for (const [id, mode] of [['moss', 'dark'], ['sand', 'dark'], ['violet', 'contrast'], ['rose', 'light']]) {
  const q = C.presets.find(p => p.id === id), n = q.name + (mode === 'dark' ? '' : ' ' + mode), p = C.scheme([], mode, M.defaults, null, true, { seed: q }); save(n, p);
  const v = C.variables(p, M); sums[n] = Object.entries(M.lookup).filter(([, x]) => x[1].length === 7).map(([k, x]) => [x[0], x[1], v[k]]);
}
fs.writeFileSync(path.join(out, 'shades.json'), JSON.stringify(sums)); // what the tool's preview makes of every shade
