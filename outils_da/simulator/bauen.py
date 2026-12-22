#!/usr/bin/env python3
# Baut den App-Simulator: die echte App aus src/page_web.h plus simuliertes Gerät (geraet.js), Vorschau und
# Testfälle (sim.js, sim.css) als eine HTML-Seite. Aufruf: python3 outils_da/simulator/bauen.py <ziel.html>
# Die Seite enthält die Lizenzangaben (PolyForm Noncommercial 1.0.0 und Required Notice), weil sie weitergegeben wird.
import os
import re
import sys

HIER = os.path.dirname(os.path.abspath(__file__))
WURZEL = os.path.dirname(os.path.dirname(HIER))


def lesen(*teile):
    return open(os.path.join(*teile), encoding='utf-8').read()


def main():
    ziel = sys.argv[1]
    quelle = lesen(WURZEL, 'src', 'page_web.h')
    html = re.search(r'R"=====\((.*)\)====="', quelle, re.S).group(1)
    version = re.search(r'#define VERSION_RENNE\s+"([^"]+)"', lesen(WURZEL, 'src', 'da_config.h')).group(1)
    notiz = [z for z in lesen(WURZEL, 'LICENSE').splitlines() if z.startswith('Required Notice:')][0]

    geraet = lesen(HIER, 'geraet.js').replace("version: '1.9-da.7'", "version: '%s'" % version)
    kopf = ('<title>Display-Augen App-Simulator</title>\n'
            '<meta name="claude:search" content="Testversion der Display-Augen-Web-App mit einem simulierten Gerät im '
            'Browser. Man bedient die App wie am Handy und sieht daneben zwei runde Augen-Displays und die Nase reagieren. '
            'Testfälle wie Ersteinrichtung über den Hotspot, verfügbares Update oder fehlendes Gerät lassen sich '
            'umschalten. Ähnlich einem Geräte-Emulator.">\n'
            '<style>\n' + lesen(HIER, 'sim.css') + '</style>\n'
            '<script>\n' + geraet + '</script>\n')
    html = html.replace('<title>…</title>', kopf, 1)
    # Icons liegen auf dem Gerät: im Simulator weglassen
    html = re.sub(r'<link rel="(icon|apple-touch-icon)"[^>]*>', '', html)
    band = ('<p id="simBand">Testversion mit simuliertem Gerät · Display-Augen %s, nicht-kommerzielle Bearbeitung von '
            'GlowEyes (keine offizielle Version) · Lizenz <a href="https://polyformproject.org/licenses/noncommercial/1.0.0">'
            'PolyForm Noncommercial 1.0.0</a> · %s</p>' % (version, notiz.replace('(', '(').replace('&', '&amp;')))
    html = html.replace('<body class="wait">', '<body class="wait">' + band, 1)
    html = html.replace('</body>', '<script>\n' + lesen(HIER, 'sim.js') + '</script>\n</body>', 1)
    assert html.count('Display-Augen App-Simulator') == 1 and 'DA_SIM' in html
    open(ziel, 'w', encoding='utf-8').write(html)
    print(ziel)


if __name__ == '__main__':
    main()
