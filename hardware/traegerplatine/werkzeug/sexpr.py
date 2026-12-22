# Kleiner Leser/Schreiber für KiCad-S-Expressions (Schaltplan, Symbole, Footprints).
# Zeichenketten in Anführungszeichen werden als Q gespeichert, damit sie beim Schreiben wieder Anführungszeichen bekommen.
import re


class Q(str):
    """Zeichenkette, die in der Datei in Anführungszeichen stand."""


_TOKEN = re.compile(r'\s*(?:(\()|(\))|"((?:[^"\\]|\\.)*)"|([^\s()"]+))', re.S)


def lesen(text):
    stapel, akt, pos = [], [], 0
    while True:
        m = _TOKEN.match(text, pos)
        if not m or m.end() == pos:
            break
        pos = m.end()
        auf, zu, zk, atom = m.groups()
        if auf:
            stapel.append(akt)
            akt = []
        elif zu:
            fertig = akt
            akt = stapel.pop()
            akt.append(fertig)
        elif zk is not None:
            akt.append(Q(zk.replace('\\"', '"').replace('\\\\', '\\')))
        else:
            akt.append(atom)
    assert not stapel, 'Klammern unausgeglichen'
    return akt[0]


def _atom(a):
    if isinstance(a, Q):
        return '"' + a.replace('\\', '\\\\').replace('"', '\\"') + '"'
    if isinstance(a, float):
        s = ('%.4f' % a).rstrip('0').rstrip('.')
        return '0' if s in ('-0', '') else s
    return str(a)


def schreiben(e, tiefe=0):
    if not isinstance(e, list):
        return _atom(e)
    einfach = all(not isinstance(x, list) for x in e)
    if einfach:
        return '(' + ' '.join(_atom(x) for x in e) + ')'
    ein = '\t' * (tiefe + 1)
    teile = []
    for x in e:
        teile.append(schreiben(x, tiefe + 1) if isinstance(x, list) else _atom(x))
    kopf = []
    while teile and not isinstance(e[len(kopf)], list):
        kopf.append(teile.pop(0))
    return '(' + ' '.join(kopf) + '\n' + ''.join(ein + t + '\n' for t in teile) + '\t' * tiefe + ')'


def kinder(e, name):
    return [x for x in e if isinstance(x, list) and x and x[0] == name]


def kind(e, name):
    k = kinder(e, name)
    return k[0] if k else None
