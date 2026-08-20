// Robust extraction: eval BP_API from the HTML, get exact en inventory.
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'index.html'), 'utf8');

const apiStart = html.indexOf('const BP_API=[');
const apiEnd = html.indexOf('\n];', apiStart);
const apiLiteral = html.slice(apiStart + 'const BP_API='.length, apiEnd + 2); // include "];"? no, up to end+2 -> "];" is 2 chars after end index... careful
// slice from after "const BP_API=" to the "\n];" position, then add "]" to close
const apiExpr = html.slice(apiStart + 'const BP_API='.length, apiEnd).trim().replace(/;$/, '') + ']';
const BP_API = eval('(' + apiExpr + ')');

console.log('BP_API entries:', BP_API.length);
let paramCount = 0, paramWithEn = 0;
BP_API.forEach(it => {
  (it.params || []).forEach(p => {
    paramCount++;
    if (p.length >= 4) paramWithEn++;
  });
});
console.log('params total:', paramCount, '| with en:', paramWithEn);

fs.writeFileSync(path.join(__dirname, 'api-clean.json'), JSON.stringify(BP_API.map(it => ({
  en: it.en, desc: it.desc, descEn: it.descEn || null,
  params: (it.params || []).map(p => ({ name: p[0], type: p[1], zh: p[2], en: p[3] !== undefined ? p[3] : null }))
})), null, 1));

// static unique strings with occurrence counts
const dataEnRe = /data-en="((?:[^"]|&(?!quot;))*?)"/g;
const counts = {};
let m;
while ((m = dataEnRe.exec(html)) !== null) {
  const decoded = m[1].replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&quot;/g, '"')
    .replace(/&#39;/g, "'").replace(/&amp;/g, '&');
  counts[decoded] = (counts[decoded] || 0) + 1;
}
const uniq = Object.keys(counts);
fs.writeFileSync(path.join(__dirname, 'static-unique.json'), JSON.stringify(counts, null, 1));
const totalChars = uniq.reduce((a, s) => a + s.length, 0);
console.log('unique static strings:', uniq.length, '| total source chars:', totalChars);
const longOnes = uniq.filter(s => s.length > 120).length;
console.log('strings >120 chars:', longOnes, '| <=30 chars:', uniq.filter(s => s.length <= 30).length);
