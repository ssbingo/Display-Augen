// Appli web (une seule page, servie par web.h). Français ou anglais selon la langue du téléphone.
// Même appli pour toutes les créatures : le nom et la créature (renne, lapin…) se choisissent dans Réglages.
// Quatre onglets (Yeux, Nez, Horaires, Réglages) avec une barre en bas, comme une appli de téléphone.
#pragma once
static constexpr char PAGE_WEB[] PROGMEM = R"=====(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0b0f1e"><title>…</title>
<link rel="icon" href="/icone.svg" type="image/svg+xml"><link rel="apple-touch-icon" href="/icone.png">
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="GlowEyes"><meta name="application-name" content="GlowEyes">
<style>
:root{color-scheme:dark;--bg:#0b0f1e;--bg2:#1d1944;--card:rgba(255,255,255,.055);--card2:rgba(255,255,255,.09);--line:rgba(255,255,255,.09);
--txt:#f4f2fb;--dim:#9b99ba;--acc:#ff5a47;--acc2:#ffc65c;--ok:#4fd18b;--bad:#ff7a6b;--skin:#9a6440;
--e0:#d8a070;--e1:#8a4a20;--e2:#2c160a;--nose:#ff0c00;--nosef:#5a3a2a}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0}
body{color:var(--txt);font:16px/1.45 ui-rounded,"SF Pro Rounded",system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;min-height:100vh;
background:radial-gradient(1.5px 1.5px at 12% 14%,#fff9 50%,#0000),radial-gradient(1px 1px at 74% 7%,#fff7 50%,#0000),
radial-gradient(1.5px 1.5px at 88% 24%,#fff6 50%,#0000),radial-gradient(1px 1px at 28% 32%,#fff5 50%,#0000),
radial-gradient(1px 1px at 56% 18%,#fff6 50%,#0000),radial-gradient(1px 1px at 8% 44%,#fff4 50%,#0000),
radial-gradient(120% 60% at 50% 0,var(--bg2) 0,var(--bg) 78%) fixed var(--bg);
padding:max(10px,env(safe-area-inset-top)) 16px calc(96px + env(safe-area-inset-bottom))}
.wrap{max-width:460px;margin:auto}
svg.i{width:22px;height:22px;fill:none;stroke:currentColor;stroke-width:1.9;stroke-linecap:round;stroke-linejoin:round;flex:none}
/* en-tête */
header{display:flex;flex-direction:column;align-items:center;padding:4px 0 14px}
#logo{width:124px;height:124px;cursor:pointer;filter:drop-shadow(0 10px 26px rgba(0,0,0,.5));transition:transform .25s}
#logo:active{transform:scale(.94)}
#logo .lid{transform-box:fill-box;transform-origin:center;transform:scaleY(0);animation:bl 5s infinite}
#logo.blink .lid{animation:bl2 .35s}
@keyframes bl{0%,94%,100%{transform:scaleY(0)}97%{transform:scaleY(1)}}
@keyframes bl2{0%,100%{transform:scaleY(0)}45%{transform:scaleY(1)}}
h1{margin:4px 0 6px;font-size:30px;font-weight:700;letter-spacing:.2px}
.pill{display:inline-flex;align-items:center;gap:7px;font-size:13px;color:var(--dim);background:rgba(255,255,255,.06);
border:1px solid var(--line);border-radius:20px;padding:5px 12px}
.pill b{color:var(--txt);font-weight:600}
.dot{width:8px;height:8px;border-radius:50%;background:#6a6886;flex:none}.dot.ok{background:var(--ok);box-shadow:0 0 8px var(--ok)}
.dot.bad{background:var(--bad)}
.batt{display:inline-flex;align-items:center;gap:4px}.batt i{display:inline-block;width:18px;height:9px;border:1.5px solid currentColor;border-radius:3px;position:relative;padding:1px}
.batt i:after{content:"";position:absolute;right:-4px;top:2px;width:2px;height:3px;background:currentColor;border-radius:0 1px 1px 0}
.batt i u{display:block;height:100%;background:var(--ok);border-radius:1px}
/* onglets */
.tab{display:none;animation:in .28s ease}.tab.on{display:block}
@keyframes in{from{opacity:0;transform:translateY(8px)}to{opacity:1;transform:none}}
body.wait main{opacity:.35;pointer-events:none}
body.offline main{opacity:.45;pointer-events:none}
nav{position:fixed;left:50%;transform:translateX(-50%);bottom:max(12px,env(safe-area-inset-bottom));width:calc(100% - 28px);max-width:440px;
display:flex;gap:4px;padding:6px;border-radius:24px;background:rgba(20,22,44,.78);border:1px solid var(--line);
backdrop-filter:blur(18px) saturate(1.4);-webkit-backdrop-filter:blur(18px) saturate(1.4);box-shadow:0 12px 34px rgba(0,0,0,.45);z-index:5}
nav button{flex:1;display:flex;flex-direction:column;align-items:center;gap:2px;border:0;background:none;color:var(--dim);
font:inherit;font-size:11px;padding:7px 0 5px;border-radius:18px;cursor:pointer;transition:.2s}
nav button.on{color:var(--txt);background:rgba(255,255,255,.1)}
nav button.on svg{color:var(--acc)}
/* cartes */
.card{background:var(--card);border:1px solid var(--line);border-radius:24px;padding:16px;margin-bottom:12px}
.top{display:flex;align-items:center;gap:12px}
.top .ic{width:42px;height:42px;border-radius:14px;display:grid;place-items:center;background:rgba(255,255,255,.07);color:var(--acc2)}
.top h2{margin:0;font-size:19px;line-height:1.2}.top small{display:block;color:var(--dim);font-size:13px}
.top>div{flex:1;min-width:0}
.body{transition:opacity .25s}.body.off{opacity:.3;pointer-events:none}
.lbl{color:var(--dim);font-size:12.5px;font-weight:600;letter-spacing:.6px;text-transform:uppercase;margin:20px 2px 10px;display:flex;justify-content:space-between;align-items:baseline}
.lbl b{color:var(--txt);font-weight:600;text-transform:none;letter-spacing:0;font-size:14px}
.tog{position:relative;width:54px;height:32px;flex:none}
.tog input{opacity:0;width:0;height:0;position:absolute}
.tog span{position:absolute;inset:0;background:#3a3858;border-radius:32px;transition:.25s;cursor:pointer}
.tog span:before{content:"";position:absolute;width:26px;height:26px;left:3px;top:3px;background:#fff;border-radius:50%;transition:.25s cubic-bezier(.3,1.4,.6,1);box-shadow:0 2px 6px rgba(0,0,0,.35)}
.tog input:checked+span{background:var(--ok)}
.tog input:checked+span:before{transform:translateX(22px)}
/* pastilles de couleur */
.grid{display:grid;grid-template-columns:repeat(5,1fr);gap:12px 8px}
.tile{display:flex;flex-direction:column;align-items:center;gap:5px;border:0;background:none;color:var(--dim);font:inherit;font-size:11.5px;padding:0;cursor:pointer;position:relative}
.tile small{font-size:11.5px;white-space:nowrap}
.tile.on small{color:var(--txt);font-weight:600}
.sw{width:100%;max-width:54px;aspect-ratio:1;border-radius:50%;position:relative;box-shadow:inset 0 0 0 1px rgba(255,255,255,.12);transition:transform .18s,box-shadow .18s}
.tile:active .sw{transform:scale(.9)}
.tile.on .sw{box-shadow:0 0 0 2.5px var(--bg),0 0 0 4.5px #fff,0 0 18px rgba(255,255,255,.25)}
.iris{background:radial-gradient(circle at 63% 33%,#fff 0 9%,#fff0 10%),radial-gradient(circle,#0a0a12 0 25%,#0000 27%),
radial-gradient(circle,var(--c1) 22%,var(--c2) 60%,var(--c3) 98%)}
.arc{overflow:hidden;background:none}
.arc:before{content:"";position:absolute;inset:0;border-radius:50%;background:conic-gradient(#ff3b3b,#ffb02e,#f5ef3a,#3be06a,#2ec8ff,#5b5bff,#d84cff,#ff3b3b);animation:spin 6s linear infinite}
.arc:after{content:"";position:absolute;inset:0;border-radius:50%;background:radial-gradient(circle at 63% 33%,#fff 0 9%,#fff0 10%),radial-gradient(circle,#0a0a12 0 25%,#0000 27%),radial-gradient(circle,#0000 55%,#0005)}
@keyframes spin{to{transform:rotate(1turn)}}
.badge{position:absolute;right:-3px;bottom:-3px;width:22px;height:22px;border-radius:50%;background:#2a2850;border:2px solid var(--bg);display:grid;place-items:center;color:#fff}
.badge svg{width:12px;height:12px;stroke-width:2.4}
.tile input[type=color]{position:absolute;opacity:0;inset:0;width:100%;height:100%;cursor:pointer}
.glow{box-shadow:0 0 14px -2px var(--g),inset 0 0 0 1px rgba(255,255,255,.18)}
/* styles d'yeux */
.styles{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.styles button{border:1.5px solid var(--line);background:rgba(0,0,0,.18);border-radius:18px;padding:12px 4px 9px;color:var(--dim);font:inherit;font-size:13.5px;
display:flex;flex-direction:column;align-items:center;gap:7px;cursor:pointer;transition:.2s}
.styles button svg{width:62px;height:62px;filter:drop-shadow(0 4px 10px rgba(0,0,0,.4))}
.styles button.on{border-color:var(--acc);color:var(--txt);font-weight:600;background:rgba(255,255,255,.07);box-shadow:0 0 22px -8px var(--acc)}
/* choix à segments */
.seg{display:flex;background:rgba(0,0,0,.25);border-radius:16px;padding:4px;gap:4px}
.seg button{flex:1;border:0;background:none;color:var(--dim);border-radius:12px;padding:9px 4px;font:inherit;font-size:14.5px;cursor:pointer;
display:flex;align-items:center;justify-content:center;gap:6px;transition:.2s}
.seg button svg{width:18px;height:18px}
.seg button.on{background:var(--acc);color:#fff;font-weight:600;box-shadow:0 4px 14px -4px var(--acc)}
/* curseurs */
.sl{display:flex;align-items:center;gap:10px;color:var(--dim)}
.sl svg{width:18px;height:18px}.sl span:last-child svg{width:24px;height:24px}
[data-i]{display:inline-flex}
input[type=range]{-webkit-appearance:none;appearance:none;flex:1;height:30px;background:none;margin:0;--p:50%}
input[type=range]::-webkit-slider-runnable-track{height:8px;border-radius:8px;background:linear-gradient(90deg,var(--acc2),var(--acc)) 0/var(--p) 100% no-repeat,rgba(255,255,255,.12)}
input[type=range]::-moz-range-track{height:8px;border-radius:8px;background:linear-gradient(90deg,var(--acc2),var(--acc)) 0/var(--p) 100% no-repeat,rgba(255,255,255,.12)}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:26px;height:26px;margin-top:-9px;border-radius:50%;background:#fff;box-shadow:0 2px 8px rgba(0,0,0,.4)}
input[type=range]::-moz-range-thumb{width:26px;height:26px;border:0;border-radius:50%;background:#fff;box-shadow:0 2px 8px rgba(0,0,0,.4)}
/* boutons */
.acts{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:4px}
.act{display:flex;align-items:center;justify-content:center;gap:9px;background:var(--card);border:1px solid var(--line);color:var(--txt);border-radius:18px;
padding:15px 8px;font:inherit;font-size:15px;font-weight:600;cursor:pointer;transition:.15s}
.act svg{color:var(--acc2)}
.act:active,.btn:active{transform:scale(.96)}
.btns{display:flex;gap:10px;margin-top:16px}
.btn{flex:1;background:rgba(255,255,255,.08);color:var(--txt);border:1px solid var(--line);border-radius:14px;padding:12px 8px;font:inherit;font-size:15px;cursor:pointer;
text-align:center;display:flex;align-items:center;justify-content:center;gap:7px;transition:.15s}
.btn.main{background:linear-gradient(135deg,var(--acc),color-mix(in srgb,var(--acc) 70%,var(--acc2)));border-color:transparent;color:#fff;font-weight:600;box-shadow:0 6px 18px -8px var(--acc)}
.btn:disabled{opacity:.4;pointer-events:none}
.chips{display:flex;flex-wrap:wrap;gap:8px}
.chip{display:flex;align-items:center;gap:8px;background:rgba(255,255,255,.07);border:1px solid var(--line);color:var(--txt);border-radius:20px;padding:8px 14px 8px 10px;font:inherit;font-size:14px;cursor:pointer;transition:.2s}
.chip.on{background:rgba(255,255,255,.14);border-color:var(--acc);box-shadow:0 0 16px -6px var(--acc)}
.fx{width:12px;height:12px;border-radius:50%;background:var(--nose);box-shadow:0 0 8px var(--nose)}
.fx-pulsation{animation:pu 1.8s ease-in-out infinite}.fx-clignote{animation:bk .9s steps(1) infinite}.fx-scintille{animation:fl .5s infinite}
.fx-arc-en-ciel{background:conic-gradient(#f33,#fb2,#ef3,#3e6,#2cf,#55f,#d4f,#f33);box-shadow:none;animation:spin 2s linear infinite}
@keyframes pu{50%{opacity:.25}}@keyframes bk{50%{opacity:.08}}@keyframes fl{0%{opacity:1}20%{opacity:.6}40%{opacity:.95}60%{opacity:.7}80%{opacity:1}}
.note{font-size:13.5px;color:var(--dim);margin-top:10px;line-height:1.5}
.note b{color:var(--txt);font-weight:600}
input[type=text],input[type=password],input[type=number],input[type=time],select{width:100%;background:rgba(0,0,0,.3);color:var(--txt);
border:1px solid var(--line);border-radius:12px;padding:11px 12px;font:inherit;font-size:15px;outline:none;transition:border-color .2s}
input:focus,select:focus{border-color:var(--acc)}
.f{margin-top:12px}.f label{display:block;font-size:13px;color:var(--dim);margin-bottom:5px}
.two{display:flex;gap:10px}.two>*{flex:1;min-width:0}
.pl{background:rgba(0,0,0,.2);border:1px solid var(--line);border-radius:18px;padding:12px;margin-top:12px}
.days{display:flex;gap:5px;margin-bottom:10px}
.days button{flex:1;aspect-ratio:1;max-height:40px;border-radius:50%;border:1px solid var(--line);background:rgba(255,255,255,.05);color:var(--dim);font:inherit;font-size:13px;font-weight:600;cursor:pointer;padding:0}
.days button.on{background:var(--ok);border-color:var(--ok);color:#06210f}
.del{display:flex;align-items:center;gap:5px;background:none;border:none;color:var(--bad);font:inherit;font-size:13px;padding:10px 0 0;cursor:pointer}
.del svg{width:15px;height:15px}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px}
.ver{display:flex;align-items:baseline;gap:8px;margin-top:14px}.ver b{font-size:26px;font-weight:700}.ver span{color:var(--dim);font-size:13px}
.ok{color:var(--ok)}.new{color:var(--acc2)}
.chg{background:rgba(0,0,0,.22);border-radius:14px;padding:10px 12px;margin-top:10px;font-size:13.5px;color:var(--dim);white-space:pre-line}
.link{display:inline-flex;align-items:center;gap:6px;color:var(--dim);font-size:13px;margin-top:14px;cursor:pointer;position:relative}
.link input{position:absolute;inset:0;opacity:0;cursor:pointer}
.bar{height:8px;background:rgba(255,255,255,.1);border-radius:8px;overflow:hidden;margin-top:12px;display:none}
.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,var(--acc2),var(--ok));transition:width .3s}
.bar.ind i{width:35%;animation:ind 1.3s ease-in-out infinite}
@keyframes ind{0%{transform:translateX(-100%)}100%{transform:translateX(290%)}}
details>summary{list-style:none;cursor:pointer}
details>summary::-webkit-details-marker{display:none}
details .chev{transition:transform .25s;color:var(--dim)}details[open] .chev{transform:rotate(90deg)}
#toast{position:fixed;left:50%;bottom:calc(92px + env(safe-area-inset-bottom));transform:translate(-50%,20px);opacity:0;pointer-events:none;
background:rgba(30,32,60,.95);border:1px solid var(--line);color:var(--txt);padding:10px 16px;border-radius:16px;font-size:14px;
box-shadow:0 10px 30px rgba(0,0,0,.45);transition:.3s;max-width:calc(100% - 40px);text-align:center;z-index:6;display:flex;gap:8px;align-items:center}
#toast.show{opacity:1;transform:translate(-50%,0)}#toast.bad{border-color:var(--bad)}
footer{text-align:center;color:var(--dim);font-size:12px;margin:18px 0 4px}footer .v{opacity:.6}footer a{color:var(--acc2);text-decoration:none;font-weight:600}.credit{margin-top:6px;line-height:1.6}
/* DA: Einrichtungsseite (WLAN über den Hotspot) */
#setup{display:none}body.setup #setup{display:block}body.setup main,body.setup nav{display:none}
#setup .note a{color:var(--acc2)}#setup b{color:var(--txt)}#setup .big{font-size:15px;color:var(--txt);line-height:1.55}
</style></head><body class="wait"><div class="wrap">
<header>
<svg id="logo" viewBox="0 0 120 120"></svg>
<h1 id="name">GlowEyes</h1><div class="pill" id="status"><span class="dot"></span>…</div>
</header>
<!-- DA: Einrichtungsseite, solange kein Heim-WLAN eingerichtet ist (da_wlan.h) -->
<section id="setup"><div class="card">
<div class="top"><span class="ic" data-i="wifi"></span><div><h2 id="suT"></h2></div></div>
<div id="suForm">
<div class="note big" id="suIntro"></div>
<div class="f"><label id="suNetL"></label><select id="suList"></select></div>
<div class="f" id="suOtherF" hidden><label id="suOtherL"></label><input type="text" id="suOther" autocomplete="off"></div>
<div class="f"><label id="suPassL"></label><input type="password" id="suPass" autocomplete="new-password"></div>
<div class="btns"><button class="btn" id="suScan"></button><button class="btn main" id="suGo"></button></div>
<div class="note"><a href="#" id="suSkip"></a></div>
</div>
<div id="suMsg" hidden><div class="note big" id="suText"></div><div class="btns" id="suBtns"></div></div>
</div></section>
<main>
<section class="tab" id="t0">
<div class="card">
<div class="top"><span class="ic" data-i="eye"></span><div><h2 data-t="eyes"></h2><small id="eyesSub"></small></div>
<label class="tog"><input type="checkbox" id="eyesOn"><span></span></label></div>
<div class="body" id="eyesBody">
<div class="lbl"><span data-t="color"></span><b id="tintName"></b></div>
<div class="grid" id="tints"></div>
<div class="lbl"><span data-t="styleL"></span></div>
<div class="styles" id="styles"></div>
<div class="lbl"><span data-t="mood"></span></div>
<div class="seg" id="moods"></div>
<div class="lbl"><span data-t="bright"></span><b id="eyesLumV"></b></div>
<div class="sl"><span data-i="sun"></span><input type="range" id="eyesLum" min="8" max="255"><span data-i="sun"></span></div>
</div></div>
<div class="acts" id="eyesActs"><button class="act" id="blink"><span data-i="blink"></span><span data-t="blink"></span></button>
<button class="act" id="wink"><span data-i="wink"></span><span data-t="wink"></span></button>
<button class="act" id="roll"><span data-i="roll"></span><span data-t="roll"></span></button>
<button class="act" id="nod"><span data-i="nod"></span><span data-t="nod"></span></button></div><!-- DA: Augenrollen, Nicken -->
</section>

<section class="tab" id="t1">
<div class="card">
<div class="top"><span class="ic" data-i="nose"></span><div><h2 data-t="nose"></h2><small id="noseSub"></small></div>
<label class="tog"><input type="checkbox" id="noseOn"><span></span></label></div>
<div class="body" id="noseBody">
<div class="lbl"><span data-t="color"></span></div>
<div class="grid" id="noseCols"></div>
<div class="lbl"><span data-t="effect"></span></div>
<div class="chips" id="fx"></div>
<div class="lbl"><span data-t="bright"></span><b id="noseLumV"></b></div>
<div class="sl"><span data-i="sun"></span><input type="range" id="noseLum" min="1" max="255"><span data-i="sun"></span></div>
</div></div>
</section>

<section class="tab" id="t2">
<div class="card">
<div class="top"><span class="ic" data-i="clock"></span><div><h2 data-t="prog"></h2><small id="clock"></small></div>
<label class="tog"><input type="checkbox" id="progOn"><span></span></label></div>
<div class="note" data-t="progOn"></div>
<div class="note" id="progNow"></div>
<div id="plages"></div>
<div class="btns"><button class="btn" id="plAdd"><span data-i="plus"></span><span data-t="add"></span></button>
<button class="btn main" id="progSave" data-t="save"></button></div>
</div>
<div class="card">
<div class="top"><span class="ic" data-i="globe"></span><div><h2 data-t="tz"></h2></div></div>
<div class="f"><select id="tz"></select></div>
</div>
</section>

<section class="tab" id="t3">
<div class="card">
<div class="top"><span class="ic" data-i="globe"></span><div><h2>Langue · Language</h2></div></div>
<div class="seg" id="lang"><button data-l="de">Deutsch</button><button data-l="en">English</button><button data-l="fr">Français</button></div>
</div>

<div class="card">
<div class="top"><span class="ic" data-i="paw"></span><div><h2 data-t="who"></h2></div></div>
<!-- DA: Figurenprofil statt Kreaturenwahl -->
<div class="f"><label data-t="nomL"></label><div class="two"><input type="text" id="nomIn" maxlength="24" autocomplete="off" style="flex:3">
<button class="btn main" id="whoSave" data-t="saveRestart" style="margin:0"></button></div></div>
<div class="f"><label id="figStL"></label><div class="seg" id="figSt"></div><div class="note" id="figStN"></div></div>
<div class="f"><label id="figLidL"></label><div class="grid" id="figLid"></div></div>
<div class="top" style="margin-top:14px"><div><h2 id="figBrL" style="font-size:16px"></h2><small id="figBrN"></small></div><label class="tog"><input type="checkbox" id="figBr"><span></span></label></div>
</div>

<div class="card">
<div class="top"><span class="ic" data-i="dl"></span><div><h2 data-t="upd"></h2></div></div>
<div class="ver"><b id="verNum"></b><span id="verState"></span></div>
<div id="updState"></div>
<div class="btns"><button class="btn main" id="updBtn"></button></div>
<label class="link"><span data-i="file"></span><span data-t="upload"></span><input type="file" id="maj" accept=".bin"></label>
<div class="bar" id="bar"><i></i></div>
</div>

<div class="card">
<div class="top"><span class="ic" data-i="wifi"></span><div><h2 data-t="wifi"></h2></div></div>
<div class="note" id="netState"></div>
<div class="f"><label data-t="ssid"></label><div class="two"><input type="text" id="ssid" list="ssids" autocomplete="off" style="flex:3">
<button class="btn" id="scan" style="margin:0"><span data-i="search"></span></button></div><datalist id="ssids"></datalist></div>
<div class="f"><label data-t="pass"></label><input type="password" id="wpass" autocomplete="new-password"></div>
<div class="btns"><button class="btn" id="netForget" data-t="forget"></button><button class="btn main" id="netSave" data-t="saveRestart"></button></div>
<div class="note" id="netNote"></div>
</div>

<div class="card">
<div class="top"><span class="ic" data-i="bat"></span><div><h2 data-t="batExt"></h2></div>
<label class="tog"><input type="checkbox" id="batExt"><span></span></label></div>
<div class="note" id="batHint"></div>
</div>

<!-- DA: Bewegungsmelder und Akkumessung (da_sensoren.h), nur wenn die Platine die Pins vorsieht -->
<div class="card" id="sensCard" style="display:none">
<div class="top"><span class="ic" data-i="eye"></span><div><h2 id="sensT"></h2></div></div>
<div class="top" id="pirRow" style="margin-top:6px"><div><h2 id="pirL" style="font-size:16px"></h2><small id="pirN"></small></div><label class="tog"><input type="checkbox" id="pirOn"><span></span></label></div>
<div class="top" id="akkuRow" style="margin-top:14px"><div><h2 id="akkuL" style="font-size:16px"></h2><small id="akkuN"></small></div><label class="tog"><input type="checkbox" id="akkuOn"><span></span></label></div>
</div>

<!-- DA: Ton bei Bewegung über den DFPlayer Mini (da_ton.h), nur wenn die Platine ihn vorsieht -->
<div class="card" id="tonCard" style="display:none">
<div class="top"><span class="ic" data-i="vol"></span><div><h2 id="tonT"></h2><small id="tonN"></small></div><label class="tog"><input type="checkbox" id="tonOn"><span></span></label></div>
<div class="f" style="margin-top:12px"><label id="tonGesL"></label><div class="seg" id="tonGes"></div><small id="tonGesN" style="display:block;margin-top:6px;color:var(--dim)"></small></div>
<div class="f" style="margin-top:12px"><label id="tonModL"></label><div class="seg" id="tonMod"></div></div>
<div class="two"><div class="f" id="tonNrF"><label id="tonNrL"></label><input type="number" id="tonNr" min="1" max="255"></div>
<div class="f"><label id="tonAnzL"></label><input type="number" id="tonAnz" min="1" max="255"></div>
<div class="f"><label id="tonPauL"></label><input type="number" id="tonPau" min="0" max="600"></div></div>
<div class="lbl"><span id="tonVolL"></span><b id="tonVolV"></b></div>
<div class="sl"><span data-i="vol"></span><input type="range" id="tonVol" min="0" max="30"><span data-i="vol"></span></div>
<div class="btns"><button class="btn" id="tonTest"></button></div>
<div class="note" id="tonSd"></div>
</div>

<details class="card"><summary class="top"><span class="ic" data-i="home"></span><div><h2>Home Assistant · ioBroker</h2><!-- DA: ioBroker --><small id="haSub"></small></div><span class="chev" data-i="chev"></span></summary>
<div class="two"><div class="f" style="flex:3"><label data-t="host"></label><input type="text" id="mhost" placeholder="192.168.1.10"></div>
<div class="f"><label>Port</label><input type="number" id="mport"></div></div>
<div class="two"><div class="f"><label data-t="user"></label><input type="text" id="muser" autocomplete="off"></div>
<div class="f"><label data-t="pass"></label><input type="password" id="mpass" autocomplete="new-password"></div></div>
<div class="btns"><button class="btn main" id="mqSave" data-t="saveRestart"></button></div>
<div class="note" data-t="haNote"></div>
<!-- DA: ioBroker-Themen (da_iobroker.h) -->
<div class="top" style="margin-top:14px"><div><h2 id="iobL" style="font-size:16px"></h2><small id="iobN"></small></div><label class="tog"><input type="checkbox" id="iobOn"><span></span></label></div>
</details>
<footer><div class="v" id="foot"></div><div class="credit"><span data-t="by"></span> <a href="https://3dprintmyidea.fr" target="_blank" rel="noopener">3DPrint My Idea</a><br><a href="https://makerworld.com/en/@3DPrintMyIDea" target="_blank" rel="noopener" data-t="mwLike"></a></div></footer>
</section>
</main>
</div>
<nav id="nav"></nav>
<div id="toast"></div>
<script>
// DA: Sprache der App: Standard Deutsch, Englisch und Französisch wählbar (localStorage 'lang')
const LG=['de','en','fr'].includes(localStorage.getItem('lang'))?localStorage.getItem('lang'):'de',FR=LG=='fr',DP=FR?' : ':': '; /* DA: Doppelpunkt je Sprache (fr mit Leerzeichen davor) */
const T_FR={eyes:'Yeux',nose:'Nez',color:'Couleur',bright:'Luminosité',blink:'Cligner',wink:"Clin d'œil",roll:'Rouler des yeux',nod:'Hocher la tête',effect:'Effet',custom:'Perso',rainbow:'Arc-en-ciel',
mood:'Caractère',styleL:'Style',stl:{'réaliste':'Réaliste',manga:'Manga',chibi:'Chibi'},who:'Figurine et nom',crea:'Figurine',nomL:'Nom (et WiFi)',wifi:'WiFi de la maison',
crs:{renne:'Renne',lapin:'Lapin'},on:'Connecté',off:'Hors ligne',lit:'Allumés',unlit:'Éteints',litN:'Allumé',unlitN:'Éteint',
tabs:['Yeux','Nez','Horaires','Réglages'],prog:"Heures d'allumage",progOn:"Allumé pendant les plages ci-dessous, éteint en dehors. Entre deux, tu peux toujours l'allumer ou l'éteindre à la main.",
nowOn:'En ce moment : dans une plage, allumé',nowOff:'En ce moment : hors plage, éteint',progOff:"Programmation coupée : allumage et extinction à la main seulement.",progNone:'Aucune plage : ajoute-en une pour programmer.',add:'Ajouter',tz:'Fuseau horaire',
by:'Créé par',mwLike:'♥ Suivre et liker sur MakerWorld',save:'Enregistrer',saved:'Enregistré',from:'Allumé de',to:'jusqu\'à',del:'Supprimer',clock:'Il est ',unknown:'Heure inconnue',
days:['L','M','M','J','V','S','D'],ssid:'Nom du WiFi',pass:'Mot de passe',
host:'Adresse de Home Assistant (MQTT)',user:'Utilisateur',forget:'Oublier',saveRestart:'Enregistrer',
netNote:"Avec le WiFi de la maison : heure exacte, mises à jour et Home Assistant. Le WiFi {n} s'éteint ensuite et ne revient que si le WiFi de la maison reste injoignable.",
haNote:'Les commandes apparaissent toutes seules dans Home Assistant (intégration MQTT).',
kept:'inchangé',netOk:'Connecté à',netNo:'Pas de WiFi maison',netTry:'Connexion à',mqttOk:'Connecté',mqttNo:'Non connecté',mqttNone:'Non configuré',
restart:'{C} redémarre…',upd:'Mise à jour',check:'Rechercher une mise à jour',install:'Installer la version ',upload:'Installer un fichier .bin',
uptodate:'À jour',avail:'Nouvelle version',needNet:'Il faut le WiFi de la maison pour chercher les mises à jour.',
updating:"Mise à jour en cours, suis l'avancement sur les yeux…",done:'Mis à jour, redémarrage…',fail:'Échec : ',
batExt:'Sur batterie externe',batHint:'Garde {c} toujours éveillé, sinon la batterie se coupe toute seule.',
moods:{calme:'Calme',normal:'Normal',vif:'Vif'},
cr:{renne:['le renne','Le renne'],lapin:['le lapin','Le lapin']}}
,T_EN={eyes:'Eyes',nose:'Nose',color:'Colour',bright:'Brightness',blink:'Blink',wink:'Wink',roll:'Roll eyes',nod:'Nod',effect:'Effect',custom:'Custom',rainbow:'Rainbow',
mood:'Mood',styleL:'Style',stl:{'réaliste':'Realistic',manga:'Manga',chibi:'Chibi'},who:'Figure and name',crea:'Figure',nomL:'Name (and WiFi)',wifi:'Home WiFi',
crs:{renne:'Reindeer',lapin:'Bunny'},on:'Connected',off:'Offline',lit:'On',unlit:'Off',litN:'On',unlitN:'Off',
tabs:['Eyes','Nose','Schedule','Settings'],prog:'On hours',progOn:'On during the time slots below, off the rest of the time. In between, you can still switch it on or off by hand.',
nowOn:'Right now: inside a slot, on',nowOff:'Right now: outside the slots, off',progOff:'Schedule off: switched on and off by hand only.',progNone:'No time slot yet: add one to set a schedule.',add:'Add',tz:'Time zone',
by:'Made by',mwLike:'♥ Follow and like on MakerWorld',save:'Save',saved:'Saved',from:'On from',to:'until',del:'Remove',clock:'It is ',unknown:'Time unknown',
days:['M','T','W','T','F','S','S'],ssid:'WiFi name',pass:'Password',
host:'Home Assistant address (MQTT)',user:'User',forget:'Forget',saveRestart:'Save',
netNote:'With home WiFi: exact time, updates and Home Assistant. The {n} WiFi then switches off and only comes back if home WiFi stays unreachable.',
haNote:'Controls show up in Home Assistant by themselves (MQTT integration).',
kept:'unchanged',netOk:'Connected to',netNo:'No home WiFi',netTry:'Connecting to',mqttOk:'Connected',mqttNo:'Not connected',mqttNone:'Not set up',
restart:'{C} is restarting…',upd:'Update',check:'Check for updates',install:'Install version ',upload:'Install a .bin file',
uptodate:'Up to date',avail:'New version',needNet:'Home WiFi is needed to look for updates.',
updating:'Updating, watch the progress on the eyes…',done:'Updated, restarting…',fail:'Failed: ',
batExt:'On a power bank',batHint:'Keeps {c} awake, otherwise the power bank switches itself off.',
moods:{calme:'Calm',normal:'Normal',vif:'Lively'},
cr:{renne:['the reindeer','The reindeer'],lapin:['the bunny','The bunny']}};
// DA: deutsche Texte
const T_DE={eyes:'Augen',nose:'Nase',color:'Farbe',bright:'Helligkeit',blink:'Blinzeln',wink:'Zwinkern',roll:'Augen rollen',nod:'Nicken',effect:'Effekt',custom:'Eigene',rainbow:'Regenbogen',
mood:'Charakter',styleL:'Stil',stl:{'réaliste':'Realistisch',manga:'Manga',chibi:'Chibi'},who:'Figur und Name',crea:'Figur',nomL:'Name (und WLAN)',wifi:'Heim-WLAN',
crs:{renne:'Rentier',lapin:'Hase'},on:'Verbunden',off:'Offline',lit:'An',unlit:'Aus',litN:'An',unlitN:'Aus',
tabs:['Augen','Nase','Zeitplan','Einstellungen'],prog:'Einschaltzeiten',progOn:'An während der Zeitfenster unten, sonst aus. Dazwischen kannst du jederzeit von Hand ein- oder ausschalten.',
nowOn:'Gerade: im Zeitfenster, an',nowOff:'Gerade: außerhalb der Zeitfenster, aus',progOff:'Zeitplan aus: nur Ein- und Ausschalten von Hand.',progNone:'Noch kein Zeitfenster: füge eins hinzu.',add:'Hinzufügen',tz:'Zeitzone',
by:'Gemacht von',mwLike:'♥ Auf MakerWorld folgen und liken',save:'Speichern',saved:'Gespeichert',from:'An ab',to:'bis',del:'Entfernen',clock:'Es ist ',unknown:'Uhrzeit unbekannt',
days:['M','D','M','D','F','S','S'],ssid:'WLAN-Name',pass:'Passwort',
host:'Adresse von Home Assistant (MQTT)',user:'Benutzer',forget:'Vergessen',saveRestart:'Speichern',
netNote:'Mit dem Heim-WLAN: genaue Uhrzeit, Updates und Home Assistant. Der Hotspot {n} geht danach aus und kommt nur zurück, wenn das WLAN länger nicht erreichbar ist.',
haNote:'Die Steuerungen erscheinen von selbst in Home Assistant (MQTT-Integration).',
kept:'unverändert',netOk:'Verbunden mit',netNo:'Kein Heim-WLAN',netTry:'Verbinde mit',mqttOk:'Verbunden',mqttNo:'Nicht verbunden',mqttNone:'Nicht eingerichtet',
restart:'{C} startet neu…',upd:'Update',check:'Nach Updates suchen',install:'Version installieren: ',upload:'.bin-Datei installieren',
uptodate:'Aktuell',avail:'Neue Version',needNet:'Für Updates wird das Heim-WLAN gebraucht.',
updating:'Update läuft, den Fortschritt zeigen die Augen…',done:'Aktualisiert, Neustart…',fail:'Fehler: ',
batExt:'An einer Powerbank',batHint:'Hält {c} immer wach, sonst schaltet sich die Powerbank von selbst ab.',
moods:{calme:'Ruhig',normal:'Normal',vif:'Lebhaft'},
cr:{renne:['das Rentier','Das Rentier'],lapin:['der Hase','Der Hase']}};
const T={de:T_DE,en:T_EN,fr:T_FR}[LG];
const EN={brun:'brown',noisette:'hazel',vert:'green',bleu:'blue',gris:'grey',violet:'violet',rose:'pink',or:'gold',noir:'black',personnalisée:'custom',
fixe:'steady',pulsation:'pulse',clignote:'blink',scintille:'flicker','arc-en-ciel':'rainbow'};
const DE={brun:'braun',noisette:'haselnuss',vert:'grün',bleu:'blau',gris:'grau',violet:'violett',rose:'rosa',or:'gold',noir:'schwarz',personnalisée:'eigene',
fixe:'fest',pulsation:'pulsieren',clignote:'blinken',scintille:'flackern','arc-en-ciel':'Regenbogen'};   // DA
const nm=s=>FR?s:((LG=='de'?DE:EN)[s]||s),cap=s=>s.charAt(0).toUpperCase()+s.slice(1);
// icônes (traits 24 x 24)
const IC={/* DA: Lautsprecher für die Ton-Karte */vol:'<path d="M4 9v6h4l5 4V5L8 9z"/><path d="M16.5 8.5a5 5 0 0 1 0 7M19 6a8.5 8.5 0 0 1 0 12"/>',
eye:'<path d="M2 12s3.6-7 10-7 10 7 10 7-3.6 7-10 7S2 12 2 12z"/><circle cx="12" cy="12" r="3"/>',
nose:'<circle cx="12" cy="12" r="4"/><path d="M12 2.5v2M12 19.5v2M2.5 12h2M19.5 12h2M5.3 5.3l1.4 1.4M17.3 17.3l1.4 1.4M5.3 18.7l1.4-1.4M17.3 6.7l1.4-1.4"/>',
clock:'<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3.2 2"/>',
gear:'<path d="M4 7h9M17 7h3M4 17h3M11 17h9"/><circle cx="15" cy="7" r="2.2"/><circle cx="9" cy="17" r="2.2"/>',
sun:'<circle cx="12" cy="12" r="4"/><path d="M12 2.5v2M12 19.5v2M2.5 12h2M19.5 12h2M5.3 5.3l1.4 1.4M17.3 17.3l1.4 1.4M5.3 18.7l1.4-1.4M17.3 6.7l1.4-1.4"/>',
blink:'<path d="M3 11c2.6 3.2 5.6 4.8 9 4.8s6.4-1.6 9-4.8M6.2 14.6 4.6 17M12 15.8v2.8M17.8 14.6l1.6 2.4"/>',
roll:'<circle cx="12" cy="12" r="9"/><path d="M7 11.5a5 5 0 0 1 9.6-2"/><path d="M17.2 6.6l-.6 2.9-2.9-.7"/><circle cx="12" cy="15" r="1.7"/>',/* DA: Augenrollen */
nod:'<circle cx="12" cy="12" r="9"/><circle cx="12" cy="12" r="2"/><path d="M12 4.8v3M10.4 6.4L12 4.8l1.6 1.6M12 16.2v3M10.4 17.6l1.6 1.6 1.6-1.6"/>',/* DA: Nicken */
wink:'<circle cx="12" cy="12" r="9"/><path d="M7.5 10.2c.8-.8 2-.8 2.8 0M15 9v2M8.3 14.6c1 1.3 2.3 2 3.7 2s2.7-.7 3.7-2"/>',
plus:'<path d="M12 5v14M5 12h14"/>',trash:'<path d="M4 7h16M10 11v6M14 11v6M6 7l1 13h10l1-13M9 7V4h6v3"/>',
globe:'<circle cx="12" cy="12" r="9"/><path d="M3 12h18M12 3c2.6 2.6 3.8 5.6 3.8 9s-1.2 6.4-3.8 9c-2.6-2.6-3.8-5.6-3.8-9S9.4 5.6 12 3z"/>',
paw:'<circle cx="7" cy="9" r="1.8"/><circle cx="11" cy="5.6" r="1.8"/><circle cx="15.5" cy="6.4" r="1.8"/><circle cx="18" cy="10.6" r="1.8"/><path d="M8.6 18.4c-1.6-.4-1.8-2.6-.4-4.2 1.6-1.8 2.8-3.2 4.6-3.2s3.2 1.6 4.4 3.4c1 1.6.6 3.6-1 4-1.4.3-2.2-.6-3.6-.6s-2.4 1-4 .6z"/>',
dl:'<path d="M12 4v11M7 10.5l5 5 5-5M5 20h14"/>',file:'<path d="M14 3H7a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h10a2 2 0 0 0 2-2V8z"/><path d="M14 3v5h5M12 11v6M9.5 14.5 12 17l2.5-2.5"/>',
wifi:'<path d="M2.5 9a14 14 0 0 1 19 0M5.5 12.5a9.5 9.5 0 0 1 13 0M8.6 15.8a5 5 0 0 1 6.8 0"/><circle cx="12" cy="19" r="1" fill="currentColor"/>',
search:'<circle cx="11" cy="11" r="6.5"/><path d="m16 16 4.5 4.5"/>',bat:'<rect x="3" y="7" width="16" height="10" rx="2.5"/><path d="M21.5 10.5v3M7 10.5v3M10.5 10.5v3"/>',
home:'<path d="M3.5 11 12 4l8.5 7M6 9.5V20h12V9.5"/><path d="M10 20v-5h4v5"/>',chev:'<path d="m9 6 6 6-6 6"/>',
pipette:'<path d="m14 6 4 4M4 20l1-4L15.5 5.5a2.1 2.1 0 0 1 3 3L8 19z"/>',
calme:'<path d="M3 13c3-3.5 6-3.5 9 0s6 3.5 9 0"/>',normal:'<path d="M3 13c2-5 4-5 6 0s4 5 6 0 4-5 6 0"/>',vif:'<path d="m3 14 3-6 3 8 3-10 3 10 3-8 3 6"/>'};
const svg=(n,c)=>`<svg class="i${c?' '+c:''}" viewBox="0 0 24 24">${IC[n]}</svg>`;
document.querySelectorAll('[data-i]').forEach(e=>e.innerHTML=svg(e.dataset.i));
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=T[e.dataset.t]);
const NOSE=[[255,12,0],[255,90,0],[255,190,90],[0,220,40],[0,90,255],[255,0,140],[150,0,255]];
const TZ=[['Europe (Paris, Bruxelles, Berlin…)','CET-1CEST,M3.5.0,M10.5.0/3'],['UK, Ireland, Portugal','GMT0BST,M3.5.0/1,M10.5.0'],
['Europe East (Athens, Helsinki)','EET-2EEST,M3.5.0/3,M10.5.0/4'],['US / Canada Eastern','EST5EDT,M3.2.0,M11.1.0'],
['US / Canada Central','CST6CDT,M3.2.0,M11.1.0'],['US / Canada Mountain','MST7MDT,M3.2.0,M11.1.0'],['US / Canada Pacific','PST8PDT,M3.2.0,M11.1.0'],
['Australia East (Sydney)','AEST-10AEDT,M10.1.0,M4.1.0/3'],['Réunion','<+04>-4'],['Guadeloupe, Martinique','AST4'],
['Nouvelle-Calédonie','<+11>-11'],['Polynésie (Tahiti)','<-10>10'],['UTC','UTC0']];
const $=id=>document.getElementById(id);
let S=null,busy=0,PL=null,plDirty=false,CR=['',''],arcT=null;const K={},slide={},tmr={};
const CRX={de:['die Figur','Die Figur'],en:['the creature','The creature'],fr:['la créature','La créature']}[LG];   // DA
const tx=s=>s.replace('{c}',CR[0]).replace('{C}',CR[1]).replace('{n}',S?S.nom:'');
const hex=c=>'#'+c.map(v=>Math.round(v).toString(16).padStart(2,'0')).join('');
const rgb=h=>[1,3,5].map(i=>parseInt(h.substr(i,2),16));
const same=(a,b)=>a&&b&&a.every((v,i)=>Math.abs(v-b[i])<3);
const hm=m=>String(m/60|0).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const mn=s=>{const[h,m]=s.split(':');return(+h)*60+(+m)};
const Lc=c=>c.map(v=>Math.min(255,v*1.6+20)),Dc=c=>c.map(v=>v*.3+4);
function hue(h){const f=n=>{const k=(n+h*6)%6;return 255*(1-Math.max(0,Math.min(k,4-k,1)))};return[f(5),f(3),f(1)]}
function el(tag,cls,txt){const e=document.createElement(tag);if(cls)e.className=cls;if(txt!=null)e.textContent=txt;return e}
let toastT;function toast(m,bad){const t=$('toast');t.textContent=m;t.className='show'+(bad?' bad':'');clearTimeout(toastT);toastT=setTimeout(()=>t.className=bad?'bad':'',2600)}
function haptic(){if(navigator.vibrate)navigator.vibrate(8)}
async function post(p,o){busy++;haptic();try{const r=await fetch(p,{method:'POST',headers:{'Content-Type':'application/json'},body:o?JSON.stringify(o):''});
if(r.status==200&&(r.headers.get('Content-Type')||'').includes('json')){S=await r.json();draw()}}catch(e){toast(T.off,1)}busy--}
function syncLang(){const l=LG;if(S.langue!==l){S.langue=l;fetch('/langue',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({l})}).catch(()=>{})}}
async function load(){if(busy)return;try{const r=await fetch('/etat',{cache:'no-store'});S=await r.json();document.body.classList.remove('wait','offline');draw();syncClock();syncLang();daSetup()}
catch(e){document.body.classList.add('offline');$('status').innerHTML=`<span class="dot bad"></span>${T.off}`;daSetup(1)}}   // DA: daSetup
let synced=false;
function syncClock(){if(synced)return;synced=true;const now=Math.floor(Date.now()/1000);
if(!S.prog.heure||Math.abs(S.prog.heure-now)>90)post('/heure',{t:now})}
// onglets
const TABS=['eye','nose','clock','gear'];let tab=+(localStorage.getItem('tab')||0);
TABS.forEach((n,i)=>{const b=el('button');b.innerHTML=svg(n)+`<span>${T.tabs[i]}</span>`;b.onclick=()=>show(i);$('nav').appendChild(b)});
function show(i){tab=i;localStorage.setItem('tab',i);document.querySelectorAll('.tab').forEach((t,k)=>t.classList.toggle('on',k==i));
document.querySelectorAll('nav button').forEach((b,k)=>b.classList.toggle('on',k==i));scrollTo({top:0,behavior:'smooth'})}
show(tab);
// couleur des yeux en direct (variables CSS --e0..--e2) : logo, aperçus des styles ; l'arc-en-ciel tourne ici aussi
function eyeVars(c){const r=document.documentElement.style;r.setProperty('--e0',hex(Lc(c)));r.setProperty('--e1',hex(c));r.setProperty('--e2',hex(Dc(c)))}
function eyeColor(y){clearInterval(arcT);arcT=null;
if(y.effect=='arc-en-ciel'){const f=()=>eyeVars(hue(Date.now()%20000/20000).map(v=>v*150/255));f();arcT=setInterval(f,90)}
else eyeVars([y.color.r,y.color.g,y.color.b])}
// DA: neutrales Gesicht für alle Figuren: Kopf in Lidfarbe, zwei runde Displays, Nase; Blick je nach Augenstellung
function eyeD(x,dx){return`<circle cx="${x}" cy="56" r="19" fill="#0b0b12"/><circle cx="${x}" cy="56" r="16.5" fill="#fbf6ee"/>
<circle cx="${x+dx}" cy="57" r="10" fill="url(#ir)"/><circle cx="${x+dx}" cy="57" r="4.8" fill="#0a0a12"/><circle cx="${x+dx+3.5}" cy="53" r="2.6" fill="#fff"/>
<ellipse class="lid" cx="${x}" cy="56" rx="17.5" ry="17.5" fill="var(--skin)"/>`}
function logoFig(face){const g=$('logo'),d=face?0:3.5;g.setAttribute('viewBox','0 0 120 120');
g.innerHTML=`<defs><radialGradient id="ir"><stop offset="0" style="stop-color:var(--e0)"/><stop offset=".55" style="stop-color:var(--e1)"/><stop offset="1" style="stop-color:var(--e2)"/></radialGradient>
<radialGradient id="glow"><stop offset="0" style="stop-color:var(--nose)" stop-opacity=".9"/><stop offset="1" style="stop-color:var(--nose)" stop-opacity="0"/></radialGradient>
<radialGradient id="hd" cx=".38" cy=".28" r=".85"><stop offset="0" stop-color="#fff" stop-opacity=".28"/><stop offset=".5" stop-color="#fff" stop-opacity="0"/><stop offset="1" stop-color="#000" stop-opacity=".35"/></radialGradient></defs>
<rect x="5" y="12" width="110" height="100" rx="48" fill="var(--skin)"/><rect x="5" y="12" width="110" height="100" rx="48" fill="url(#hd)"/>
<circle cx="60" cy="88" r="17" fill="url(#glow)" class="ng"/><ellipse cx="60" cy="87" rx="7.5" ry="5.5" fill="var(--nosef)"/>
<g class="eyes">${eyeD(36,d)+eyeD(84,-d)}</g>`;g.onclick=()=>{g.classList.remove('blink');void g.offsetWidth;g.classList.add('blink');post('/cligner')}}
// DA: logo() (Rentier-Foto / Hase), eye(), eyeR() entfernt: ersetzt durch logoFig()
// aperçus des trois styles, dans la couleur des yeux
function preview(k,i){const p='p'+i,cl=`<clipPath id="${p}c"><circle cx="30" cy="30" r="28"/></clipPath>`,
st=o=>`<stop offset="${o[0]}" style="stop-color:${o[1]}"/>`;
if(k=='manga')return`<svg viewBox="0 0 60 60"><defs>${cl}<linearGradient id="${p}" x2="0" y2="1">${[[0,'var(--e2)'],[.5,'var(--e1)'],[1,'var(--e0)']].map(st).join('')}</linearGradient></defs>
<g clip-path="url(#${p}c)"><rect width="60" height="60" fill="#faf8f4"/><ellipse cx="28" cy="35" rx="15.5" ry="19" fill="#0003"/><ellipse cx="28" cy="35" rx="14.5" ry="18" fill="url(#${p})"/>
<ellipse cx="28" cy="36" rx="6" ry="7.5" fill="#100a0e"/><ellipse cx="34" cy="27" rx="5.2" ry="4.2" fill="#fff"/><circle cx="22" cy="43" r="2" fill="#fff"/>
<path d="M0 0h60v14C46 8 14 8 0 14z" fill="var(--skin)"/><path d="M2 15C16 8 44 8 58 15" fill="none" stroke="#281a1e" stroke-width="4" stroke-linecap="round"/></g></svg>`;
if(k=='chibi')return`<svg viewBox="0 0 60 60"><defs>${cl}<linearGradient id="${p}" x2="0" y2="1">${[[0,'#0a080e'],[.45,'#120e18'],[1,'var(--e0)']].map(st).join('')}</linearGradient></defs>
<g clip-path="url(#${p}c)"><rect width="60" height="60" fill="#14101a"/><ellipse cx="29" cy="31" rx="21" ry="23" fill="url(#${p})"/>
<ellipse cx="36" cy="22" rx="6.5" ry="5.2" fill="#fff"/><circle cx="22" cy="40" r="2.6" fill="#fff"/>
<path d="M21 15l1.1 3 3 1.1-3 1.1-1.1 3-1.1-3-3-1.1 3-1.1z" fill="#fff"/><path d="M0 0h60v9C46 4 14 4 0 9z" fill="var(--skin)"/></g></svg>`;
return`<svg viewBox="0 0 60 60"><defs>${cl}<radialGradient id="${p}">${[[.28,'var(--e0)'],[.62,'var(--e1)'],[1,'var(--e2)']].map(st).join('')}</radialGradient>
<radialGradient id="${p}w" cx=".45" cy=".4"><stop offset=".6" stop-color="#f6f1e8"/><stop offset="1" stop-color="#c8b8a6"/></radialGradient></defs>
<g clip-path="url(#${p}c)"><rect width="60" height="60" fill="url(#${p}w)"/><circle cx="27" cy="32" r="15" fill="url(#${p})"/><circle cx="27" cy="32" r="6.3" fill="#0a0a12"/>
<circle cx="32" cy="26.5" r="2.8" fill="#fff" opacity=".9"/><path d="M0 0h60v17C46 10 14 10 0 17z" fill="var(--skin)"/></g></svg>`}
function tile(box,cls,style,lab,on,click){const b=el('button','tile'+(on?' on':''));const s=el('span','sw '+cls);if(style)s.style.cssText=style;b.appendChild(s);
b.appendChild(el('small','',lab));b.onclick=()=>{box.querySelectorAll('.tile').forEach(t=>t.classList.remove('on'));b.classList.add('on');click()};box.appendChild(b);return s}
function irisCss(c){return`--c1:${hex(Lc(c))};--c2:${hex(c)};--c3:${hex(Dc(c))}`}
function picker(box,cur,on,cls,cb){const l=el('label','tile'+(on?' on':''));const s=el('span','sw '+cls);
if(cls=='iris')s.style.cssText=irisCss(on?cur:[110,108,140]);else{s.style.background=on?hex(cur):'#3a3858';s.style.setProperty('--g',hex(cur))}
const bd=el('i','badge');bd.innerHTML=svg('pipette');s.appendChild(bd);l.appendChild(s);l.appendChild(el('small','',T.custom));
const i=document.createElement('input');i.type='color';i.value=hex(cur);i.onchange=()=>cb(rgb(i.value));l.appendChild(i);box.appendChild(l)}
function fill(e){e.style.setProperty('--p',(e.value-e.min)*100/(e.max-e.min)+'%')}
function draw(){
if(!K.cr){K.cr=1;CR=[S.nom,S.nom];   // DA: Figur statt Kreatur: Texte nennen den Namen, neutrales Gesicht (drawFig)
$('nomIn').value=S.nom;$('name').textContent=S.nom;document.title=S.nom;
$('netNote').textContent=tx(T.netNote);$('batHint').textContent=tx(T.batHint)}
const y=S.yeux,n=S.nez,yc=[y.color.r,y.color.g,y.color.b],nc=[n.color.r,n.color.g,n.color.b],yOn=y.state=='ON',nOn=n.state=='ON';
let st=`<span class="dot ok"></span>${T.on}`;
if(S.batterie){const v=S.batterie/1000,p=Math.max(0,Math.min(100,Math.round((v-3.3)/.9*100)));st+=` · <span class="batt"><i><u style="width:${p}%"></u></i><b>${v.toFixed(2)} V</b></span>`}
$('status').innerHTML=st;
if(K.ec!==(K.ec=y.effect+hex(yc)))eyeColor(y);
const r=document.documentElement.style;r.setProperty('--nose',hex(nc));r.setProperty('--nosef',nOn?hex(nc):'#5a3a2a');
document.querySelectorAll('#logo .ng').forEach(e=>e.style.opacity=nOn?1:0);
// yeux
$('eyesOn').checked=yOn;$('eyesBody').classList.toggle('off',!yOn);$('eyesActs').classList.toggle('body',1);$('eyesActs').classList.toggle('off',!yOn);
$('eyesSub').textContent=(yOn?T.lit:T.unlit)+' · '+(T.stl[S.anim.style_nom]||S.anim.style_nom);
$('tintName').textContent=y.effect=='arc-en-ciel'?T.rainbow:cap(nm(y.effect));
const tb=$('tints');if(K.t!==(K.t=y.effect+(y.effect=='personnalisée'?hex(yc):''))){tb.innerHTML='';
S.teintes.forEach(t=>tile(tb,'iris',irisCss(t.c),cap(nm(t.n)),y.effect==t.n,()=>post('/yeux',{effect:t.n})));
tile(tb,'arc','',T.rainbow,y.effect=='arc-en-ciel',()=>post('/yeux',{effect:'arc-en-ciel'}));
picker(tb,yc,y.effect=='personnalisée','iris',c=>post('/yeux',{color:{r:c[0],g:c[1],b:c[2]}}))}
const sb=$('styles');if(K.s!==(K.s=S.anim.style)){sb.innerHTML='';
(S.styles||[]).forEach((k,i)=>{const b=el('button',S.anim.style==i?'on':'');b.innerHTML=preview(k,i)+`<span>${T.stl[k]||k}</span>`;
b.onclick=()=>{sb.querySelectorAll('button').forEach(x=>x.classList.remove('on'));b.classList.add('on');post('/anim',{style:i})};sb.appendChild(b)})}
const mb=$('moods'),a=S.anim;if(K.m!==(K.m=a.caractere_nom)){mb.innerHTML='';
['calme','normal','vif'].forEach((m,i)=>{const b=el('button',a.caractere==i?'on':'');b.innerHTML=svg(m)+T.moods[m];
b.onclick=()=>{mb.querySelectorAll('button').forEach(x=>x.classList.remove('on'));b.classList.add('on');post('/anim',{caractere:i})};mb.appendChild(b)})}
// nez
$('noseOn').checked=nOn;$('noseBody').classList.toggle('off',!nOn);$('noseSub').textContent=(nOn?T.litN:T.unlitN)+' · '+cap(nm(n.effect));
const nb=$('noseCols');if(K.n!==(K.n=hex(nc))){nb.innerHTML='';let known=false;
NOSE.forEach(c=>{const on=same(c,nc);known=known||on;const s=tile(nb,'glow','',' ',on,()=>post('/nez',{color:{r:c[0],g:c[1],b:c[2]}}));s.style.background=hex(c);s.style.setProperty('--g',hex(c))});
picker(nb,nc,!known,'glow',c=>post('/nez',{color:{r:c[0],g:c[1],b:c[2]}}))}
for(const[id,v]of[['noseLum',n.brightness],['eyesLum',y.brightness]]){const e=$(id);if(!slide[id]){e.value=v;fill(e)}$(id+'V').textContent=Math.round(e.value/2.55)+' %'}
const fx=$('fx');if(K.f!==(K.f=n.effect)){fx.innerHTML='';S.effets.forEach(e=>{const b=el('button','chip'+(n.effect==e?' on':''));
b.innerHTML=`<i class="fx fx-${e}"></i>${cap(nm(e))}`;b.onclick=()=>{fx.querySelectorAll('.chip').forEach(x=>x.classList.remove('on'));b.classList.add('on');post('/nez',{effect:e})};fx.appendChild(b)})}
drawProg();drawNet();drawUpd();drawFig();drawSens();drawTon();drawIob();/* DA: drawFig, drawSens, drawTon, drawIob */$('foot').textContent=`GlowEyes ${S.version} · ${S.carte}`}
function drawProg(){const p=S.prog;$('progOn').checked=p.actif;
$('progNow').textContent=!p.actif?T.progOff:!p.plages.length?T.progNone:p.voulu==1?'● '+T.nowOn:p.voulu==0?'○ '+T.nowOff:'';
const d=p.heure?new Date(p.heure*1000):null;
$('clock').textContent=d?T.clock+d.toLocaleString({de:'de-DE',en:'en-GB',fr:'fr-FR'}[LG],{weekday:'long',hour:'2-digit',minute:'2-digit'}):T.unknown;
if(!plDirty&&K.p!==(K.p=JSON.stringify(p.plages)+p.tz)){PL=p.plages.map(o=>({...o}));renderPL();$('tz').value=p.tz;
if(![...$('tz').options].some(o=>o.value==p.tz)){const o=el('option','',p.tz);o.value=p.tz;$('tz').appendChild(o);$('tz').value=p.tz}}}
function renderPL(){const box=$('plages');box.innerHTML='';PL.forEach((p,i)=>{const w=el('div','pl'),dy=el('div','days');
T.days.forEach((l,k)=>{const b=el('button',p.j>>k&1?'on':'',l);b.onclick=()=>{p.j^=1<<k;plDirty=true;b.classList.toggle('on')};dy.appendChild(b)});
w.appendChild(dy);const r=el('div','two');
[['d',T.from],['f',T.to]].forEach(([k,l])=>{const f=el('div','f');f.style.marginTop=0;f.appendChild(el('label','',l));
const t=document.createElement('input');t.type='time';t.value=hm(p[k]);t.onchange=()=>{p[k]=mn(t.value);plDirty=true};f.appendChild(t);r.appendChild(f)});
w.appendChild(r);const x=el('button','del');x.innerHTML=svg('trash')+T.del;x.onclick=()=>{PL.splice(i,1);plDirty=true;renderPL()};w.appendChild(x);box.appendChild(w)});
$('plAdd').disabled=PL.length>=(S.prog.max||4)}
function drawNet(){const r=S.reseau;
let s=r.ssid?(r.connecte?`<span class="dot ok" style="display:inline-block;margin-right:6px"></span>${T.netOk} <b>${r.ssid}</b> · ${r.ip}<br><b>http://${S.hote_local}.local</b>`
:`<span class="dot" style="display:inline-block;margin-right:6px"></span>${T.netTry} <b>${r.ssid}</b>…`):`<span class="dot" style="display:inline-block;margin-right:6px"></span>${T.netNo}`;
$('netState').innerHTML=s;$('haSub').textContent=r.hote?(r.mqtt?T.mqttOk:T.mqttNo):T.mqttNone;
if(K.r!==(K.r=JSON.stringify([r.ssid,r.hote,r.port,r.util]))){$('ssid').value=r.ssid;$('mhost').value=r.hote;$('mport').value=r.port;$('muser').value=r.util;
$('wpass').placeholder=r.mdp_ok?T.kept:'';$('mpass').placeholder=r.mqmdp_ok?T.kept:''}
$('batExt').checked=!!r.bat_ext}
function drawUpd(){const m=S.maj,b=$('updBtn');$('verNum').textContent=S.version;
const vs=$('verState');vs.className=m.dispo?'new':(m.derniere?'ok':'');vs.textContent=m.dispo?T.avail+DP+m.derniere:(m.derniere?'✓ '+T.uptodate:'');
let s='';if(m.dispo&&m.notes)s+=`<div class="chg">${m.notes.replace(/</g,'&lt;')}</div>`;if(m.erreur)s+=`<div class="note" style="color:var(--bad)">${m.erreur}</div>`;
if(!S.reseau.connecte)s+=`<div class="note">${T.needNet}</div>`;if(m.en_cours)s+=`<div class="note">${T.updating}</div>`;$('updState').innerHTML=s;
b.innerHTML=m.dispo?svg('dl')+T.install+m.derniere:svg('search')+T.check;b.classList.toggle('main',!!m.dispo);b.disabled=!S.reseau.connecte||m.en_cours}
function range(id,path){const e=$(id);
e.oninput=()=>{slide[id]=1;fill(e);$(id+'V').textContent=Math.round(e.value/2.55)+' %';clearTimeout(tmr[id]);tmr[id]=setTimeout(()=>post(path,{brightness:+e.value}),120)};
e.onchange=()=>{clearTimeout(tmr[id]);post(path,{brightness:+e.value}).then(()=>slide[id]=0)}}
range('eyesLum','/yeux');range('noseLum','/nez');
TZ.forEach(([l,v])=>{const o=el('option','',l);o.value=v;$('tz').appendChild(o)});
$('eyesOn').onchange=e=>post('/yeux',{state:e.target.checked?'ON':'OFF'});
$('noseOn').onchange=e=>post('/nez',{state:e.target.checked?'ON':'OFF'});
$('blink').onclick=()=>{post('/cligner');const g=$('logo');g.classList.remove('blink');void g.offsetWidth;g.classList.add('blink')};$('wink').onclick=()=>post('/clin');$('roll').onclick=()=>post('/rollen');$('nod').onclick=()=>post('/nicken');/* DA: Augenrollen, Nicken */
$('progOn').onchange=e=>post('/prog',{actif:e.target.checked});
document.querySelectorAll('#lang button').forEach(b=>{b.classList.toggle('on',b.dataset.l==LG);b.onclick=()=>{localStorage.setItem('lang',b.dataset.l);location.reload()}});
$('plAdd').onclick=()=>{if(PL.length<(S.prog.max||4)){PL.push({j:127,d:16*60,f:23*60});plDirty=true;renderPL()}};
$('progSave').onclick=async()=>{plDirty=false;K.p=null;await post('/prog',{actif:$('progOn').checked||PL.length>0,tz:$('tz').value,plages:PL});toast('✓ '+T.saved)};
$('tz').onchange=async()=>{await post('/prog',{tz:$('tz').value});toast('✓ '+T.saved)};
$('scan').onclick=async()=>{$('scan').disabled=true;try{const l=await(await fetch('/scan')).json();const d=$('ssids');d.innerHTML='';
l.forEach(s=>{const o=document.createElement('option');o.value=s;d.appendChild(o)});$('ssid').focus()}catch(e){}$('scan').disabled=false};
async function saveNet(o){busy++;try{await fetch('/reseau',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});toast(tx(T.restart));
document.body.classList.add('wait');setTimeout(()=>{busy=0;location.reload()},9000)}catch(e){busy--;toast(T.off,1)}}
$('netSave').onclick=()=>{const s=$('ssid').value.trim();if(s)suStart(s,$('wpass').value);else saveNet({ssid:''})};   // DA: mit Ergebnisanzeige
$('mqSave').onclick=()=>saveNet({hote:$('mhost').value.trim(),port:+$('mport').value||1883,util:$('muser').value.trim(),mqmdp:$('mpass').value});
$('whoSave').onclick=()=>{const n=$('nomIn').value.trim();if(n)saveNet({nom:n})};   // DA: ohne Kreatur
$('netForget').onclick=()=>saveNet({ssid:''});
$('batExt').onchange=e=>saveNet({bat_ext:e.target.checked});
$('updBtn').onclick=async()=>{if(!S.maj.dispo){await post('/maj/verifier');toast(S.maj.dispo?T.avail+DP+S.maj.derniere:(S.maj.erreur?T.fail+S.maj.erreur:'✓ '+T.uptodate),!!S.maj.erreur);return}
await post('/maj/installer');$('bar').style.display='block';$('bar').classList.add('ind');toast(tx(T.updating));busy++;setTimeout(()=>location.reload(),60000)};
$('maj').onchange=e=>{const f=e.target.files[0];if(!f)return;const fd=new FormData();fd.append('f',f,f.name);
const x=new XMLHttpRequest(),bar=$('bar');bar.style.display='block';bar.classList.remove('ind');toast(tx(T.updating));busy++;
x.upload.onprogress=p=>bar.firstChild.style.width=(100*p.loaded/p.total)+'%';
x.onload=()=>{if(x.responseText=='OK'){toast(T.done);setTimeout(()=>location.reload(),9000)}else{busy--;toast(T.fail+x.responseText,1)}};
x.onerror=()=>{busy--;toast(T.fail+T.off,1)};x.open('POST','/maj');x.send(fd)};
// DA: Figurenprofil (da_figure.h): Augenstellung und Lidfarbe, wirken sofort (POST /figure)
const DF={
de:{st:'Augenstellung',side:'Seitlich',front:'Vorne',sideN:'Augen links und rechts am Kopf: das rechte Auge ist gespiegelt, beide schauen gemeinsam zur Nase hin.',
frontN:'Beide Augen vorn im Gesicht: sie schauen gemeinsam in dieselbe Richtung.',lid:'Lidfarbe (Farbe um die Augen)',
lids:['Haut','Weiß','Beige','Braun','Grau','Schwarz'],
br:'Augenbrauen & Mimik',brN:'Brauen auf dem Display, wechselnde Ausdrücke (froh, besorgt, skeptisch, verträumt). Das Oberlid sitzt dafür etwas tiefer.'},
en:{st:'Eye position',side:'Sides',front:'Front',sideN:'Eyes on the left and right of the head: the right eye is mirrored, both look towards the nose together.',
frontN:'Both eyes at the front of the face: they look in the same direction together.',lid:'Eyelid colour (colour around the eyes)',
lids:['Skin','White','Beige','Brown','Grey','Black'],
br:'Eyebrows & expressions',brN:'Eyebrows on the display, changing expressions (happy, worried, sceptical, dreamy). The upper eyelid sits a little lower to make room.'},
fr:{st:'Position des yeux',side:'Sur les côtés',front:'Devant',sideN:'Yeux à gauche et à droite de la tête : l\'œil droit est en miroir, les deux regardent ensemble vers le nez.',
frontN:'Les deux yeux devant : ils regardent ensemble dans la même direction.',lid:'Couleur des paupières (autour des yeux)',
lids:['Peau','Blanc','Beige','Brun','Gris','Noir'],
br:'Sourcils et expressions',brN:'Sourcils sur l\'écran, expressions changeantes (joyeux, inquiet, sceptique, rêveur). La paupière du haut descend un peu pour leur faire de la place.'}}[LG];
const LIDS=[[205,182,167],[238,232,226],[222,198,156],[122,84,56],[128,128,132],[34,30,32]];
$('figStL').textContent=DF.st;$('figLidL').textContent=DF.lid;$('figBrL').textContent=DF.br;$('figBrN').textContent=DF.brN;
$('figBr').onchange=e=>post('/figure',{brauen:e.target.checked});
function drawFig(){const f=S.figure;if(!f)return;const lc=rgb(f.paup);$('figBr').checked=!!f.brauen;
document.documentElement.style.setProperty('--skin',f.paup);
if(K.lf!==(K.lf=f.face))logoFig(f.face);
const sb=$('figSt');if(K.fs!==(K.fs=f.face)){sb.innerHTML='';[[false,DF.side],[true,DF.front]].forEach(([v,l])=>{const b=el('button',f.face==v?'on':'',l);
b.onclick=()=>post('/figure',{face:v});sb.appendChild(b)});$('figStN').textContent=f.face?DF.frontN:DF.sideN}
const lb=$('figLid');if(K.fl!==(K.fl=f.paup)){lb.innerHTML='';let known=false;
LIDS.forEach((c,i)=>{const on=same(c,lc);known=known||on;const s=tile(lb,'glow','',DF.lids[i],on,()=>post('/figure',{paup:{r:c[0],g:c[1],b:c[2]}}));s.style.background=hex(c);s.style.setProperty('--g','transparent')});
picker(lb,lc,!known,'glow',c=>post('/figure',{paup:{r:c[0],g:c[1],b:c[2]}}))}}
// DA: Bewegungsmelder und Akkumessung ein-/ausschalten (POST /sensoren), Status aus /etat → sensoren
const DS={
de:{t:'Sensoren',pir:'Bewegungsmelder',pirN:'Nur einschalten, wenn ein PIR-Sensor (SR602 oder HC-SR505) am PIR-Anschluss steckt. Ohne Bewegung schläft {c} nach einer Weile ein und wacht bei Bewegung wieder auf.',
akku:'Akkumessung',akkuN:'Nur einschalten, wenn ein Akku mit Spannungsteiler angeschlossen ist. Zeigt die Akkuspannung an und schaltet {c} unter 3,4 V zum Schutz des Akkus ab.'},
en:{t:'Sensors',pir:'Motion sensor',pirN:'Only switch on if a PIR sensor (SR602 or HC-SR505) is plugged into the PIR connector. Without motion, {c} falls asleep after a while and wakes up again on motion.',
akku:'Battery measurement',akkuN:'Only switch on if a battery with a voltage divider is connected. Shows the battery voltage and switches {c} off below 3.4 V to protect the battery.'},
fr:{t:'Capteurs',pir:'Détecteur de mouvement',pirN:'À activer seulement si un capteur PIR (SR602 ou HC-SR505) est branché sur la prise PIR. Sans mouvement, {c} s\'endort au bout d\'un moment et se réveille au moindre mouvement.',
akku:'Mesure de la batterie',akkuN:'À activer seulement si une batterie avec pont diviseur est branchée. Affiche la tension de la batterie et éteint {c} sous 3,4 V pour la protéger.'}}[LG];
$('sensT').textContent=DS.t;$('pirL').textContent=DS.pir;$('akkuL').textContent=DS.akku;
$('pirOn').onchange=e=>post('/sensoren',{pir:e.target.checked});
$('akkuOn').onchange=e=>post('/sensoren',{akku:e.target.checked});
function drawSens(){const z=S.sensoren;if(!z)return;const p=z.pir_pin>=0,a=z.akku_pin>=0;
$('sensCard').style.display=p||a?'':'none';$('pirRow').style.display=p?'':'none';$('akkuRow').style.display=a?'':'none';
$('pirOn').checked=!!z.pir;$('akkuOn').checked=!!z.akku;$('pirN').textContent=tx(DS.pirN);$('akkuN').textContent=tx(DS.akkuN)}
// DA: Ton bei Bewegung (POST /ton), Status aus /etat → ton; Karte nur, wenn die Platine einen DFPlayer vorsieht
const DTN={
de:{t:'Ton bei Bewegung',n:'Spielt einen Titel von der SD-Karte des DFPlayers, wenn der Bewegungsmelder auslöst – nicht außerhalb des Zeitplans. Der Bewegungsmelder muss eingeschaltet sein.',
ges:'Geste beim Ton',gesN:'{c} macht die Geste, sobald der Titel startet – wie beim Losreden.',gests:['Keine','Zwinkern','Rollen','Nicken','Zufällig'],
mod:'Titel',mods:['Zufällig','Nächster','Fest'],nr:'Fester Titel',anz:'Anzahl Titel',pau:'Pause (s)',vol:'Lautstärke',test:'Ton abspielen',
sd:'SD-Karte: Ordner „mp3“ mit 0001.mp3, 0002.mp3 … Die Anzahl der Titel hier eintragen.'},
en:{t:'Sound on motion',n:'Plays a track from the DFPlayer\'s SD card when the motion sensor triggers – not outside the schedule. The motion sensor must be switched on.',
ges:'Gesture with sound',gesN:'{c} makes the gesture as soon as the track starts – like starting to talk.',gests:['None','Wink','Roll','Nod','Random'],
mod:'Track',mods:['Random','Next','Fixed'],nr:'Fixed track',anz:'Number of tracks',pau:'Pause (s)',vol:'Volume',test:'Play sound',
sd:'SD card: folder “mp3” with 0001.mp3, 0002.mp3 … Enter the number of tracks here.'},
fr:{t:'Son au passage',n:'Joue un morceau de la carte SD du DFPlayer quand le détecteur de mouvement se déclenche – pas en dehors de la programmation. Le détecteur de mouvement doit être activé.',
ges:'Geste avec le son',gesN:'{c} fait le geste dès que le morceau commence, comme pour se mettre à parler.',gests:['Aucun','Clin d\'œil','Rouler','Hocher','Au hasard'],
mod:'Morceau',mods:['Au hasard','Suivant','Fixe'],nr:'Morceau fixe',anz:'Nombre de morceaux',pau:'Pause (s)',vol:'Volume',test:'Jouer un son',
sd:'Carte SD : dossier « mp3 » avec 0001.mp3, 0002.mp3 … Indiquer ici le nombre de morceaux.'}}[LG];
$('tonT').textContent=DTN.t;$('tonN').textContent=DTN.n;$('tonModL').textContent=DTN.mod;$('tonNrL').textContent=DTN.nr;$('tonAnzL').textContent=DTN.anz;
$('tonPauL').textContent=DTN.pau;$('tonVolL').textContent=DTN.vol;$('tonTest').textContent=DTN.test;$('tonSd').textContent=DTN.sd;
$('tonOn').onchange=e=>post('/ton',{an:e.target.checked});
$('tonGesL').textContent=DTN.ges;
[['tonNr','titel'],['tonAnz','anzahl'],['tonPau','pause']].forEach(([id,k])=>$(id).onchange=e=>{const v=Math.round(+e.target.value);if(!isNaN(v))post('/ton',{[k]:v})});
$('tonVol').oninput=e=>{slide.tonVol=1;fill(e.target);$('tonVolV').textContent=e.target.value;clearTimeout(tmr.tonVol);tmr.tonVol=setTimeout(()=>post('/ton',{vol:+e.target.value}),150)};
$('tonVol').onchange=e=>{clearTimeout(tmr.tonVol);post('/ton',{vol:+e.target.value}).then(()=>slide.tonVol=0)};
$('tonTest').onclick=()=>post('/ton',{test:true});
function drawTon(){const z=S.ton;$('tonCard').style.display=z&&z.pin>=0?'':'none';if(!z||z.pin<0)return;$('tonOn').checked=!!z.an;$('tonGesN').textContent=tx(DTN.gesN);
const sg=$('tonGes');if(K.tg!==(K.tg=z.geste)){sg.innerHTML='';DTN.gests.forEach((l,j)=>{const i=[0,1,2,4,3][j];/* DA: Nummern wie DA_GESTE_REIHE */const b=el('button',z.geste==i?'on':'',l);b.onclick=()=>post('/ton',{geste:i});sg.appendChild(b)})}
const sb=$('tonMod');if(K.tm!==(K.tm=z.modus)){sb.innerHTML='';DTN.mods.forEach((l,i)=>{const b=el('button',z.modus==i?'on':'',l);b.onclick=()=>post('/ton',{modus:i});sb.appendChild(b)})}
$('tonNrF').style.display=z.modus==2?'':'none';
[['tonNr',z.titel],['tonAnz',z.anzahl],['tonPau',z.pause]].forEach(([id,v])=>{if(document.activeElement!==$(id))$(id).value=v});
if(!slide.tonVol){$('tonVol').value=z.vol;fill($('tonVol'));$('tonVolV').textContent=z.vol}}
// DA: ioBroker-Themen ein-/ausschalten (POST /iobroker), Status aus /etat → iobroker
const DIO={
de:{l:'ioBroker-Themen',n:'Sendet zusätzlich jeden Wert als eigenes MQTT-Thema (gloweyes/…/io/…). Der ioBroker-Adapter „mqtt“ legt daraus Datenpunkte an, über die sich {c} auch steuern lässt.'},
en:{l:'ioBroker topics',n:'Also sends every value as its own MQTT topic (gloweyes/…/io/…). The ioBroker “mqtt” adapter turns them into data points that can also control {c}.'},
fr:{l:'Sujets ioBroker',n:'Envoie aussi chaque valeur dans son propre sujet MQTT (gloweyes/…/io/…). L\'adaptateur ioBroker « mqtt » en fait des points de données qui permettent aussi de piloter {c}.'}}[LG];
$('iobL').textContent=DIO.l;$('iobOn').onchange=e=>post('/iobroker',{an:e.target.checked});
function drawIob(){$('iobOn').checked=!!S.iobroker;$('iobN').textContent=tx(DIO.n)}
// DA: Einrichtung des Heim-WLANs über den Hotspot (da_wlan.h). Ablauf: WLAN wählen → /reseau → Neustart →
// Ergebnis aus /etat → da.sta (ok | mdp | reseau | echec | connexion). Der Wartezustand übersteht ein Neuladen (sessionStorage).
const DT={
de:{t:'WLAN einrichten',intro:'Wähle dein WLAN und gib das Passwort ein. {n} verbindet sich dann selbst. Der eigene Hotspot wird danach nur noch eingeschaltet, wenn dein WLAN länger nicht erreichbar ist.',
net:'WLAN (nur 2,4 GHz)',other:'Anderes (verstecktes) WLAN…',otherL:'WLAN-Name',pass:'Passwort',scan:'Neu suchen',go:'Verbinden',scanning:'Suche WLANs…',none:'Keine WLANs gefunden',
skip:'Ohne WLAN weiter (später unter Einstellungen)',wait:'Die Figur startet neu und verbindet sich mit <b>{s}</b>…<br><br>Bricht die Verbindung zum Handy ab, verbinde dich wieder mit dem WLAN <b>{n}</b> und öffne <b>http://192.168.4.1</b>.',
ok:'Verbunden mit <b>{s}</b>.<br><br>Im Heim-WLAN erreichst du die App unter<br><b>http://{h}.local</b> oder <b>http://{ip}</b>',
paOff:'<br><br>Der Hotspot {n} schaltet sich in etwa {x} Sekunden ab. Verbinde dein Handy dann wieder mit deinem WLAN.',paGone:'<br><br>Der Hotspot {n} ist aus. Verbinde dein Handy wieder mit deinem WLAN.',
mdp:'Das Passwort für <b>{s}</b> ist falsch.',reseau:'Das WLAN <b>{s}</b> wurde nicht gefunden. Ist es in Reichweite und ein 2,4-GHz-Netz?',
echec:'Die Verbindung zu <b>{s}</b> ist fehlgeschlagen (Code {k}).',timeout:'<b>{s}</b> antwortet nicht.',retry:'Nochmal versuchen',app:'Weiter zur App'},
en:{t:'Set up WiFi',intro:'Pick your WiFi and enter its password. {n} then connects by itself. After that, its own hotspot only switches on if your WiFi stays unreachable.',
net:'WiFi (2.4 GHz only)',other:'Other (hidden) WiFi…',otherL:'WiFi name',pass:'Password',scan:'Search again',go:'Connect',scanning:'Searching for WiFi…',none:'No WiFi found',
skip:'Continue without WiFi (later in Settings)',wait:'The figure is restarting and connecting to <b>{s}</b>…<br><br>If your phone loses the connection, join the <b>{n}</b> WiFi again and open <b>http://192.168.4.1</b>.',
ok:'Connected to <b>{s}</b>.<br><br>On your home WiFi, the app is at<br><b>http://{h}.local</b> or <b>http://{ip}</b>',
paOff:'<br><br>The {n} hotspot switches off in about {x} seconds. Then reconnect your phone to your WiFi.',paGone:'<br><br>The {n} hotspot is off. Reconnect your phone to your WiFi.',
mdp:'The password for <b>{s}</b> is wrong.',reseau:'The WiFi <b>{s}</b> was not found. Is it in range and a 2.4 GHz network?',
echec:'Connecting to <b>{s}</b> failed (code {k}).',timeout:'<b>{s}</b> does not answer.',retry:'Try again',app:'Go to the app'},
fr:{t:'Configurer le WiFi',intro:'Choisis ton WiFi et entre son mot de passe. {n} s\'y connecte tout seul. Ensuite, son propre WiFi ne s\'allume plus que si ton WiFi reste injoignable.',
net:'WiFi (2,4 GHz seulement)',other:'Autre WiFi (masqué)…',otherL:'Nom du WiFi',pass:'Mot de passe',scan:'Rechercher',go:'Se connecter',scanning:'Recherche des WiFi…',none:'Aucun WiFi trouvé',
skip:'Continuer sans WiFi (plus tard dans Réglages)',wait:'La figurine redémarre et se connecte à <b>{s}</b>…<br><br>Si le téléphone perd la connexion, reconnecte-toi au WiFi <b>{n}</b> et ouvre <b>http://192.168.4.1</b>.',
ok:'Connecté à <b>{s}</b>.<br><br>Sur le WiFi de la maison, l\'appli est sur<br><b>http://{h}.local</b> ou <b>http://{ip}</b>',
paOff:'<br><br>Le WiFi {n} s\'éteint dans {x} secondes environ. Reconnecte alors ton téléphone à ton WiFi.',paGone:'<br><br>Le WiFi {n} est éteint. Reconnecte ton téléphone à ton WiFi.',
mdp:'Le mot de passe de <b>{s}</b> est faux.',reseau:'Le WiFi <b>{s}</b> est introuvable. Est-il à portée et en 2,4 GHz ?',
echec:'La connexion à <b>{s}</b> a échoué (code {k}).',timeout:'<b>{s}</b> ne répond pas.',retry:'Réessayer',app:'Aller à l\'appli'}}[LG];
const esc=v=>String(v).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const dt=(k,o={})=>tx(DT[k]).replace(/\{(\w)\}|\{(ip|x)\}/g,(m,a,b)=>{const v=o[a||b];return v==null?m:esc(v)});
let SU=JSON.parse(sessionStorage.getItem('da_su')||'null');            // {s: WLAN, t: Startzeit} während auf das Ergebnis gewartet wird
$('suT').textContent=DT.t;$('suNetL').textContent=DT.net;$('suOtherL').textContent=DT.otherL;$('suPassL').textContent=DT.pass;
$('suScan').textContent=DT.scan;$('suGo').textContent=DT.go;$('suSkip').textContent=DT.skip;
const suOn=on=>document.body.classList.toggle('setup',on);
function suMsg(h,b){$('suForm').hidden=true;$('suMsg').hidden=false;$('suText').innerHTML=h;const x=$('suBtns');x.innerHTML='';
(b||[]).forEach(([l,f,m])=>{const e=el('button','btn'+(m?' main':''),l);e.onclick=f;x.appendChild(e)})}
async function suScan(sel){const l=$('suList');l.innerHTML='';l.appendChild(el('option','',DT.scanning));$('suScan').disabled=true;let n=[];
try{n=await(await fetch('/scan')).json()}catch(e){}l.innerHTML='';
if(!n.length)l.appendChild(el('option','',DT.none)).value='';
n.forEach(s=>{const o=el('option','',s);o.value=s;l.appendChild(o)});const o=el('option','',DT.other);o.value='\u0000';l.appendChild(o);
if(sel&&!n.includes(sel)){l.value='\u0000';$('suOther').value=sel}else if(sel)l.value=sel;$('suOtherF').hidden=l.value!='\u0000';$('suScan').disabled=false}
function suForm(sel){$('suForm').hidden=false;$('suMsg').hidden=true;$('suIntro').textContent=tx(DT.intro);$('suPass').value='';suScan(sel)}
function suStart(s,p){SU={s,t:Date.now()};sessionStorage.setItem('da_su',JSON.stringify(SU));suOn(true);suMsg(dt('wait',{s}));busy++;
fetch('/reseau',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ssid:s,mdp:p})}).catch(()=>{}).finally(()=>setTimeout(()=>busy--,3000))}
function suEnd(){SU=null;sessionStorage.removeItem('da_su');suOn(false)}
function suRetry(){const s=SU&&SU.s;SU=null;sessionStorage.removeItem('da_su');suForm(s)}
function daSetup(off){
if(SU){suOn(true);const s=SU.s,a=Date.now()-SU.t;
if(off||!S||!S.da||S.reseau.ssid!==s||a<6000){                      // Neustart läuft noch (oder Gerät nicht erreichbar)
if(a>120000)suMsg(dt('timeout',{s}),[[DT.retry,suRetry,1],[DT.app,suEnd]]);else suMsg(dt('wait',{s}));return}
const d=S.da,r=S.reseau;
if(d.sta=='ok'){suMsg(dt('ok',{s,h:S.hote_local,ip:r.ip})+(d.pa?(d.pa_arret_s>=0?dt('paOff',{x:d.pa_arret_s}):''):dt('paGone')),[[DT.app,suEnd,1]]);return}
const err=d.sta=='mdp'||d.sta=='reseau'?dt(d.sta,{s}):d.sta=='echec'?dt('echec',{s,k:d.raison}):a>90000?dt('timeout',{s}):'';
if(err){suMsg(err,[[DT.retry,suRetry,1],[DT.app,suEnd]]);return}
suMsg(dt('wait',{s}));return}
if(off||!S)return;
const need=!S.reseau.ssid&&!localStorage.getItem('da_skip'),on=document.body.classList.contains('setup');
if(need&&!on){suOn(true);suForm()}else if(!need&&on)suOn(false)}
$('suList').onchange=()=>{$('suOtherF').hidden=$('suList').value!='\u0000'};
$('suScan').onclick=()=>suScan($('suList').value);
$('suGo').onclick=()=>{const v=$('suList').value,s=(v=='\u0000'?$('suOther').value:v).trim();if(!s){toast(DT.none,1);return}suStart(s,$('suPass').value)};
$('suSkip').onclick=e=>{e.preventDefault();localStorage.setItem('da_skip','1');suOn(false)};
load();setInterval(load,5000);
</script></body></html>)=====";
