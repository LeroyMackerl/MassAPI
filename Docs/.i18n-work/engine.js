/* ============================================================
   i18n — 12-language engine (EN default · ZH base · dict fallback)
============================================================ */
const LANG_KEY='massapi-docs-lang';
const LANGS=[
 {c:'en',   tag:'en',    native:'English',    name:'English',               dir:'ltr', title:'MassAPI Docs — Standalone Open-Source Plugin'},
 {c:'zh',   tag:'zh-CN', native:'简体中文',    name:'Chinese (Simplified)',  dir:'ltr', title:'MassAPI 文档 — 独立开源插件'},
 {c:'zh-TW',tag:'zh-TW', native:'繁體中文',    name:'Chinese (Traditional)', dir:'ltr', title:'MassAPI 文件 — 獨立開源外掛'},
 {c:'fr',   tag:'fr',    native:'Français',   name:'French',                dir:'ltr', title:'Documentation MassAPI — plugin open source autonome'},
 {c:'es',   tag:'es',    native:'Español',    name:'Spanish',               dir:'ltr', title:'Documentación de MassAPI — plugin independiente de código abierto'},
 {c:'ru',   tag:'ru',    native:'Русский',    name:'Russian',               dir:'ltr', title:'Документация MassAPI — автономный плагин с открытым кодом'},
 {c:'ar',   tag:'ar',    native:'العربية',    name:'Arabic',                dir:'rtl', title:'وثائق MassAPI — إضافة مستقلة مفتوحة المصدر'},
 {c:'ja',   tag:'ja',    native:'日本語',      name:'Japanese',              dir:'ltr', title:'MassAPI ドキュメント — スタンドアロンのオープンソースプラグイン'},
 {c:'ko',   tag:'ko',    native:'한국어',      name:'Korean',                dir:'ltr', title:'MassAPI 文書 — 독립형 오픈소스 플러그인'},
 {c:'de',   tag:'de',    native:'Deutsch',    name:'German',                dir:'ltr', title:'MassAPI-Dokumentation — eigenständiges Open-Source-Plugin'},
 {c:'vi',   tag:'vi',    native:'Tiếng Việt', name:'Vietnamese',            dir:'ltr', title:'Tài liệu MassAPI — plugin độc lập mã nguồn mở'},
 {c:'tr',   tag:'tr',    native:'Türkçe',     name:'Turkish',               dir:'ltr', title:'MassAPI Dokümantasyonu — bağımsız açık kaynak eklenti'}
];
const UI_LABEL={
 copy:{en:'Copy',zh:'复制','zh-TW':'複製',fr:'Copier',es:'Copiar',ru:'Копировать',ar:'نسخ',ja:'コピー',ko:'복사',de:'Kopieren',vi:'Sao chép',tr:'Kopyala'},
 copied:{en:'Copied ✓',zh:'已复制 ✓','zh-TW':'已複製 ✓',fr:'Copié ✓',es:'Copiado ✓',ru:'Скопировано ✓',ar:'تم النسخ ✓',ja:'コピーしました ✓',ko:'복사됨 ✓',de:'Kopiert ✓',vi:'Đã sao chép ✓',tr:'Kopyalandı ✓'},
 searchPh:{en:'Search functions, params, keywords… ( / to focus )',zh:'搜索函数、参数或关键词… ( / 聚焦)','zh-TW':'搜尋函式、參數或關鍵字… ( / 聚焦)',fr:'Rechercher fonctions, paramètres, mots-clés… ( / pour focus )',es:'Buscar funciones, parámetros, palabras clave… ( / enfoca )',ru:'Поиск по функциям, параметрам, ключевым словам… ( / — фокус )',ar:'ابحث في الدوال والمعاملات والكلمات المفتاحية… ( / للتركيز )',ja:'関数・パラメータ・キーワードを検索… ( / でフォーカス )',ko:'함수·파라미터·키워드 검색… ( / 포커스 )',de:'Funktionen, Parameter, Schlüsselwörter suchen… ( / fokussiert )',vi:'Tìm hàm, tham số, từ khóa… ( / để tập trung )',tr:'Fonksiyon, parametre, anahtar kelime ara… ( / odaklar )'},
 thParam:{en:'Param',zh:'参数','zh-TW':'參數',fr:'Paramètre',es:'Parámetro',ru:'Параметр',ar:'المعامل',ja:'パラメータ',ko:'파라미터',de:'Parameter',vi:'Tham số',tr:'Parametre'},
 thType:{en:'Type',zh:'类型','zh-TW':'類型',fr:'Type',es:'Tipo',ru:'Тип',ar:'النوع',ja:'型',ko:'타입',de:'Typ',vi:'Kiểu',tr:'Tür'},
 thDesc:{en:'Description',zh:'说明','zh-TW':'說明',fr:'Description',es:'Descripción',ru:'Описание',ar:'الوصف',ja:'説明',ko:'설명',de:'Beschreibung',vi:'Mô tả',tr:'Açıklama'},
 pickLang:{en:'Switch language',zh:'切换语言','zh-TW':'切換語言',fr:'Changer de langue',es:'Cambiar idioma',ru:'Сменить язык',ar:'تغيير اللغة',ja:'言語を切り替え',ko:'언어 전환',de:'Sprache wechseln',vi:'Chuyển ngôn ngữ',tr:'Dili değiştir'}
};
const CAT_LABEL={
 en:{entity:'Entity',query:'Query',composition:'Composition',flag:'Flag',template:'Template',math:'Math',misc:'Misc'},
 zh:{entity:'实体',query:'查询',composition:'组合读写',flag:'旗标',template:'模板',math:'数学',misc:'杂项'},
 'zh-TW':{entity:'實體',query:'查詢',composition:'組合讀寫',flag:'旗標',template:'範本',math:'數學',misc:'雜項'},
 fr:{entity:'Entité',query:'Requête',composition:'Composition',flag:'Indicateur',template:'Modèle',math:'Maths',misc:'Divers'},
 es:{entity:'Entidad',query:'Consulta',composition:'Composición',flag:'Indicador',template:'Plantilla',math:'Matemáticas',misc:'Varios'},
 ru:{entity:'Сущность',query:'Запрос',composition:'Композиция',flag:'Флаг',template:'Шаблон',math:'Математика',misc:'Разное'},
 ar:{entity:'كيان',query:'استعلام',composition:'تركيب',flag:'علامة',template:'قالب',math:'رياضيات',misc:'متفرقات'},
 ja:{entity:'エンティティ',query:'クエリ',composition:'コンポジション',flag:'フラグ',template:'テンプレート',math:'数学',misc:'その他'},
 ko:{entity:'엔티티',query:'쿼리',composition:'컴포지션',flag:'플래그',template:'템플릿',math:'수학',misc:'기타'},
 de:{entity:'Entität',query:'Query',composition:'Komposition',flag:'Flag',template:'Vorlage',math:'Mathe',misc:'Sonstiges'},
 vi:{entity:'Thực thể',query:'Truy vấn',composition:'Cấu trúc',flag:'Cờ',template:'Mẫu',math:'Toán học',misc:'Khác'},
 tr:{entity:'Varlık',query:'Sorgu',composition:'Kompozisyon',flag:'Bayrak',template:'Şablon',math:'Matematik',misc:'Çeşitli'}
};
const tagText={
 en:{pure:'PURE',defer:'DEFERRED',k2:'K2 NODE',warn:'PERF WARN'},
 zh:{pure:'PURE',defer:'延迟',k2:'K2 节点',warn:'性能警告'},
 'zh-TW':{pure:'PURE',defer:'延遲',k2:'K2 節點',warn:'效能警告'},
 fr:{pure:'PURE',defer:'DIFFÉRÉ',k2:'NŒUD K2',warn:'ATTENTION PERF'},
 es:{pure:'PURE',defer:'DIFERIDO',k2:'NODO K2',warn:'AVISO RENDIMIENTO'},
 ru:{pure:'PURE',defer:'ОТЛОЖЕННЫЙ',k2:'K2-УЗЕЛ',warn:'ПРЕДУПРЕЖДЕНИЕ'},
 ar:{pure:'PURE',defer:'مؤجل',k2:'عقدة K2',warn:'تحذير أداء'},
 ja:{pure:'PURE',defer:'遅延',k2:'K2 ノード',warn:'パフォーマンス警告'},
 ko:{pure:'PURE',defer:'지연',k2:'K2 노드',warn:'성능 경고'},
 de:{pure:'PURE',defer:'VERZÖGERT',k2:'K2-KNOTEN',warn:'PERF-WARNUNG'},
 vi:{pure:'PURE',defer:'HOÃN',k2:'NÚT K2',warn:'CẢNH BÁO HIỆU NĂNG'},
 tr:{pure:'PURE',defer:'ERTELENMİŞ',k2:'K2 DÜĞÜMÜ',warn:'PERFORMANS UYARISI'}
};
let LANG='en';
const DICT=window.I18N_DICT||{};
function dictStatic(lang,en){
  if(lang==='en')return en;
  const d=DICT[lang];
  return (d&&d.S&&Object.prototype.hasOwnProperty.call(d.S,en))?d.S[en]:null;
}
function apiDesc(it){
  if(LANG==='zh')return it.desc;
  if(LANG==='en')return it.descEn||it.desc;
  const d=DICT[LANG]&&DICT[LANG].A;
  if(d&&Object.prototype.hasOwnProperty.call(d,it.en))return d[it.en];
  return it.descEn||it.desc;
}
function apiParamDesc(it,p){
  if(LANG==='zh')return p[2];
  if(LANG==='en')return p[3]!==undefined?p[3]:p[2];
  const d=DICT[LANG]&&DICT[LANG].P;
  if(d){const k=it.en+'|'+p[0];if(Object.prototype.hasOwnProperty.call(d,k))return d[k];}
  return p[3]!==undefined?p[3]:p[2];
}
function snapshotZh(){
  document.querySelectorAll('[data-en]').forEach(el=>{
    if(!el.dataset.zhHtml){el.dataset.zhHtml=el.innerHTML}
  });
}
function applyLangStatic(lang){
  const meta=LANGS.find(l=>l.c===lang)||LANGS[0];
  document.documentElement.lang=meta.tag;
  document.documentElement.dir=meta.dir||'ltr';
  document.title=meta.title;
  document.querySelectorAll('[data-en]').forEach(el=>{
    if(lang==='zh'){
      if(el.dataset.zhHtml!==undefined){el.innerHTML=el.dataset.zhHtml}
    }else{
      const tr=dictStatic(lang,el.dataset.en);
      el.innerHTML=(tr!==null&&tr!==undefined)?tr:el.dataset.en;
    }
  });
  const inp=document.getElementById('apiSearch');
  if(inp){inp.placeholder=UI_LABEL.searchPh[lang]||UI_LABEL.searchPh.en}
  document.querySelectorAll('.copy-btn').forEach(b=>{
    if(!b.classList.contains('copied'))b.textContent=UI_LABEL.copy[lang]||'Copy';
  });
}
function closeAllMenus(){document.querySelectorAll('.lang-menu.open').forEach(m=>m.classList.remove('open'))}
function buildLangMenus(){
  ['langBtn','langBtnMobile'].forEach(id=>{
    const wrap=document.getElementById(id); if(!wrap)return;
    if(!wrap.dataset.built){
      wrap.innerHTML='<button class="lang-btn" type="button">🌐 <b class="cur"></b> ▾</button><div class="lang-menu"></div>';
      wrap.dataset.built='1';
      wrap.querySelector('.lang-btn').addEventListener('click',e=>{e.stopPropagation();const m=wrap.querySelector('.lang-menu');const was=m.classList.contains('open');closeAllMenus();if(!was)m.classList.add('open')});
      wrap.querySelector('.lang-menu').addEventListener('click',e=>{
        const b=e.target.closest('button[data-lang]');
        if(b){setLang(b.dataset.lang,true);closeAllMenus()}
      });
    }
    wrap.querySelector('.cur').textContent=LANG;
    wrap.querySelector('.lang-btn').title=UI_LABEL.pickLang[LANG]||'Language';
    wrap.querySelector('.lang-menu').innerHTML=LANGS.map(l=>
      '<button type="button" data-lang="'+l.c+'" class="'+(l.c===LANG?'active':'')+'"><span class="nm">'+l.native+'</span><span class="code">'+l.tag+'</span></button>'
    ).join('');
  });
}
function setLang(lang,save){
  LANG=lang;
  if(save){try{localStorage.setItem(LANG_KEY,lang)}catch(e){}}
  buildLangMenus();
  applyLangStatic(lang);
  try{renderList()}catch(e){} // renderList's deps init later in this script — safe to skip during early init
}
snapshotZh();
document.addEventListener('click',e=>{if(!e.target.closest('.lang-wrap'))closeAllMenus()});
document.addEventListener('keydown',e=>{if(e.key==='Escape')closeAllMenus()});
(function(){
  // English by default; only an explicit manual choice is remembered.
  let saved=null;try{saved=localStorage.getItem(LANG_KEY)}catch(e){}
  setLang((saved&&LANGS.some(l=>l.c===saved))?saved:'en',false);
})();
