# -*- coding: utf-8 -*-
# Add the new title-color legend key to all 10 language dicts.
import io

KEY = 'Smart editor nodes carry dedicated title colors in the editor (by operation type) — the node previews below and in the API reference use exactly those colors:'
TRANS = {
    'zh-TW': '智慧編輯器節點在編輯器中按操作類型顯示專屬標題色 —— 下方及 API 參考中的節點預覽圖使用與編輯器完全相同的顏色：',
    'ja': 'スマートエディタノードはエディタ内で操作種別ごとの専用タイトル色を持ちます。下記および API リファレンスのノードプレビューは、エディタとまったく同じ色を使用しています：',
    'ko': '스마트 에디터 노드는 에디터에서 작업 유형별 전용 타이틀 색상을 사용합니다. 아래 및 API 레퍼런스의 노드 미리보기는 에디터와 동일한 색상을 사용합니다:',
    'fr': "Les nœuds éditeur intelligents portent dans l'éditeur des couleurs de titre dédiées (par type d'opération) — les aperçus de nœuds ci-dessous et dans la référence API reprennent exactement ces couleurs :",
    'es': 'Los nodos de editor inteligentes muestran en el editor colores de título dedicados (por tipo de operación): las vistas previas de nodos siguientes y las de la referencia API usan exactamente esos colores:',
    'ru': 'Умные редакторные узлы имеют в редакторе собственные цвета заголовка (по типу операции) — превью узлов ниже и в справочнике API используют в точности эти цвета:',
    'ar': 'تحمل عقد المحرر الذكية ألوان عناوين مخصصة في المحرر (حسب نوع العملية) — وتستخدم معاينات العقد أدناه وفي مرجع API هذه الألوان نفسها تمامًا:',
    'de': 'Smarte Editor-Knoten tragen im Editor eigene Titelfarben (nach Operationstyp) — die Knotenvorschauen unten und in der API-Referenz verwenden exakt diese Farben:',
    'vi': 'Các nút trình soạn thảo thông minh có màu tiêu đề riêng trong trình soạn thảo (theo loại thao tác) — các bản xem trước nút bên dưới và trong tham chiếu API dùng đúng những màu này:',
    'tr': 'Akıllı editör düğümleri, editörde işlem türüne göre özel başlık renkleri taşır — aşağıdaki ve API referansındaki düğüm önizlemeleri tam olarak bu renkleri kullanır:',
}

for lang, val in TRANS.items():
    f = '.i18n-work/%s.s3.js' % lang
    s = io.open(f, encoding='utf-8').read()
    if KEY in s:
        print(lang, 'already present'); continue
    anchor = 'Object.assign(D.%s.S,{' % lang
    if lang == 'zh-TW':
        anchor = "Object.assign(D['zh-TW'].S,{"
    assert anchor in s, f + ' anchor missing'
    entry = '`' + KEY + '`:`' + val + '`,\n'
    s = s.replace(anchor, anchor + '\n' + entry, 1)
    io.open(f, 'w', encoding='utf-8', newline='\n').write(s)
    print(lang, 'added')
