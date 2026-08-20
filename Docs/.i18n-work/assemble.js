// Assemble: load all language dicts, serialize, inject into index.html as a
// dedicated <script id="i18n-dict"> before the main script, then write both
// index.html and MassAPI_Doc.html.
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const { loadLang } = require('./dict-loader.js');

const LANG_ORDER = ['zh-TW', 'fr', 'es', 'ru', 'ar', 'ja', 'ko', 'de', 'vi', 'tr'];
const dict = {};
for (const lang of LANG_ORDER) loadLang(dict, lang);

// safety: no </script> sequence may appear in the payload
const json = JSON.stringify(dict);
if (/<\/script/i.test(json)) { console.error('FATAL: </script found in payload'); process.exit(1); }
// drop empty buckets to save bytes
for (const l of Object.keys(dict)) {
  for (const b of Object.keys(dict[l])) if (!Object.keys(dict[l][b]).length) delete dict[l][b];
}
const payload = 'window.I18N_DICT=' + JSON.stringify(dict) + ';';
console.log('dict payload size:', (payload.length / 1024).toFixed(1), 'KB | languages:', Object.keys(dict).join(', '));

let html = fs.readFileSync(path.join(root, 'index.html'), 'utf8');
// remove any previous injection (idempotent re-runs)
html = html.replace(/<script id="i18n-dict">[\s\S]*?<\/script>\s*\n?/, '');
// inject right before the main <script> (the one containing the theme engine)
const mainIdx = html.indexOf('<script>\n/* ============================================================\n   Theme');
if (mainIdx < 0) { console.error('FATAL: main script anchor not found'); process.exit(1); }
html = html.slice(0, mainIdx) + '<script id="i18n-dict">' + payload + '</script>\n' + html.slice(mainIdx);

fs.writeFileSync(path.join(root, 'index.html'), html);
fs.writeFileSync(path.join(root, 'MassAPI_Doc.html'), html);
console.log('index.html:', (html.length / 1024).toFixed(1), 'KB — injected + MassAPI_Doc.html written');
