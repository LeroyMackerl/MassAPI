# -*- coding: utf-8 -*-
# Paint smart-node previews with the exact GetNodeTitleColor() colors from the plugin sources.
import io, re

p = 'index.html'
s = io.open(p, encoding='utf-8').read()

# ---- 1) CSS: default title bar becomes UE-style function-node blue-gray ----
old_css = ''.join([
    '.bp-node .bp-title{\n',
    '  padding:6px 14px;font-weight:600;color:#fff;background:linear-gradient(90deg,#2f6d46,#35855a);\n',
    '  display:flex;align-items:center;gap:8px;border-radius:7px 7px 0 0;margin:3px 3px 0;\n',
    '}\n',
    '[data-theme="light"] .bp-node .bp-title{color:#fff}',
])
new_css = ''.join([
    '.bp-node .bp-title{\n',
    '  padding:6px 14px;font-weight:600;color:#fff;background:linear-gradient(90deg,#3a4c74,#48608e);\n',
    '  display:flex;align-items:center;gap:8px;border-radius:7px 7px 0 0;margin:3px 3px 0;\n',
    '}\n',
    '[data-theme="light"] .bp-node .bp-title{color:#fff}\n',
    '/* Smart-node title tints — exact colors from GetNodeTitleColor() in the plugin\n',
    '   sources (Has=#FFE500, Set/Add=#00CCFF, Get=#00FF00, Remove/Clear=#FF251A,\n',
    '   MakeLiteralFlagName=#666666); the unconnected(=None) variant is black. */\n',
    '.bp-node .bp-title.tint-has{background:#FFE500;color:#181200}\n',
    '.bp-node .bp-title.tint-set{background:#00CCFF;color:#032430}\n',
    '.bp-node .bp-title.tint-get{background:#00FF00;color:#04280a}\n',
    '.bp-node .bp-title.tint-remove{background:#FF251A;color:#2b0603}\n',
    '.bp-node .bp-title.tint-literal{background:#666666;color:#fff}\n',
    '.tchip{\n',
    '  font-size:11.5px;font-weight:700;padding:2px 10px;border-radius:999px;\n',
    '  background:var(--c,#888);color:#14181f;white-space:nowrap;\n',
    '}',
])
assert old_css in s, 'css anchor missing'
s = s.replace(old_css, new_css, 1)

# ---- 2) static Set Mass Fragment preview (section 04) ----
old_prev = '<div class="bp-title">▣ Set Mass Fragment</div>\n    <div class="bp-body">\n      <div class="pin-col">\n        <div class="bp-pin exec"><span class="pdot d-exec"></span> exec</div>\n        <div class="bp-pin"><span class="pdot d-quer"></span> DataSource'
assert s.count(old_prev) == 1, 'static preview anchor'
s = s.replace(old_prev, old_prev.replace('bp-title">', 'bp-title tint-set">', 1), 1)

# ---- 3) renderList: tint support ----
old_node = "return '<div class=\"bp-node\"><div class=\"bp-title\">'+ico+it.name+'</div>'+"
new_node = "return '<div class=\"bp-node\"><div class=\"bp-title'+(it.tint?' tint-'+it.tint:'')+'\">'+ico+it.name+'</div>'+"
assert old_node in s, 'nodeHTML anchor missing'
s = s.replace(old_node, new_node, 1)

# ---- 4) interactive demos: both build Set Mass Fragment (title+body in one literal) ----
demo_old = '<div class="bp-title">▣ Set Mass Fragment</div><div class="bp-body">'
demo_new = '<div class="bp-title tint-set">▣ Set Mass Fragment</div><div class="bp-body">'
n = s.count(demo_old)
assert n == 2, 'demo titles found: %d' % n
s = s.replace(demo_old, demo_new)

# ---- 5) BP_API tint fields ----
tints = {
 'set': ['SetFragment_Entity_Unified', 'SetFragment_Template_Unified', 'AddTag_Entity', 'AddTag_Template',
         'SetFlag_Entity', 'SetFlag_Template', 'SetFlag_EntityByName', 'SetFlag_TemplateByName'],
 'get': ['GetFragment_Entity_Unified', 'GetFragment_Template_Unified'],
 'has': ['HasFragment_Entity_Unified', 'HasFragment_Template_Unified', 'HasTag_Entity', 'HasTag_Template',
         'HasFlag_Entity', 'HasFlag_Template', 'HasFlag_EntityByName', 'HasFlag_TemplateByName'],
 'remove': ['RemoveFragment_Entity_Unified', 'RemoveFragment_Template_Unified', 'RemoveTag_Entity', 'RemoveTag_Template',
            'ClearFlag_Entity', 'ClearFlag_Template', 'ClearFlag_EntityByName', 'ClearFlag_TemplateByName'],
 'literal': ['K2Node_MakeLiteralFlagName'],
}
count = 0
for tint, names in tints.items():
    for name in names:
        pat = re.compile(r"(en:'%s',tags:\[[^\]]*\])" % re.escape(name))
        s, k = pat.subn(lambda m, t=tint: m.group(1) + ",tint:'%s'" % t, s, count=1)
        assert k == 1, 'tint anchor failed: ' + name
        count += 1
print('BP_API tinted entries:', count)

# ---- 6) legend paragraph in Editor Nodes section ----
legend_anchor = '  <h4 class="sub">For Each Matching Entities</h4>'
legend = '''  <p class="body" style="display:flex;align-items:center;gap:8px;flex-wrap:wrap">
    <span class="tt" data-en="Smart editor nodes carry dedicated title colors in the editor (by operation type) — the node previews below and in the API reference use exactly those colors:">智能编辑器节点在编辑器中按操作类型显示专属标题色 —— 下方及 API 参考中的节点预览图使用与编辑器完全相同的颜色：</span>
    <span class="tchip" style="--c:#FFE500">Has</span>
    <span class="tchip" style="--c:#00CCFF">Set / Add</span>
    <span class="tchip" style="--c:#00FF00">Get</span>
    <span class="tchip" style="--c:#FF251A">Remove / Clear</span>
    <span class="tchip" style="--c:#666666;color:#fff">Literal</span>
  </p>

'''
assert legend_anchor in s
s = s.replace(legend_anchor, legend + legend_anchor, 1)

io.open(p, 'w', encoding='utf-8', newline='\n').write(s)
print('patch applied OK')
