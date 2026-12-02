#!/usr/bin/env python3
"""Holt die Level aus GeoBounc/blevels.goh als C-Strings (levels_gen.h)."""
import re, os
here = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(here, '..', 'GeoBounc', 'blevels.goh')).read()
lv = re.findall(r'@chunk char (Level\d+)\[\]\s*=\s*((?:"[^"]*"\s*)+);', s)
nm = re.search(r'@chunk char StrLevelNames\[\]\s*=\s*("[^"]*");', s).group(1)
out = ['static const char *const levelSrc[] = {']
out += ['    %s,' % v for _, v in lv]
out += ['};', '#define NUM_LEVELS %d' % len(lv), 'static const char levelNames[] = %s;' % nm]
open(os.path.join(here, 'levels_gen.h'), 'w').write('\n'.join(out) + '\n')
