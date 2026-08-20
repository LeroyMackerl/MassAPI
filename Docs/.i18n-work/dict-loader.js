// Shared dict loader. Treats *.sN.js files as PURE DATA: only lines of the form
//   `KEY`:`VALUE`,
// are recognized (backtick authoring, no escapes needed). Everything else is ignored.
// Grouping: entries in s1/s2 -> S; in s3, entries after a line containing ".A={" -> A,
// after ".P={" -> P (until next marker).
const fs = require('fs');
const path = require('path');

const entryRe = /^`(.*)`:`(.*)`,?\s*$/;

function ensure(globalDict, lang) {
  if (!globalDict[lang]) globalDict[lang] = { S: {}, A: {}, P: {} };
  return globalDict[lang];
}

function loadDictFile(globalDict, f, lang) {
  const D = ensure(globalDict, lang);
  let bucket = 'S';
  const lines = fs.readFileSync(f, 'utf8').split('\n');
  for (const rawLine of lines) {
    const line = rawLine.trim();
    if (line.includes('.A={') || line.includes('.A =') || /D\[[^\]]*\]\.A\s*=/.test(line)) { bucket = 'A'; continue; }
    if (line.includes('.P={') || line.includes('.P =') || /D\[[^\]]*\]\.P\s*=/.test(line)) { bucket = 'P'; continue; }
    const m = entryRe.exec(line);
    if (m) { D[bucket][m[1]] = m[2]; }
  }
}

function loadLang(globalDict, lang) {
  for (const part of ['s1', 's2', 's3']) {
    const f = path.join(__dirname, `${lang}.${part}.js`);
    if (fs.existsSync(f)) loadDictFile(globalDict, f, lang);
  }
}

module.exports = { loadLang, loadDictFile };
