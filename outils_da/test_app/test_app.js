// Test der App (src/page_web.h) gegen ein nachgebautes Gerät, das /etat, /scan, /reseau, /figure, /sensoren und /ton wie die Firmware beantwortet.
// Aufruf: outils_da/test_app/test_app.sh (zieht die Seite aus page_web.h und startet Chromium ohne Fenster)
const http = require('http');
const fs = require('fs');
const { chromium } = require(process.env.PW_CORE);

const html = fs.readFileSync(process.argv[2], 'utf8');
let scen = 'ok', etat, offlineBis = 0, reseauPosts = [], figurPosts = [], sensorPosts = [], tonPosts = [], rollPosts = 0, nickPosts = 0, iobPosts = [], angefragt = [];

function frisch() {
  offlineBis = 0;
  etat = {
    nom: 'GlowEyes', creature: 'renne', creatures: ['renne'], hote_local: 'gloweyes', langue: '', styles: ['réaliste', 'manga', 'chibi'],
    version: '1.9-da.2', credit: 'GlowEyes by 3DPrint My Idea', carte: 'xiao_s3', depot: 'ssbingo/Display-Augen',
    yeux: { state: 'ON', brightness: 190, color: { r: 120, g: 70, b: 30 }, color_mode: 'rgb', effect: 'brun' },
    nez: { state: 'ON', brightness: 140, color: { r: 255, g: 12, b: 0 }, color_mode: 'rgb', effect: 'pulsation' },
    anim: { caractere: 1, caractere_nom: 'normal', style: 0, style_nom: 'réaliste' },
    prog: { actif: false, tz: 'CET-1CEST,M3.5.0,M10.5.0/3', heure: 0, voulu: -1, max: 6, plages: [] },
    reseau: { ssid: '', mdp_ok: false, connecte: false, ip: '', hote: '', port: 1883, util: '', mqmdp_ok: false, mqtt: false, bat_ext: true },
    maj: { derniere: '', notes: '', erreur: '', dispo: false, en_cours: false },
    teintes: [{ n: 'brun', c: [120, 70, 30] }, { n: 'bleu', c: [40, 90, 160] }],
    effets: ['fixe', 'pulsation', 'clignote', 'scintille', 'arc-en-ciel'],
    pa_min: 0, pa: true, da: { sta: 'aucun', raison: 0, pa: true, pa_arret_s: -1 },
    figure: { face: false, stellung: 'seitlich', paup: '#cdb6a7' },
    sensoren: { pir: false, akku: false, pir_pin: 8, akku_pin: 1 },
    ton: { an: false, modus: 0, modus_n: 'zufällig', titel: 1, vol: 20, pause: 30, anzahl: 1, geste: 1, geste_n: 'zwinkern', pin: 44 },
    iobroker: false, id: 'a1b2c3',
  };
}

