# Swap the old i18n block in index.html for the new 12-language engine,
# then patch renderList / copy handlers for multi-language support.
import io, re, sys

root = r'C:\Users\Administrator\Desktop\MassAPI'
html = io.open(root + r'\index.html', encoding='utf-8').read()
engine = io.open(root + r'\.i18n-work\engine.js', encoding='utf-8').read()

start_marker = '/* ============================================================\n   i18n — language toggle (data-en / auto-captured data-zh)\n============================================================ */'
end_marker = '/* ============================================================\n   Mobile sidebar\n============================================================ */'
si = html.find(start_marker)
ei = html.find(end_marker)
if si < 0 or ei < 0 or ei <= si:
    print('MARKERS NOT FOUND', si, ei); sys.exit(1)

new_block = ('/* ============================================================\n'
             '   i18n — 12-language engine (see engine block below)\n'
             '============================================================ */\n'
             + engine + '\n')
html = html[:si] + new_block + html[ei:]

# ---- patch renderList desc selection ----
old_desc = "    const desc = LANG==='en'?(it.descEn||it.desc):it.desc;"
new_desc = "    const desc = apiDesc(it);"
if old_desc in html:
    html = html.replace(old_desc, new_desc)
else:
    print('WARN: desc line not found')

# ---- patch param rows ----
old_prow = "const pRows=(it.params||[]).map(p=>'<tr><td><code>'+hi(p[0])+'</code></td><td style=\"color:var(--text-faint);white-space:nowrap\">'+p[1]+'</td><td>'+(LANG==='en'?(p[3]!==undefined?p[3]:p[2]):p[2])+'</td></tr>').join('');"
new_prow = "const pRows=(it.params||[]).map(p=>'<tr><td><code>'+hi(p[0])+'</code></td><td style=\"color:var(--text-faint);white-space:nowrap\">'+p[1]+'</td><td>'+apiParamDesc(it,p)+'</td></tr>').join('');"
if old_prow in html:
    html = html.replace(old_prow, new_prow)
else:
    print('WARN: pRows line not found')

# ---- patch tag text ----
old_tag = "const tagHtml=it.tags.map(t=>'<span class=\"tag '+t+'\">'+(tagText[LANG][t]||t)+'</span>').join('');"
new_tag = "const tagHtml=it.tags.map(t=>'<span class=\"tag '+t+'\">'+((tagText[LANG]||tagText.en)[t]||t)+'</span>').join('');"
if old_tag in html:
    html = html.replace(old_tag, new_tag)
else:
    print('WARN: tagHtml line not found')

# ---- patch cat label in card ----
old_cat = "+(CAT_LABEL[LANG][it.cat]||it.cat)+"
new_cat = "+((CAT_LABEL[LANG]||CAT_LABEL.en)[it.cat]||it.cat)+"
if old_cat in html:
    html = html.replace(old_cat, new_cat)
else:
    print('WARN: catlabel line not found')

# ---- patch table headers ----
old_th = "(pRows?'<table class=\"param-tbl\"><thead><tr><th>'+(LANG==='en'?'Param':'参数')+'</th><th>'+(LANG==='en'?'Type':'类型')+'</th><th>'+(LANG==='en'?'Description':'说明')+'</th></tr></thead><tbody>'+pRows+'</tbody></table>':'')+"
new_th = "(pRows?'<table class=\"param-tbl\"><thead><tr><th>'+(UI_LABEL.thParam[LANG]||'Param')+'</th><th>'+(UI_LABEL.thType[LANG]||'Type')+'</th><th>'+(UI_LABEL.thDesc[LANG]||'Description')+'</th></tr></thead><tbody>'+pRows+'</tbody></table>':'')+"
if old_th in html:
    html = html.replace(old_th, new_th)
else:
    print('WARN: table headers not found')

# ---- patch copy handler ----
old_copy = "    const okMsg=LANG==='en'?'Copied ✓':'已复制 ✓';\n    btn.textContent=okMsg;btn.classList.add('copied');\n    setTimeout(()=>{btn.classList.remove('copied');btn.textContent=LANG==='en'?(btn.dataset.enCopy||'Copy'):(btn.dataset.zhCopy||'复制')},1400);"
new_copy = "    btn.textContent=UI_LABEL.copied[LANG]||'Copied ✓';btn.classList.add('copied');\n    setTimeout(()=>{btn.classList.remove('copied');btn.textContent=UI_LABEL.copy[LANG]||'Copy'},1400);"
if old_copy in html:
    html = html.replace(old_copy, new_copy)
else:
    print('WARN: copy handler not found')

# ---- patch the tagText const declaration (was zh/en only) ----
old_decl = "const tagText={zh:{pure:'PURE',defer:'延迟',k2:'K2 节点',warn:'性能警告'},en:{pure:'PURE',defer:'DEFERRED',k2:'K2 NODE',warn:'PERF WARN'}};"
if old_decl in html:
    html = html.replace(old_decl, '// tagText now lives in the i18n engine block above (12 languages).')
else:
    print('WARN: old tagText decl not found')

# ---- patch CAT_LABEL const declaration ----
old_catdecl = "const CAT_LABEL={\n  zh:{entity:'实体',query:'查询',composition:'组合读写',flag:'旗标',template:'模板',math:'数学',misc:'杂项'},\n  en:{entity:'Entity',query:'Query',composition:'Composition',flag:'Flag',template:'Template',math:'Math',misc:'Misc'}\n};"
if old_catdecl in html:
    html = html.replace(old_catdecl, '// CAT_LABEL now lives in the i18n engine block above (12 languages).')
else:
    print('WARN: old CAT_LABEL decl not found')

io.open(root + r'\index.html', 'w', encoding='utf-8', newline='\n').write(html)
print('engine swap OK')
