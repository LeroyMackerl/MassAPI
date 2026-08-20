// Extract the full English string inventory from index.html for translation.
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'index.html'), 'utf8');

// --- 1. ordered list of data-en attribute values (raw, entity-decoded by browser) ---
const dataEnRe = /data-en="((?:[^"]|&(?!quot;))*?)"/g;
const staticStrings = [];
let m;
const seen = new Set();
while ((m = dataEnRe.exec(html)) !== null) {
  const raw = m[1];
  // decode entities the same way the browser would for dataset
  const decoded = raw
    .replace(/&lt;/g, '<').replace(/&gt;/g, '>')
    .replace(/&quot;/g, '"').replace(/&#39;/g, "'")
    .replace(/&amp;/g, '&');
  staticStrings.push(decoded);
  seen.add(decoded);
}
const uniq = [...new Set(staticStrings)];

// --- 2. BP_API entries: en names + descEn + param en descs ---
// crude parse: match object literals by scanning between "const BP_API=[" and "];"
const apiStart = html.indexOf('const BP_API=');
const apiEnd = html.indexOf('\n];', apiStart);
const apiBlock = html.slice(apiStart, apiEnd);
const apiEntries = [];
const entryRe = /\{cat:'([^']+)',name:'([^']+)',en:'([^']+)'([\s\S]*?)params:\[/g;
let e;
while ((e = entryRe.exec(apiBlock)) !== null) {
  const en = e[3];
  const body = e[4];
  const descEnM = body.match(/descEn:'((?:[^'\\]|\\.)*)'/);
  const params = [];
  // params are arrays of arrays: ['Name','Type','zh','en']
  const paramRe = /\[([^\[\]]*?'(?:[^'\\]|\\.)*'(?:,[^\[\]]*)?)\]/g;
  const paramsStr = apiBlock.slice(entryRe.lastIndex).split(']},').join(']},'); // not robust; fallback below
  apiEntries.push({ en, descEn: descEnM ? descEnM[1] : null, params });
}
// simpler second pass: extract param tuples per entry using split on '{cat:'
const chunkRe = /\{cat:'[^']+',name:'[^']+',en:'([^']+)'[\s\S]*?params:\[([^\]]*(?:\][^\]]*)*?)\]\}/g;
const apiEntries2 = [];
let c;
while ((c = chunkRe.exec(apiBlock)) !== null) {
  const en = c[1];
  const paramsBlock = c[2];
  const tupleRe = /\[\s*'((?:[^'\\]|\\.)*)'\s*,\s*'((?:[^'\\]|\\.)*)'\s*,\s*'((?:[^'\\]|\\.)*)'\s*(?:,\s*'((?:[^'\\]|\\.)*)'\s*)?\]/g;
  const params = [];
  let p;
  while ((p = tupleRe.exec(paramsBlock)) !== null) {
    params.push({ name: p[1], type: p[2], zh: p[3], en: p[4] !== undefined ? p[4] : null });
  }
  const descEnM = c[0].match(/descEn:'((?:[^'\\]|\\.)*)'/);
  apiEntries2.push({ en, descEn: descEnM ? descEnM[1] : null, params });
}

// --- 3. data-en-ph (placeholder) ---
const phM = html.match(/data-en-ph="([^"]*)"/);

// --- 4. CJK leak scan: CJK in HTML text outside script/style and outside data-en-covered elements ---
const bodyOnly = html.replace(/<script[\s\S]*?<\/script>/g, '').replace(/<style[\s\S]*?<\/style>/g, '');
// remove attribute values to avoid false positives
const noAttrs = bodyOnly.replace(/<[^>]*>/g, '\n');
const cjkLines = [];
noAttrs.split('\n').forEach((line, i) => {
  if (/[\u4e00-\u9fff]/.test(line)) cjkLines.push(line.trim().slice(0, 60));
});

fs.writeFileSync(path.join(__dirname, 'static-strings.json'), JSON.stringify({ order: staticStrings, unique: uniq }, null, 1));
fs.writeFileSync(path.join(__dirname, 'api-strings.json'), JSON.stringify(apiEntries2, null, 1));
console.log('data-en occurrences:', staticStrings.length, '| unique:', uniq.length);
console.log('BP_API entries:', apiEntries2.length);
console.log('total params w/ en desc:', apiEntries2.reduce((a, x) => a + x.params.length, 0));
console.log('placeholder:', phM ? phM[1] : 'NOT FOUND');
console.log('CJK text lines outside script/style:', cjkLines.length);
fs.writeFileSync(path.join(__dirname, 'cjk-leak.txt'), cjkLines.join('\n'));