const srv = http.createServer((req, res) => {
  if (Date.now() < offlineBis && req.url !== '/') { req.socket.destroy(); return; }   // Neustart
  angefragt.push(req.url);
  if (req.url === '/') { res.writeHead(200, { 'Content-Type': 'text/html' }); res.end(html); return; }
  if (req.url === '/etat') { res.writeHead(200, { 'Content-Type': 'application/json' }); res.end(JSON.stringify(etat)); return; }
  if (req.url === '/scan') { res.writeHead(200, { 'Content-Type': 'application/json' }); res.end(JSON.stringify(['HeimNetz', 'Nachbar'])); return; }
  if (req.url === '/reseau' && req.method === 'POST') {
    let b = ''; req.on('data', c => b += c); req.on('end', () => {
      const o = JSON.parse(b); reseauPosts.push(o);
      res.writeHead(200, { 'Content-Type': 'text/plain' }); res.end('OK');
      offlineBis = Date.now() + 3000;                                                // Gerät startet neu
      etat.reseau.ssid = o.ssid;
      if (scen === 'ok') { etat.da = { sta: 'ok', raison: 0, pa: true, pa_arret_s: 95 }; etat.reseau.connecte = true; etat.reseau.ip = '192.168.1.57'; }
      else if (scen === 'mdp') etat.da = { sta: 'mdp', raison: 15, pa: true, pa_arret_s: -1 };
      else if (scen === 'reseau') etat.da = { sta: 'reseau', raison: 201, pa: true, pa_arret_s: -1 };
    });
    return;
  }
  if (req.url === '/figure' && req.method === 'POST') {
    let b = ''; req.on('data', c => b += c); req.on('end', () => {
      const o = JSON.parse(b); figurPosts.push(o);
      if ('face' in o) { etat.figure.face = o.face; etat.figure.stellung = o.face ? 'vorne' : 'seitlich'; }
      if ('brauen' in o) etat.figure.brauen = o.brauen;
      if (o.paup) etat.figure.paup = '#' + [o.paup.r, o.paup.g, o.paup.b].map(v => v.toString(16).padStart(2, '0')).join('');
      res.writeHead(200, { 'Content-Type': 'application/json' }); res.end(JSON.stringify(etat));
    });
    return;
  }
  if (req.url === '/sensoren' && req.method === 'POST') {
    let b = ''; req.on('data', c => b += c); req.on('end', () => {
      const o = JSON.parse(b); sensorPosts.push(o);
      if ('pir' in o) etat.sensoren.pir = o.pir;
      if ('akku' in o) { etat.sensoren.akku = o.akku; if (o.akku) etat.batterie = 3920; else delete etat.batterie; }
      res.writeHead(200, { 'Content-Type': 'application/json' }); res.end(JSON.stringify(etat));
    });
    return;
  }
  if (req.url === '/ton' && req.method === 'POST') {
    let b = ''; req.on('data', c => b += c); req.on('end', () => {
      const o = JSON.parse(b); tonPosts.push(o);
      for (const k of ['an', 'modus', 'titel', 'vol', 'pause', 'anzahl', 'geste']) if (k in o) etat.ton[k] = o[k];
      etat.ton.modus_n = ['zufällig', 'nächster', 'fest'][etat.ton.modus];
      res.writeHead(200, { 'Content-Type': 'application/json' }); res.end(JSON.stringify(etat));
    });
    return;
  }
  if (req.url === '/iobroker' && req.method === 'POST') {
    let b = ''; req.on('data', c => b += c); req.on('end', () => {
      const o = JSON.parse(b); iobPosts.push(o); if (typeof o.an === 'boolean') etat.iobroker = o.an;
      res.writeHead(200, { 'Content-Type': 'application/json' }); res.end(JSON.stringify(etat));
    });
    return;
  }
  if (req.url === '/rollen' && req.method === 'POST') rollPosts++;
  if (req.url === '/nicken' && req.method === 'POST') nickPosts++;
  if (req.method === 'POST') { res.writeHead(204); res.end(); return; }
  res.writeHead(404); res.end();
});

const fehler = [];
const pruefe = (ok, was) => { console.log((ok ? 'OK    ' : 'FEHLER') + ' ' + was); if (!ok) fehler.push(was); };

