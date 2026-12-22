#!/usr/bin/env python3
"""levels/NN.txt и levels/names -> C. usage: mklevels.py levels.c"""
import glob, json, sys
names = [l.rstrip('\n').split('|') for l in open('levels/names', encoding='utf-8')]
files = sorted(glob.glob('levels/*.txt')); assert len(files) == len(names) == 24
s = lambda t: json.dumps(t, ensure_ascii=False)
with open(sys.argv[1], 'w', encoding='utf-8') as f:
    f.write('#include "levels.h"\nconst struct pz_text pz_levels[PZ_N] = {\n' + ''.join(f'\t{{ {s(r)}, {s(e)},\n\t  {s(open(p).read())} }},\n' for (r, e), p in zip(names, files)) + '};\n')
