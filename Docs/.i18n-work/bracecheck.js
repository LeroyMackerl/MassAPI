const fs = require('fs');
const f = process.argv[2];
const s = fs.readFileSync(f, 'utf8');
let depth = 0, inS = false, esc = false, line = 1;
for (let i = 0; i < s.length; i++) {
  const ch = s[i];
  if (ch === '\n') line++;
  if (esc) { esc = false; continue; }
  if (ch === '\\' && inS) { esc = true; continue; }
  if (ch === '"') { inS = !inS; continue; }
  if (inS) continue;
  if (ch === '{') depth++;
  if (ch === '}') { depth--; if (depth < 0) { console.log('NEG brace at line', line); depth = 0; } }
}
console.log(f, '| final brace depth:', depth, '| ends inside string:', inS);