(async () => {
  await new Promise(r => srv.listen(0, '127.0.0.1', r));
  const url = `http://127.0.0.1:${srv.address().port}/`;
  const browser = await chromium.launch({ executablePath: process.env.CHROMIUM });
  const neu = async (lang) => {
    const ctx = await browser.newContext({ locale: 'en-US' });                       // Handy auf Englisch: Standard muss trotzdem Deutsch sein
    const p = await ctx.newPage();
    p.on('pageerror', e => pruefe(false, 'JS-Fehler: ' + e.message));
    if (lang) await p.addInitScript(l => localStorage.setItem('lang', l), lang);
    await p.goto(url); return p;
  };
  const text = (p, sel) => p.locator(sel).innerText();
  const sichtbar = (p, sel) => p.locator(sel).isVisible();

  // 1. Neues Gerät, Standard Deutsch, Einrichtung erfolgreich
  frisch(); scen = 'ok';
  let p = await neu();
  await p.waitForSelector('#setup', { state: 'visible' });
  pruefe(await text(p, '#suT') === 'WLAN einrichten', 'Einrichtungsseite auf Deutsch (Handy auf Englisch)');
  pruefe(!(await sichtbar(p, 'main')) && !(await sichtbar(p, 'nav')), 'App dahinter ausgeblendet');
  await p.waitForFunction(() => document.querySelectorAll('#suList option').length >= 3);
  const opts = await p.locator('#suList option').allInnerTexts();
  pruefe(opts.includes('HeimNetz') && opts.some(o => o.startsWith('Anderes')), 'WLAN-Liste aus /scan + verstecktes WLAN: ' + opts.join(' | '));
  pruefe((await text(p, '#suIntro')).includes('GlowEyes verbindet sich'), 'Gerätename im Einleitungstext');
  await p.selectOption('#suList', 'HeimNetz'); await p.fill('#suPass', 'geheim123'); await p.click('#suGo');
  await p.waitForFunction(() => document.getElementById('suText').innerText.includes('startet neu'));
  pruefe(true, 'Wartemeldung nach „Verbinden“');
  pruefe(JSON.stringify(reseauPosts.at(-1)) === '{"ssid":"HeimNetz","mdp":"geheim123"}', 'POST /reseau mit WLAN und Passwort');
  await p.reload();                                                                  // Neuladen während des Wartens
  await p.waitForFunction(() => document.getElementById('suText').innerText.includes('Verbunden mit'), null, { timeout: 25000 });
  const ok = await text(p, '#suText');
  pruefe(ok.includes('http://gloweyes.local') && ok.includes('192.168.1.57') && ok.includes('95 Sekunden'), 'Erfolg mit Adresse und Hotspot-Abschaltzeit (auch nach Neuladen)');
  await p.click('#suBtns button');
  pruefe(await sichtbar(p, 'main') && !(await sichtbar(p, '#setup')), '„Weiter zur App“ zeigt die App');
  pruefe((await p.locator('nav').innerText()).includes('Einstellungen'), 'App-Reiter auf Deutsch');
  pruefe((await p.locator('#lang button.on').innerText()) === 'Deutsch', 'Sprachwahl: Deutsch aktiv');
  await p.context().close();

  // 2. Falsches Passwort, dann erneut versuchen
  frisch(); scen = 'mdp';
  p = await neu();
  await p.waitForFunction(() => document.querySelectorAll('#suList option').length >= 3);
  await p.selectOption('#suList', 'HeimNetz'); await p.fill('#suPass', 'falsch'); await p.click('#suGo');
  await p.waitForFunction(() => document.getElementById('suText').innerText.includes('falsch'), null, { timeout: 25000 });
  pruefe((await text(p, '#suText')).includes('Das Passwort für HeimNetz ist falsch'), 'Meldung falsches Passwort');
  await p.locator('#suBtns button', { hasText: 'Nochmal versuchen' }).click();
  await p.waitForFunction(() => document.querySelectorAll('#suList option').length >= 3);
  pruefe(await sichtbar(p, '#suForm') && (await p.inputValue('#suList')) === 'HeimNetz' && (await p.inputValue('#suPass')) === '', 'Erneut versuchen: Formular, WLAN vorausgewählt, Passwort leer');
  await p.context().close();

  // 3. Netz nicht gefunden, verstecktes WLAN, Französisch
  frisch(); scen = 'reseau';
  p = await neu('fr');
  await p.waitForFunction(() => document.querySelectorAll('#suList option').length >= 3);
  pruefe(await text(p, '#suT') === 'Configurer le WiFi', 'Französisch wählbar');
  await p.selectOption('#suList', '\u0000');
  pruefe(await sichtbar(p, '#suOtherF'), 'Feld für verstecktes WLAN erscheint');
  await p.fill('#suOther', 'Versteckt'); await p.fill('#suPass', 'x'); await p.click('#suGo');
  await p.waitForFunction(() => document.getElementById('suText').innerText.includes('introuvable'), null, { timeout: 25000 });
  pruefe((await text(p, '#suText')).includes('Versteckt'), 'Meldung WLAN nicht gefunden (verstecktes WLAN)');
  await p.context().close();

  // 4. Ohne WLAN weiter, bleibt nach Neuladen; Englisch
  frisch(); scen = 'ok';
  p = await neu('en');
  await p.waitForSelector('#setup', { state: 'visible' });
  pruefe(await text(p, '#suT') === 'Set up WiFi', 'Englisch wählbar');
  await p.click('#suSkip');
  await p.reload(); await p.waitForTimeout(1500);
  pruefe(await sichtbar(p, 'main') && !(await sichtbar(p, '#setup')), '„Ohne WLAN weiter“ bleibt nach Neuladen');
  await p.context().close();

  // 5. Gerät antwortet nach dem Speichern nicht mehr (Zeitüberschreitung)
  frisch(); scen = 'ok';
  p = await neu();
  await p.waitForFunction(() => document.querySelectorAll('#suList option').length >= 3);
  await p.addInitScript(() => { const n = Date.now; Date.now = () => n() + 130000; });   // nach Neuladen: 130 s später
  offlineBis = Date.now() + 3600e3;
  await p.selectOption('#suList', 'HeimNetz'); await p.click('#suGo');
  await p.reload();
  await p.waitForFunction(() => document.getElementById('suText').innerText.includes('antwortet nicht'), null, { timeout: 15000 });
  pruefe(true, 'Zeitüberschreitung: „antwortet nicht“ mit Nochmal versuchen');
  await p.context().close();

  // 6. Figurenprofil: Augenstellung, Lidfarbe, neutrales Gesicht, Texte mit dem Namen
  frisch(); etat.reseau.ssid = 'HeimNetz'; etat.reseau.connecte = true; etat.da.sta = 'ok'; etat.nom = 'Wichtel'; angefragt = [];
  p = await neu();
  await p.waitForSelector('main', { state: 'visible' });
  await p.locator('nav button').nth(3).click();
  pruefe((await text(p, '#figStL')) === 'Augenstellung' && (await p.locator('#figSt button.on').innerText()) === 'Seitlich', 'Augenstellung „Seitlich“ aktiv');
  pruefe((await text(p, '#figStN')).includes('gespiegelt'), 'Erklärung zur seitlichen Stellung');
  pruefe(await p.evaluate(() => getComputedStyle(document.documentElement).getPropertyValue('--skin').trim()) === '#cdb6a7', 'Lidfarbe als --skin gesetzt');
  pruefe(await p.locator('#logo .lid').count() === 2 && await p.locator('#logo image').count() === 0, 'Neutrales Gesicht: zwei Augen mit Lid, kein Bild');
  await p.locator('#figSt button', { hasText: 'Vorne' }).click();
  await p.waitForFunction(() => document.querySelector('#figSt button.on')?.innerText === 'Vorne');
  pruefe(JSON.stringify(figurPosts.at(-1)) === '{"face":true}', 'POST /figure {face:true}');
  pruefe((await text(p, '#figStN')).includes('dieselbe Richtung'), 'Erklärung wechselt auf vorne');
  const lids = await p.locator('#figLid .tile small').allInnerTexts();
  pruefe(lids.join(',') === 'Haut,Weiß,Beige,Braun,Grau,Schwarz,Eigene', 'Lidfarben-Auswahl: ' + lids.join(','));
  pruefe(await p.locator('#figLid .tile.on small').innerText() === 'Haut', 'Aktuelle Lidfarbe „Haut“ markiert');
  await p.locator('#figLid .tile', { hasText: 'Schwarz' }).click();
  await p.waitForFunction(() => getComputedStyle(document.documentElement).getPropertyValue('--skin').trim() === '#221e20');
  pruefe(JSON.stringify(figurPosts.at(-1)) === '{"paup":{"r":34,"g":30,"b":32}}', 'POST /figure Lidfarbe Schwarz, Gesicht färbt sich um');
  pruefe((await text(p, 'h2[data-t="who"]')) === 'Figur und Name', 'Karte heißt „Figur und Name“');
  pruefe((await text(p, '#batHint')).includes('Wichtel'), 'Texte nennen den Namen der Figur statt „das Rentier“');
  pruefe(!angefragt.some(u => u.includes('renne')), 'kein Abruf des Rentier-Bildes');
  pruefe((await text(p, '#figBrL')) === 'Augenbrauen & Mimik' && !(await p.isChecked('#figBr')), 'Schalter „Augenbrauen & Mimik“, aus');
  await p.locator('#figBr + span').click();
  await p.waitForFunction(() => document.getElementById('figBr').checked);
  pruefe(JSON.stringify(figurPosts.at(-1)) === '{"brauen":true}', 'POST /figure {brauen:true}');
  await p.waitForTimeout(5500);
  pruefe(await p.isChecked('#figBr'), 'Schalter bleibt nach Statusabfrage an');
  await p.context().close();

  // 7. Sensoren: Bewegungsmelder und Akkumessung schaltbar, Karte nur mit Pins
  frisch(); etat.reseau.ssid = 'HeimNetz'; etat.reseau.connecte = true; etat.da.sta = 'ok'; etat.nom = 'Wichtel';
  p = await neu();
  await p.waitForSelector('main', { state: 'visible' });
  await p.locator('nav button').nth(3).click();
  pruefe(await p.isVisible('#sensCard') && (await text(p, '#sensT')) === 'Sensoren', 'Karte „Sensoren“ sichtbar');
  pruefe((await text(p, '#pirL')) === 'Bewegungsmelder' && !(await p.isChecked('#pirOn')), 'Schalter Bewegungsmelder, aus');
  pruefe((await text(p, '#pirN')).includes('Wichtel') && (await text(p, '#akkuN')).includes('3,4 V'), 'Hinweise nennen Figur und Abschaltschwelle');
  await p.locator('#pirOn + span').click();
  await p.waitForFunction(() => document.getElementById('pirOn').checked);
  pruefe(JSON.stringify(sensorPosts.at(-1)) === '{"pir":true}', 'POST /sensoren {pir:true}');
  await p.locator('#akkuOn + span').click();
  await p.waitForFunction(() => document.getElementById('akkuOn').checked);
  pruefe(JSON.stringify(sensorPosts.at(-1)) === '{"akku":true}', 'POST /sensoren {akku:true}');
  await p.waitForTimeout(5500);
  pruefe(await p.isChecked('#pirOn') && await p.isChecked('#akkuOn'), 'Schalter bleiben nach Statusabfrage an');
  await p.context().close();
  frisch(); etat.reseau.ssid = 'HeimNetz'; etat.reseau.connecte = true; etat.da.sta = 'ok';
  etat.sensoren = { pir: false, akku: false, pir_pin: -1, akku_pin: -1 };
  p = await neu();
  await p.waitForSelector('main', { state: 'visible' });
  await p.locator('nav button').nth(3).click();
  pruefe(!(await p.isVisible('#sensCard')), 'ohne Pins keine Sensor-Karte');
  p.setDefaultTimeout(5000); await p.evaluate(() => { localStorage.setItem('lang', 'en'); }); await p.reload();
  await p.waitForSelector('main', { state: 'visible' });
  pruefe((await text(p, '#sensT')) === 'Sensors', 'Englisch: „Sensors“');
  await p.context().close();

  // 7b. Knopf „Augen rollen“ neben Blinzeln und Zwinkern (POST /rollen), dreisprachig
  frisch(); etat.reseau.ssid = 'HeimNetz'; etat.reseau.connecte = true; etat.da.sta = 'ok';
  p = await neu();
  await p.waitForSelector('main', { state: 'visible' });
  pruefe((await p.locator('#eyesActs .act').allTextContents()).join() === 'Blinzeln,Zwinkern,Augen rollen,Nicken', 'Knöpfe Blinzeln/Zwinkern/Augen rollen/Nicken');
  { const n = rollPosts; await p.locator('#roll').click(); await p.waitForTimeout(300); pruefe(rollPosts === n + 1, 'Augen rollen: POST /rollen'); }
  { const n = nickPosts; await p.locator('#nod').click(); await p.waitForTimeout(300); pruefe(nickPosts === n + 1, 'Nicken: POST /nicken'); }
  await p.evaluate(() => { localStorage.setItem('lang', 'en'); }); await p.reload(); await p.waitForSelector('main', { state: 'visible' });
  pruefe((await text(p, '#roll')) === 'Roll eyes' && (await text(p, '#nod')) === 'Nod', 'Englisch: „Roll eyes“, „Nod“');
  await p.evaluate(() => { localStorage.setItem('lang', 'fr'); }); await p.reload(); await p.waitForSelector('main', { state: 'visible' });
  pruefe((await text(p, '#roll')) === 'Rouler des yeux' && (await text(p, '#nod')) === 'Hocher la tête', 'Französisch: „Rouler des yeux“, „Hocher la tête“');
  await p.context().close();
  // 7c. Schalter „ioBroker-Themen“ in der Karte Home Assistant · ioBroker (POST /iobroker), dreisprachig
  frisch(); etat.reseau.ssid = 'HeimNetz'; etat.reseau.connecte = true; etat.da.sta = 'ok';
  p = await neu();
  await p.waitForSelector('main', { state: 'visible' });
  pruefe((await text(p, '#iobL')) === 'ioBroker-Themen' && (await text(p, '#iobN')).includes('ioBroker-Adapter „mqtt“'), 'ioBroker-Schalter: Text Deutsch');
  pruefe(!(await p.locator('#iobOn').isChecked()), 'ioBroker-Schalter: aus wie /etat');
  await p.locator('nav button').nth(3).click();
  await p.evaluate(() => { const d = document.querySelector('#iobOn').closest('details'); if (d) d.open = true; });
  await p.locator('#iobOn + span').click(); await p.waitForTimeout(400);
  pruefe(JSON.stringify(iobPosts.at(-1)) === '{"an":true}', 'POST /iobroker {an:true}');
  pruefe(await p.locator('#iobOn').isChecked(), 'ioBroker-Schalter: an nach Antwort');
  await p.evaluate(() => { localStorage.setItem('lang', 'en'); }); await p.reload(); await p.waitForSelector('main', { state: 'visible' });
  pruefe((await p.locator('#iobL').textContent()) === 'ioBroker topics', 'Englisch: „ioBroker topics“');
  await p.evaluate(() => { localStorage.setItem('lang', 'fr'); }); await p.reload(); await p.waitForSelector('main', { state: 'visible' });
  pruefe((await p.locator('#iobL').textContent()) === 'Sujets ioBroker', 'Französisch: „Sujets ioBroker“');
  await p.context().close();
  // 8. Ton bei Bewegung: Schalter, Modus, fester Titel nur bei „Fest“, Zahlen, Lautstärke, Test; Karte nur mit Pin
  frisch(); etat.reseau.ssid = 'HeimNetz'; etat.reseau.connecte = true; etat.da.sta = 'ok';
  p = await neu();
  await p.waitForSelector('main', { state: 'visible' });
  await p.locator('nav button').nth(3).click();
  pruefe(await p.isVisible('#tonCard') && (await text(p, '#tonT')) === 'Ton bei Bewegung', 'Karte „Ton bei Bewegung“ sichtbar');
  pruefe(!(await p.isChecked('#tonOn')) && !(await p.isVisible('#tonNr')), 'aus, fester Titel verborgen');
  pruefe((await p.locator('#tonMod button').allTextContents()).join() === 'Zufällig,Nächster,Fest', 'Modi Zufällig/Nächster/Fest');
  await p.locator('#tonOn + span').click();
  await p.waitForFunction(() => document.getElementById('tonOn').checked);
  pruefe(JSON.stringify(tonPosts.at(-1)) === '{"an":true}', 'POST /ton {an:true}');
  pruefe((await text(p, '#tonGesL')) === 'Geste beim Ton' && (await p.locator('#tonGes button').allTextContents()).join() === 'Keine,Zwinkern,Rollen,Nicken,Zufällig'
    && (await p.locator('#tonGes button.on').textContent()) === 'Zwinkern', 'Auswahl „Geste beim Ton“, Zwinkern gewählt');
  await p.locator('#tonGes button').nth(2).click();
  await p.waitForFunction(() => document.querySelector('#tonGes button.on')?.textContent === 'Rollen');
  pruefe(JSON.stringify(tonPosts.at(-1)) === '{"geste":2}', 'POST /ton {geste:2}');
  await p.locator('#tonGes button').nth(3).click();
  await p.waitForFunction(() => document.querySelector('#tonGes button.on')?.textContent === 'Nicken');
  pruefe(JSON.stringify(tonPosts.at(-1)) === '{"geste":4}', 'Nicken: POST /ton {geste:4}');
  await p.locator('#tonGes button').nth(4).click();
  await p.waitForFunction(() => document.querySelector('#tonGes button.on')?.textContent === 'Zufällig');
  pruefe(JSON.stringify(tonPosts.at(-1)) === '{"geste":3}', 'Zufällig: POST /ton {geste:3}');
  await p.locator('#tonGes button').nth(2).click();
  await p.waitForFunction(() => document.querySelector('#tonGes button.on')?.textContent === 'Rollen');
  await p.locator('#tonMod button').nth(2).click();
  await p.waitForSelector('#tonNr', { state: 'visible' });
  pruefe(JSON.stringify(tonPosts.at(-1)) === '{"modus":2}', 'POST /ton {modus:2}, fester Titel sichtbar');
  await p.fill('#tonNr', '7'); await p.locator('#tonNr').press('Tab');
  await p.waitForFunction(() => true); await p.waitForTimeout(300);
  pruefe(JSON.stringify(tonPosts.at(-1)) === '{"titel":7}', 'POST /ton {titel:7}');
  await p.fill('#tonAnz', '12'); await p.locator('#tonAnz').press('Tab'); await p.waitForTimeout(300);
  pruefe(JSON.stringify(tonPosts.at(-1)) === '{"anzahl":12}', 'POST /ton {anzahl:12}');
  await p.locator('#tonVol').evaluate(e => { e.value = 25; e.dispatchEvent(new Event('change')); }); await p.waitForTimeout(300);
  pruefe(JSON.stringify(tonPosts.at(-1)) === '{"vol":25}', 'POST /ton {vol:25}');
  await p.locator('#tonTest').click(); await p.waitForTimeout(300);
  pruefe(JSON.stringify(tonPosts.at(-1)) === '{"test":true}', 'Testknopf: POST /ton {test:true}');
  await p.waitForTimeout(5500);
  pruefe(await p.isChecked('#tonOn') && (await p.inputValue('#tonAnz')) === '12' && (await text(p, '#tonVolV')) === '25', 'Werte bleiben nach Statusabfrage');
  await p.evaluate(() => { localStorage.setItem('lang', 'fr'); }); await p.reload();
  await p.waitForSelector('main', { state: 'visible' });
  pruefe((await text(p, '#tonT')) === 'Son au passage' && (await p.locator('#tonGes button.on').textContent()) === 'Rouler', 'Französisch: „Son au passage“, Geste „Rouler“ bleibt');
  await p.context().close();
  frisch(); etat.reseau.ssid = 'HeimNetz'; etat.reseau.connecte = true; etat.da.sta = 'ok'; etat.ton.pin = -1;
  p = await neu();
  await p.waitForSelector('main', { state: 'visible' });
  await p.locator('nav button').nth(3).click();
  pruefe(!(await p.isVisible('#tonCard')), 'ohne DFPlayer keine Ton-Karte');
  await p.context().close();

  await browser.close(); srv.close();
  console.log(fehler.length ? `\n${fehler.length} FEHLER` : '\nalle Prüfungen OK');
  process.exit(fehler.length ? 1 : 0);
})().catch(e => { console.error(e); process.exit(2); });
