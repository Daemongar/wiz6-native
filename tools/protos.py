#!/usr/bin/env python3
"""Write src/game/funcs.h: a prototype for every function of the game. Run it after adding or changing one."""
import glob, os, re
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'game')
ORDER = 'main sys window msg util sound init shared mazeview base maze event mele pops exec1 exec2 trea pcmk cvw1 cvw2 cvw3 npc talk dopt'.split()
names = [os.path.basename(f)[:-2] for f in sorted(glob.glob(D + '/*.c'))]
out = '/* Made by tools/protos.py. */\n\n'
for n in [n for n in ORDER if n in names] + [n for n in names if n not in ORDER]:
    text = re.sub(r'/\*.*?\*/', '', open(f'{D}/{n}.c').read(), flags=re.S)
    p = [m[1] for m in re.finditer(r'^((?!static|#)\w[^;{}=]*\))\n\{', text, re.M)]
    if p:
        out += f'/* {n}.c */\n' + ''.join(re.sub(r'\s+', ' ', x) + ';\n' for x in p) + '\n'
open(D + '/funcs.h', 'w').write(out.rstrip('\n') + '\n')
