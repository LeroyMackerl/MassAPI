// Validate one or all dict languages against the live inventory.
// usage: node validate.js zh-TW   |   node validate.js all
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'index.html'), 'utf8');

const re = /data-en="((?:[^"]|&(?!quot;))*?)"/g;
const staticKeys = new Set();
let m;
while ((m = re.exec(html)) !== null) {
  staticKeys.add(m[1].replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&quot;/g, '"')
    .replace(/&#39;/g, "'").replace(/&amp;/g, '&'));
}
const apiStart = html.indexOf('const BP_API=[');
const apiEnd = html.indexOf('\n];', apiStart);
const BP_API = eval('(' + html.slice(apiStart + 'const BPAPI='.length === -1 ? 0 : apiStart + 'const BP_API='.length, apiEnd).trim().replace(/;$/, '') + '])');
const apiNames = new Set(BP_API.map(it => it.en));
const paramKeys = new Set();
BP_API.forEach(it => (it.params || []).forEach(p => {
  if (p.length >= 3) paramKeys.add(it.en + '|' + p[0]);
}));

globalThis.I18N_DICT = {};
const { loadLang } = require('./dict-loader.js');
const langs = process.argv[2] === 'all' || !process.argv[2]
  ? fs.readdirSync(__dirname).filter(f => /^[a-z]{2}(-TW)?\.(s1|s2|s3)\.js$/.test(f)).map(f => f.split('.')[0]).filter((v, i, a) => a.indexOf(v) === i)
  : [process.argv[2]];
for (const lang of langs) loadLang(globalThis.I18N_DICT, lang);
let fail = 0;
for (const lang of Object.keys(I18N_DICT)) {
  const D = I18N_DICT[lang];
  const unknownS = Object.keys(D.S || {}).filter(k => !staticKeys.has(k));
  const unknownA = Object.keys(D.A || {}).filter(k => !apiNames.has(k));
  const unknownP = Object.keys(D.P || {}).filter(k => !paramKeys.has(k));
  const missingS = [...staticKeys].filter(k => !(k in (D.S || {})));
  const missingA = [...apiNames].filter(k => !(k in (D.A || {})));
  const missingP = [...paramKeys].filter(k => !(k in (D.P || {})));
  console.log(`[${lang}] S:${Object.keys(D.S||{}).length}/${staticKeys.size}  A:${Object.keys(D.A||{}).length}/${apiNames.size}  P:${Object.keys(D.P||{}).length}/${paramKeys.size}`);
  if (unknownS.length) { console.log(`  UNKNOWN S keys (${unknownS.length}):`); unknownS.forEach(k => console.log('   !', JSON.stringify(k.slice(0, 90)))); fail++; }
  if (unknownA.length) { console.log(`  UNKNOWN A keys:`, unknownA.join(', ')); fail++; }
  if (unknownP.length) { console.log(`  UNKNOWN P keys:`, unknownP.join(', ')); fail++; }
  if (missingS.length) { console.log(`  MISSING S keys (${missingS.length}):`); missingS.forEach(k => console.log('   -', JSON.stringify(k.slice(0, 90)))); }
  if (missingA.length) console.log(`  MISSING A (${missingA.length}):`, missingA.join(', '));
  if (missingP.length) console.log(`  MISSING P (${missingP.length}):`, missingP.join(', '));
}
process.exit(fail ? 2 : 0);
