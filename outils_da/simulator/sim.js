// Display-Augen – Simulator-Leiste neben der App: Augen-Vorschau des simulierten Geräts und Schalter für Testfälle.
// Liest und ändert den Zustand aus geraet.js (window.DA_SIM). Die Vorschau ist eine Skizze, nicht der echte Zeichencode.
{
  const S = window.DA_SIM, $ = id => document.getElementById(id);
  const app = () => { if (typeof window.load === 'function') window.load(); };
  const rgb = (c, k = 1) => `rgb(${Math.round(c.r * k)},${Math.round(c.g * k)},${Math.round(c.b * k)})`;
  const hexRgb = h => ({ r: parseInt(h.slice(1, 3), 16), g: parseInt(h.slice(3, 5), 16), b: parseInt(h.slice(5, 7), 16) });

  // ------------------------------------------------------------ Augen-Vorschau (zwei runde Displays und Nase)
  const auge = (id) => `<svg class="disp" id="${id}" viewBox="-60 -60 120 120" aria-label="Display">
    <defs><clipPath id="${id}c"><circle r="56"/></clipPath>
    <radialGradient id="${id}g"><stop offset="0" stop-color="#000" stop-opacity=".0"/><stop offset=".75" stop-color="#000" stop-opacity=".25"/><stop offset="1" stop-color="#000" stop-opacity=".55"/></radialGradient></defs>
    <circle r="59" fill="#05060c"/>
    <g clip-path="url(#${id}c)"><g class="an">
      <rect class="haut" x="-60" y="-60" width="120" height="120"/>
      <ellipse class="weiss" rx="50" ry="44" fill="#f4f1ec"/>
      <g class="blick"><circle class="iris" r="27"/><circle class="irisg" r="27" fill="url(#${id}g)"/>
        <circle class="pup" r="12" fill="#06060a"/><circle r="5" cx="-8" cy="-9" fill="#fff" opacity=".9"/><circle r="2" cx="8" cy="8" fill="#fff" opacity=".8"/></g>
      <rect class="lid" x="-60" y="-120" width="120" height="76"/>
      <path class="braue" d="M-34 -50 Q0 -64 34 -50" fill="none" stroke-width="7" stroke-linecap="round"/>
      <rect class="lidu" x="-60" y="44" width="120" height="76"/>
    </g><rect class="aus" x="-60" y="-60" width="120" height="120" fill="#05060c"/></g></svg>`;
  const panel = document.createElement('aside');
  panel.id = 'sim';
  panel.innerHTML = `
    <div class="kopf"><b>Simuliertes Gerät</b><button id="simZu" aria-label="Simulator schließen">Schließen</button></div>
    <div class="vorschau"><div class="augen">${auge('augeL')}${auge('augeR')}</div><div class="nase" id="nase"></div>
    <p class="hint" id="simText"></p></div>
    <h3>Testfälle</h3>
    <label class="z"><input type="checkbox" id="simOff"> Gerät nicht erreichbar</label>
    <div class="knoepfe"><button id="simEinr">Ersteinrichtung (Hotspot)</button><button id="simHeim">Im Heim-WLAN</button></div>
    <label class="z">Neue Version für die Update-Prüfung <input id="simVer" maxlength="20"></label>
    <label class="z"><input type="checkbox" id="simPins"> Platine mit PIR-, Akku- und DFPlayer-Anschluss</label>
    <div class="knoepfe"><button id="simBew">Bewegung auslösen</button></div>
    <p class="hint" id="simTon"></p>
    <label class="z">Akkuspannung <output id="simAkkuV"></output><input type="range" id="simAkku" min="3200" max="4200" step="10"></label>
    <div class="knoepfe"><button id="simReset">Alles zurücksetzen</button></div>
    <p class="klein">Testversion der Display-Augen-App mit simuliertem Gerät: Alle Befehle bleiben in diesem Browser.
    Display-Augen ist eine nicht-kommerzielle Bearbeitung von GlowEyes, keine offizielle Version.</p>`;
  document.body.appendChild(panel);
  const auf = document.createElement('button');
  auf.id = 'simAuf'; auf.textContent = 'Gerät & Simulator'; document.body.appendChild(auf);
  auf.onclick = () => document.body.classList.add('simOffen');
  $('simZu').onclick = () => document.body.classList.remove('simOffen');

  // Blick und Blinzeln: leichte Augenbewegung wie das Gerät, Tempo nach „Charakter“
  let gx = 0, gy = 0, zx = 0, zy = 0, naechster = 0, blinzel = { L: 0, R: 0 }, t0 = performance.now();
  const blinzeln = (welche) => { const t = performance.now(); welche.forEach(w => blinzel[w] = t); };
  let letztesZw = S.G()._sim.zwinkern || 0, letztesRo = S.G()._sim.rollen || 0, letztesNi = S.G()._sim.nicken || 0, rollStart = 0, nickStart = 0;
  S.an(was => {
    if (was === '/cligner') blinzeln(['L', 'R']); if (was === '/clin') blinzeln(['R']); if (was === '/rollen') rollStart = performance.now(); if (was === '/nicken') nickStart = performance.now();
    const zw = S.G()._sim.zwinkern || 0, ro = S.G()._sim.rollen || 0;  // Geste beim Ton
    if (zw !== letztesZw) { letztesZw = zw; blinzeln(['R']); }
    if (ro !== letztesRo) { letztesRo = ro; rollStart = performance.now(); }
    const ni = S.G()._sim.nicken || 0;
    if (ni !== letztesNi) { letztesNi = ni; nickStart = performance.now(); }
    zeichnen();
  });

  function zeichnen() {
    const G = S.G(), y = G.yeux, f = G.figure, st = G.anim.style;
    const k = 0.35 + 0.65 * y.brightness / 255;
    const haut = hexRgb(f.paup), dunkel = { r: haut.r * .69, g: haut.g * .69, b: haut.b * .69 };
    for (const id of ['augeL', 'augeR']) {
      const e = $(id);
      e.querySelector('.aus').style.display = y.state === 'ON' && !G._sim.offline ? 'none' : '';
      e.querySelector('.haut').setAttribute('fill', rgb(haut));
      for (const c of e.querySelectorAll('.lid,.lidu')) c.setAttribute('fill', rgb(dunkel));
      const braue = e.querySelector('.braue'); braue.style.display = f.brauen ? '' : 'none'; braue.setAttribute('stroke', '#2a1d1a');
      const iris = e.querySelector('.iris'), w = e.querySelector('.weiss');
      // Stil: realistisch = Iris klein im Weiß, manga = hohe Iris, chibi = fast nur Iris
      const ir = st === 2 ? 40 : st === 1 ? 30 : 25;
      iris.setAttribute('r', ir); e.querySelector('.irisg').setAttribute('r', ir);
      iris.setAttribute('transform', st === 1 ? 'scale(.85,1.15)' : '');
      e.querySelector('.pup').setAttribute('r', st === 2 ? 15 : st === 1 ? 11 : 11);
      w.setAttribute('fill', st === 2 ? '#14101a' : '#f4f1ec');
    }
    $('nase').style.display = G.nez.state === 'ON' && !G._sim.offline ? '' : 'none';
    $('nase').dataset.eff = G.nez.effect;
    $('nase').style.setProperty('--n', rgb(G.nez.color, .3 + .7 * G.nez.brightness / 255));
    const name = x => (typeof nm === 'function' ? nm(x) : x);         // Namen in der Sprache der App
    $('simText').textContent = `${G.nom} · Augen ${y.state === 'ON' ? 'an' : 'aus'} (${name(y.effect)}, Helligkeit ${Math.round(y.brightness / 2.55)} %) · ` +
      `Stil ${['realistisch', 'manga', 'chibi'][st]} · ${f.face ? 'Augen vorne' : 'Augen seitlich'} · Nase ${G.nez.state === 'ON' ? name(G.nez.effect) : 'aus'}`;
    $('simOff').checked = G._sim.offline;
    $('simVer').value = G._sim.neueVersion;
    $('simPins').checked = G.sensoren.pir_pin >= 0;
    $('simTon').textContent = G._sim.tonInfo || '';
    $('simAkku').value = G._sim.akkuMv; $('simAkkuV').textContent = (G._sim.akkuMv / 1000).toFixed(2).replace('.', ',') + ' V';
  }

  function bild(t) {
    const G = S.G(), y = G.yeux, f = G.figure;
    const tempo = [0.55, 1, 1.7][G.anim.caractere] || 1;
    if (t > naechster) { zx = (Math.random() * 2 - 1) * 14; zy = (Math.random() * 2 - 1) * 8; naechster = t + (900 + Math.random() * 2200) / tempo; if (Math.random() < .2) blinzeln(['L', 'R']); }
    gx += (zx - gx) * .18; gy += (zy - gy) * .18;
    if (rollStart) {                                                   // Augenrollen wie daRollenBoucle (da_rollen.h)
      const u = (t - rollStart) / 1400, gl = v => v * v * (3 - 2 * v), rx = 16, ry = 13;
      if (u >= 1) { rollStart = 0; gx = gy = zx = zy = 0; naechster = t + 600; }
      else if (u < .2) { const k = gl(u / .2); gx += (-rx - gx) * k; gy *= 1 - k; }
      else if (u < .8) { const a = Math.PI + Math.PI * gl((u - .2) / .6); gx = rx * Math.cos(a); gy = ry * Math.sin(a); }
      else { gx = rx * (1 - gl((u - .8) / .2)); gy = 0; }
      if (rollStart) naechster = t + 600;
    }
    if (nickStart) {                                                   // Nicken wie daRollenBoucle (da_rollen.h)
      const u = (t - nickStart) / 1000, gl = v => v * v * (3 - 2 * v), w = gl(Math.min(u / .1, 1)) * gl(Math.min(Math.max(1 - u, 0) / .15, 1)), s4 = Math.sin(4 * Math.PI * u);
      if (u >= 1) { nickStart = 0; gx = gy = zx = zy = 0; naechster = t + 600; }
      else { gx *= 1 - Math.min(u / .15, 1); gy = 10 * w * s4 * (s4 > 0 ? 1 : .5); naechster = t + 600; }
    }
    const k = 0.35 + 0.65 * y.brightness / 255;
    const c = y.effect === 'arc-en-ciel' ? `hsl(${(t / 20) % 360} 90% ${35 * k}%)` : rgb(y.color, k * 1.4);
    for (const [id, w] of [['augeL', 'L'], ['augeR', 'R']]) {
      const e = $(id);
      // seitlich: rechtes Auge gespiegelt (beide schauen zur Nase), vorne: gleicher Blick
      const x = id === 'augeR' && !f.face ? -gx : gx;
      e.querySelector('.blick').setAttribute('transform', `translate(${x.toFixed(1)},${gy.toFixed(1)})`);
      e.querySelector('.iris').setAttribute('fill', c);
      const b = Math.max(0, 1 - Math.abs(t - blinzel[w] - 90) / 90);    // 0 offen … 1 zu
      const oben = (f.brauen ? -38 : -44) + b * 50, unten = 44 - b * 6;
      e.querySelector('.lid').setAttribute('y', (oben - 76).toFixed(1));
      e.querySelector('.braue').setAttribute('transform', `translate(0,${(f.brauen ? 4 : 0) + b * 4})`);
      e.querySelector('.lidu').setAttribute('y', unten.toFixed(1));
    }
    requestAnimationFrame(bild);
  }

  // ------------------------------------------------------------ Testfälle
  const setze = (f, neuLaden) => { S.setze(f); zeichnen(); if (neuLaden) location.reload(); else app(); };
  $('simOff').onchange = e => setze(G => G._sim.offline = e.target.checked);
  $('simEinr').onclick = () => setze(G => {
    G.reseau = { ...G.reseau, ssid: '', mdp_ok: false, connecte: false, ip: '' };
    G.da = { sta: 'aucun', raison: 0, pa: true, pa_arret_s: -1 }; G.pa = true;
    try { sessionStorage.removeItem('da_su'); } catch (e) {}
  }, true);
  $('simHeim').onclick = () => setze(G => {
    G.reseau = { ...G.reseau, ssid: 'HeimNetz', mdp_ok: true, connecte: true, ip: '192.168.1.57' };
    G.da = { sta: 'ok', raison: 0, pa: false, pa_arret_s: -1 }; G.pa = false;
  }, true);
  $('simVer').onchange = e => setze(G => { G._sim.neueVersion = e.target.value.trim() || G.version; G.maj.dispo = false; G.maj.derniere = ''; });
  $('simPins').onchange = e => setze(G => {
    const an = e.target.checked;
    G.sensoren = { pir: an && G.sensoren.pir, akku: an && G.sensoren.akku, pir_pin: an ? 8 : -1, akku_pin: an ? 1 : -1 };
    G.ton = { ...G.ton, an: an && G.ton.an, pin: an ? 44 : -1 };
  });
  $('simBew').onclick = () => S.bewegung();
  $('simAkku').oninput = e => setze(G => G._sim.akkuMv = +e.target.value);
  $('simReset').onclick = () => { try { sessionStorage.clear(); localStorage.removeItem('lang'); } catch (e) {} S.neu(); location.reload(); };

  zeichnen();
  requestAnimationFrame(bild);
}
