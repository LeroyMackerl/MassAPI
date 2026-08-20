# -*- coding: utf-8 -*-
import io
html = io.open('index.html', encoding='utf-8').read()
needle = "'<div class=\"bp-node\"><div class=\"bp-title\">"
pos = 0
for k in range(3):
    i = html.find(needle, pos)
    if i < 0: break
    seg = html[i:i+80]
    print(k, repr(seg))
    pos = i + 1
