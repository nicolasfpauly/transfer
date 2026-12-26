import subprocess as sp, lzma, pathlib, hashlib, gzip
from bundle import code, render
P=pathlib.Path
for key,path in [('a','../r246.op1'),('b','../Transfer-2.0.0-HK27.op1')]:
 P(key+'.raw').write_bytes(lzma.decompress(P(path).read_bytes()[4:]))
import layout
sp.run(['c++','-O3','-std=c++17','delta.cpp','-o','make-delta'],check=True)
sp.run(['./make-delta'],check=True)
P('delta.gz').write_bytes(sp.check_output(['gzip','-9','-n','-c','delta']))
sp.run(['node','test.cjs'],check=True)
P('Transfer-2.0.0.html').write_text(render())
sp.run(['node','verify.cjs'],check=True)
