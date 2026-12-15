#!/usr/bin/env python3
"""Validate driver expectations independently of ObjID hardware and simulation."""
from pathlib import Path
import subprocess
import tempfile
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
    for name in ('treeadd','bisort','perimeter','tsp'):
        sources={'treeadd':[root/'../treeadd/src/node.c',root/'../treeadd/src/par-alloc.c'],
                 'bisort':[root/'../bisort/src/bitonic.c'],
                 'perimeter':[root/'../perimeter/src/main.c',root/'../perimeter/src/maketree.c'],
                 'tsp':[root/'../tsp/src/tsp.c']}[name]
        for levels in {'treeadd':(5,7,9,11),'bisort':(5,7,9),'perimeter':(3,4,5,6,7),'tsp':(3,4,5,6,7,8,9)}[name]:
            output=Path(tmp)/name
            subprocess.run(['cc','-O2','-DCHERID_STUDY','-DTORONTO',f'-DLEVELS={levels}',
                            str(root/(name+'.c')),str(root/'native_checks.c'),
                            *map(str,sources),'-lm','-o',str(output)],check=True)
            subprocess.run([str(output)],check=True)
            print(f'PASS {name} levels={levels}')
