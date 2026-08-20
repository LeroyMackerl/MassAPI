const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'index.html'), 'utf8');

// ordered unique data-en values (decoded as dataset would)
const re = /data-en="((?:[^"]|&(?!quot;))*?)"/g;
const order = [];
const seen = new Set();
let m;
while ((m = re.exec(html)) !== null) {
  const d = m[1].replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&quot;/g, '"')
    .replace(/&#39;/g, "'").replace(/&amp;/g, '&');
  if (!seen.has(d)) { seen.add(d); order.push(d); }
}
fs.writeFileSync(path.join(__dirname, 'keys.txt'), order.map((s, i) => `#${i}\t${s}`).join('\n\n'));

// BP_API via eval
const apiStart = html.indexOf('const BP_API=[');
const apiEnd = html.indexOf('\n];', apiStart);
const BP_API = eval('(' + html.slice(apiStart + 'const BP_API='.length, apiEnd).trim().replace(/;$/, '') + '])');
let pout = [];
BP_API.forEach(it => {
  pout.push(`@ ${it.en}\nEN: ${it.descEn || it.desc}\nZH: ${it.desc}`);
  (it.params || []).forEach(p => {
    if (p.length >= 3) pout.push(`  P|${it.en}|${p[0]}|${p[1]}\n  EN: ${p[3] !== undefined ? p[3] : '(missing)'}\n  ZH: ${p[2]}`);
  });
});
fs.writeFileSync(path.join(__dirname, 'api-keys.txt'), pout.join('\n'));
console.log('static keys:', order.length, '| api entries:', BP_API.length);
