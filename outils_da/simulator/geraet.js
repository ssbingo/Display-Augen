// Display-Augen – simuliertes Gerät für die App im Browser (ohne ESP32).
// Fängt fetch() und XMLHttpRequest der App ab und beantwortet /etat, /yeux, /nez, /anim, /prog, /figure, /sensoren, /ton, /rollen, /nicken,
// /reseau, /scan, /maj … so wie die Firmware (src/web.h, commandes.h, programme.h, da_*_web.h).
// Der Zustand bleibt beim Neuladen erhalten (sessionStorage), weil die App nach WLAN-Änderung und Update neu lädt.
(() => {
  const TEINTES = [['brun', [72, 44, 26]], ['noisette', [96, 70, 30]], ['vert', [40, 90, 50]], ['bleu', [46, 86, 140]],
    ['gris', [80, 92, 104]], ['violet', [96, 50, 150]], ['rose', [170, 60, 110]], ['or', [140, 100, 30]], ['noir', [16, 14, 14]]];
  const EFFETS = ['fixe', 'pulsation', 'clignote', 'scintille', 'arc-en-ciel'];
  const CARAC = ['calme', 'normal', 'vif'], STYLES = ['réaliste', 'manga', 'chibi'];
  const SCHLUESSEL = 'da-sim-geraet';

  const neu = () => ({
    nom: 'Display-Augen', creature: 'renne', hote_local: 'display-augen', langue: '',
    styles: STYLES, creatures: ['renne', 'lapin'], version: '1.9-da.7', credit: 'GlowEyes by 3DPrint My Idea',
    carte: 'xiao_s3', depot: 'ssbingo/Display-Augen',
    yeux: { state: 'ON', brightness: 190, color_mode: 'rgb', color: { r: 72, g: 44, b: 26 }, effect: 'brun' },
    nez: { state: 'ON', brightness: 140, color_mode: 'rgb', color: { r: 255, g: 12, b: 0 }, effect: 'pulsation' },
    anim: { caractere: 1, caractere_nom: 'normal', style: 0, style_nom: 'réaliste' },
    prog: { actif: false, tz: 'CET-1CEST,M3.5.0,M10.5.0/3', heure: 0, voulu: -1, max: 6, plages: [] },
    reseau: { ssid: 'HeimNetz', mdp_ok: true, connecte: true, ip: '192.168.1.57', hote: '', port: 1883, util: '', mqmdp_ok: false, mqtt: false, bat_ext: false },
    maj: { derniere: '', notes: '', erreur: '', dispo: false, en_cours: false },
    teintes: TEINTES.map(([n, c]) => ({ n, c })), effets: EFFETS,
    ips: 31.4, memoire: 182000, bloc: 110000, pa_min: 0, pa: false,
    da: { sta: 'ok', raison: 0, pa: false, pa_arret_s: -1 },
    sensoren: { pir: false, akku: false, pir_pin: 8, akku_pin: 1 },
    ton: { an: false, modus: 0, modus_n: 'zufällig', titel: 1, vol: 20, pause: 30, anzahl: 1, geste: 1, geste_n: 'zwinkern', pin: 44 },
    figure: { face: false, stellung: 'seitlich', paup: '#cdb6a7', brauen: false },
    iobroker: false, id: 'a1b2c3',
    _sim: { offline: false, akkuMv: 3920, neueVersion: '1.9-da.9', tonLetzter: 0, tonZuletzt: 0, tonInfo: '' },
  });
  let G;
  try { G = JSON.parse(sessionStorage.getItem(SCHLUESSEL)) || neu(); } catch (e) { G = neu(); }
  const sichern = () => { try { sessionStorage.setItem(SCHLUESSEL, JSON.stringify(G)); } catch (e) {} };
  const hoerer = [];
  const melden = (was) => { sichern(); hoerer.forEach(f => f(was)); };

  // ---------------------------------------------------------------- Befehle wie in der Firmware
  const hex = c => '#' + [c.r, c.g, c.b].map(v => (v | 0).toString(16).padStart(2, '0')).join('');
  const zahl = (v, a, b) => Math.max(a, Math.min(b, v | 0));
  const befehle = {
    '/yeux': d => {
      const y = G.yeux;
      if (typeof d.effect === 'string') {
        const t = TEINTES.find(t => t[0] === d.effect);
        if (t) { y.effect = t[0]; y.color = { r: t[1][0], g: t[1][1], b: t[1][2] }; }
        if (d.effect === 'arc-en-ciel') { y.effect = 'arc-en-ciel'; y.color = { r: 255, g: 0, b: 0 }; }
      } else if (d.color) { y.effect = 'personnalisée'; y.color = { r: d.color.r | 0, g: d.color.g | 0, b: d.color.b | 0 }; }
      if (Number.isInteger(d.brightness)) y.brightness = zahl(d.brightness, 8, 255);
      if (typeof d.state === 'string') y.state = d.state === 'ON' ? 'ON' : 'OFF';
    },
    '/nez': d => {
      const n = G.nez;
      if (EFFETS.includes(d.effect)) n.effect = d.effect;
      if (d.color) n.color = { r: d.color.r | 0, g: d.color.g | 0, b: d.color.b | 0 };
      if (Number.isInteger(d.brightness)) n.brightness = zahl(d.brightness, 1, 255);
      if (typeof d.state === 'string') n.state = d.state === 'ON' ? 'ON' : 'OFF';
    },
    '/anim': d => {
      const a = G.anim;
      const c = Number.isInteger(d.caractere) ? d.caractere : CARAC.indexOf(d.caractere);
      if (c >= 0 && c < 3) { a.caractere = c; a.caractere_nom = CARAC[c]; }
      const s = Number.isInteger(d.style) ? d.style : STYLES.indexOf(d.style);
      if (s >= 0 && s < 3) { a.style = s; a.style_nom = STYLES[s]; }
    },
    '/prog': d => {
      const p = G.prog;
      if (typeof d.actif === 'boolean') p.actif = d.actif;
      if (typeof d.tz === 'string') p.tz = d.tz;
      if (Array.isArray(d.plages)) p.plages = d.plages.slice(0, p.max).map(x => ({ j: x.j ?? 127, d: zahl(x.d, 0, 1439), f: zahl(x.f, 0, 1439) }));
    },
    '/figure': d => {
      const f = G.figure;
      if (typeof d.face === 'boolean') f.face = d.face;
      else if (typeof d.stellung === 'string') f.face = d.stellung === 'vorne';
      f.stellung = f.face ? 'vorne' : 'seitlich';
      if (d.paup && typeof d.paup === 'object') f.paup = hex(d.paup);
      else if (typeof d.paup === 'string' && /^#[0-9a-f]{6}$/i.test(d.paup)) f.paup = d.paup.toLowerCase();
      if (typeof d.brauen === 'boolean') f.brauen = d.brauen;
    },
    '/iobroker': d => { if (typeof d.an === 'boolean') G.iobroker = d.an; },
    '/sensoren': d => {
      const s = G.sensoren;
      if (typeof d.pir === 'boolean' && s.pir_pin >= 0) s.pir = d.pir;
      if (typeof d.akku === 'boolean' && s.akku_pin >= 0) s.akku = d.akku;
    },
    '/ton': d => {                                                     // wie daCommandeTon (da_ton_web.h)
      const t = G.ton, z = (v, a, b) => Math.min(b, Math.max(a, Math.round(v)));
      if (t.pin < 0) return;
      if (typeof d.an === 'boolean') t.an = d.an;
      if (typeof d.zwinkern === 'boolean') t.geste = d.zwinkern ? 1 : 0;   // ältere App
      if (typeof d.geste === 'number') t.geste = z(d.geste, 0, 4);
      else if (typeof d.geste === 'string' && ['keine', 'zwinkern', 'Augen rollen', 'zufällig', 'nicken'].includes(d.geste)) t.geste = ['keine', 'zwinkern', 'Augen rollen', 'zufällig', 'nicken'].indexOf(d.geste);
      t.geste_n = ['keine', 'zwinkern', 'Augen rollen', 'zufällig', 'nicken'][t.geste];
      if (typeof d.modus === 'number') t.modus = z(d.modus, 0, 2);
      if (typeof d.titel === 'number') t.titel = z(d.titel, 1, 255);
      if (typeof d.vol === 'number') t.vol = z(d.vol, 0, 30);
      if (typeof d.pause === 'number') t.pause = z(d.pause, 0, 600);
      if (typeof d.anzahl === 'number') t.anzahl = z(d.anzahl, 1, 255);
      t.modus_n = ['zufällig', 'nächster', 'fest'][t.modus];
      if (d.test === true) tonSpielen(true);
    },
    '/maj/verifier': () => {
      const m = G.maj; m.derniere = G._sim.neueVersion; m.dispo = m.derniere !== G.version; m.erreur = '';
      m.notes = m.dispo ? 'Simuliertes Update ' + m.derniere : '';
    },
  };

  const etat = () => {
    const e = JSON.parse(JSON.stringify(G)); delete e._sim;
    e.prog.heure = Math.floor(Date.now() / 1000);
    if (G.sensoren.akku) e.batterie = G._sim.akkuMv;
    e.ips = Math.round((30 + Math.random() * 3) * 10) / 10;
    return e;
  };
  const antwort = (status, body, typ) => new Response(body, { status, headers: { 'Content-Type': typ || 'text/plain' } });
  const json = () => antwort(200, JSON.stringify(etat()), 'application/json');
  const warte = ms => new Promise(r => setTimeout(r, ms));

  async function geraet(pfad, opt) {
    await warte(60 + Math.random() * 120);                                // WLAN-Laufzeit
    if (G._sim.offline || Date.now() < (G._sim.neustartBis || 0)) throw new TypeError('Gerät nicht erreichbar (simuliert)');
    const methode = (opt && opt.method || 'GET').toUpperCase();
    let d = {};
    try { if (opt && opt.body) d = JSON.parse(opt.body); } catch (e) { return antwort(400, 'JSON'); }
    if (pfad === '/etat') return json();
    if (pfad === '/scan') return antwort(200, JSON.stringify(['HeimNetz', 'HeimNetz-Gast', 'Nachbar']), 'application/json');
    if (methode !== 'POST') return antwort(404, 'Not found');
    if (befehle[pfad]) { befehle[pfad](d); melden(pfad); return json(); }
    if (pfad === '/heure') return json();
    if (pfad === '/langue') { G.langue = ['fr', 'en', 'de'].includes(d.l) ? d.l : ''; sichern(); return antwort(204, null); }
    if (pfad === '/cligner' || pfad === '/clin' || pfad === '/rollen' || pfad === '/nicken') { melden(pfad); return antwort(204, null); }
    if (pfad === '/maj/installer') {
      G.maj.en_cours = true; melden(pfad);
      setTimeout(() => { G.version = G.maj.derniere || G.version; G.maj = { derniere: G.version, notes: '', erreur: '', dispo: false, en_cours: false }; melden('maj'); }, 4000);
      return antwort(202, 'OK');
    }
    if (pfad === '/reseau') {                                            // Gerät startet neu und verbindet sich
      const r = G.reseau;
      if (typeof d.ssid === 'string') {
        r.ssid = d.ssid;
        if (d.ssid) { r.mdp_ok = !!d.mdp || r.mdp_ok; r.connecte = true; r.ip = '192.168.1.57'; G.da = { sta: 'ok', raison: 0, pa: true, pa_arret_s: 95 }; }
        else { r.connecte = false; r.ip = ''; r.mdp_ok = false; G.da = { sta: 'aucun', raison: 0, pa: true, pa_arret_s: -1 }; G.pa = true; }
      }
      for (const k of ['hote', 'util']) if (typeof d[k] === 'string') r[k] = d[k];
      if (Number.isInteger(d.port)) r.port = d.port;
      if (typeof d.mqmdp === 'string') r.mqmdp_ok = d.mqmdp.length > 0;
      if (typeof d.bat_ext === 'boolean') r.bat_ext = d.bat_ext;
      if (typeof d.nom === 'string' && d.nom.trim()) { G.nom = d.nom.trim().slice(0, 24); G.hote_local = G.nom.toLowerCase().replace(/[^a-z0-9]+/g, '-'); }
      G._sim.neustartBis = Date.now() + 3000;                            // Neustart: 3 s nicht erreichbar
      melden(pfad); return antwort(200, 'OK');
    }
    return antwort(404, 'Not found');
  }

  // ---------------------------------------------------------------- fetch und XMLHttpRequest umleiten
  const eigen = u => { try { const x = new URL(u, location.href); return x.origin === location.origin && /^\/(etat|scan|yeux|nez|anim|prog|figure|sensoren|ton|iobroker|heure|langue|cligner|clin|rollen|nicken|reseau|maj)/.test(x.pathname) ? x.pathname : null; } catch (e) { return null; } };
  const echtFetch = window.fetch.bind(window);
  window.fetch = (u, opt) => { const p = eigen(typeof u === 'string' ? u : u.url); return p ? geraet(p, opt) : echtFetch(u, opt); };

  // Firmware-Datei hochladen (/maj): Fortschritt simulieren, die Datei bleibt im Browser
  window.XMLHttpRequest = class {
    constructor() { this.upload = {}; this.readyState = 0; this.status = 0; this.responseText = ''; }
    open(m, u) { this.pfad = eigen(u); }
    setRequestHeader() {}
    send() {
      if (G._sim.offline) { setTimeout(() => this.onerror && this.onerror(), 300); return; }
      let p = 0; const t = setInterval(() => {
        p = Math.min(100, p + 9); this.upload.onprogress && this.upload.onprogress({ loaded: p, total: 100 });
        if (p >= 100) { clearInterval(t); this.status = 200; this.responseText = 'OK'; this.readyState = 4; this.onload && this.onload(); }
      }, 180);
    }
  };

  // Ton wie daTonAusloesen (da_ton.h): Zeitplan und Pause zählen nur ohne Test
  function tonSpielen(test) {
    const t = G.ton, s = G._sim, n = t.anzahl, jetzt = Date.now();
    if (t.pin < 0) return false;
    if (!test && (!t.an || !G.sensoren.pir || (s.tonZuletzt && jetzt - s.tonZuletzt < t.pause * 1000))) return false;
    let nr = t.modus === 2 ? t.titel : t.modus === 1 ? s.tonLetzter % n + 1 : 1;
    if (t.modus === 0 && n > 1) do nr = 1 + Math.floor(Math.random() * n); while (nr === s.tonLetzter);
    s.tonLetzter = nr; s.tonZuletzt = jetzt;
    const g = t.geste === 3 ? [1, 2, 4][Math.floor(Math.random() * 3)] : t.geste;   // zufällig: zwinkern, rollen oder nicken
    s.tonInfo = `♪ spielt /mp3/${String(nr).padStart(4, '0')}.mp3 bei Lautstärke ${t.vol}${['', ', zwinkert', ', rollt die Augen', '', ', nickt'][g]}${test ? ' (Test)' : ''}`;
    if (g === 1) s.zwinkern = jetzt;                                   // sim.js lässt ein Auge zwinkern
    if (g === 2) s.rollen = jetzt;                                     // sim.js lässt die Augen rollen
    if (g === 4) s.nicken = jetzt;                                     // sim.js lässt die Augen nicken
    return true;
  }

  window.DA_SIM = {
    bewegung: () => { const ok = tonSpielen(false); if (!ok) G._sim.tonInfo = G.ton.an && G.sensoren.pir ? 'Bewegung: Pause läuft, kein Ton' : 'Bewegung: kein Ton (Ton oder Bewegungsmelder aus)'; melden('sim'); },
    G: () => G, an: f => hoerer.push(f), melden, neu: () => { G = neu(); melden('neu'); },
    setze: (f) => { f(G); melden('sim'); },
  };
})();
