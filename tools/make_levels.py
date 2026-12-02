#!/usr/bin/env python3
"""Macht aus tools/levels.txt die Datei GeoBounc/blevels.goh.

Jede Zeile wird mit Luft auf die volle Breite gebracht, links, rechts und
oben kommt ein Ziegelrand dazu. Namen werden in den GEOS-Zeichensatz
umgesetzt (oktal, weil goc nach \\x8a auch folgende Hex-Ziffern liest).
Aufruf:  python3 make_levels.py"""
import os

here = os.path.dirname(os.path.abspath(__file__))
GEOS = {'ä': 0o212, 'ö': 0o232, 'ü': 0o237, 'ß': 0o247,
        'Ä': 0o200, 'Ö': 0o205, 'Ü': 0o206}


def geos(s):
    return ''.join('\\%03o' % GEOS[ch] if ch in GEOS else ch for ch in s)


def read_levels():
    levels, cur = [], None
    for line in open(os.path.join(here, 'levels.txt'), encoding='utf-8'):
        line = line.rstrip('\n')
        if line.startswith('#') and cur is None:
            continue
        if line.startswith('= '):
            cur = (line[2:].strip(), [])
            levels.append(cur)
        elif line.strip() and cur is not None:
            cur[1].append(line.strip())
    out = []
    for name, rows in levels:
        w = max(len(r) for r in rows)
        rows = ['#' + r.ljust(w, '.') + '#' for r in rows]
        rows.insert(0, '#' * (w + 2))
        out.append((name, rows))
    return out


def main():
    levels = read_levels()
    p = ['/* Erzeugt von tools/make_levels.py aus tools/levels.txt - nicht von Hand aendern */\n',
         '\n@start LevelData, data;\n\n']
    for i, (name, rows) in enumerate(levels):
        assert len(rows) <= 24 and len(rows[0]) <= 128, name
        p.append('/* %d: %s (%d x %d) */\n' % (i + 1, name, len(rows[0]), len(rows)))
        p.append('@chunk char Level%d[] =\n' % (i + 1))
        p.append('\n'.join('    "%s%s"' % (r, '|' if k < len(rows) - 1 else '')
                           for k, r in enumerate(rows)))
        p.append(';\n\n')
    p.append('/* Namen der Level (im ResEdit uebersetzbar) */\n')
    p.append('@chunk char StrLevelNames[] = "%s";\n\n' % geos('|'.join(n for n, _ in levels)))
    p.append('@end LevelData;\n\n')
    p.append('#define NUM_LEVELS %d\n' % len(levels))
    open(os.path.join(here, '..', 'GeoBounc', 'blevels.goh'), 'w').write(''.join(p))
    for i, (name, rows) in enumerate(levels):
        print('%d %-16s %3d x %2d  Ringe %d' % (i + 1, name, len(rows[0]), len(rows),
                                             sum(r.count('O') for r in rows)))


if __name__ == '__main__':
    main()
