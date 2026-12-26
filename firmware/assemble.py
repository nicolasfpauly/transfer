"""Assemble from a freshly built, USB4-patched HK beta 27 snapshot."""
from pathlib import Path
import sys, hashlib
root = Path(sys.argv[1]).resolve()
knl = Path(sys.argv[2]).read_bytes()
dst = Path(sys.argv[3]).resolve()
if dst.exists():
    raise FileExistsError(dst)
build = root / 'build.py'
prefix, sep, _ = build.read_text().partition('members, _ = b.configured_members(config)')
assert sep and (root/'build/generated/patcher/data/manifest.json').is_file()
prefix = prefix.replace("if generated.exists(): p.error('build/generated exists; move it aside before a fresh rebuild')", "").replace('P.make_base(generated, f)', '')
sys.argv = [str(build), '--firmware', str(root/'firmware/op1_246.op1'), '--toolchain', str(root/'toolchain/bfin-gcc/bin'), '--binutils', str(root/'toolchain/bfin/bin')]
exec(compile(prefix, str(build), 'exec'), dict_env := {'__file__':str(build)})
b, R, config = (dict_env[x] for x in ('b','R','config'))
assert dict_env['_exp']['version']=='3.4 beta 27'
config['hidden'] += ['tapes','windwood']
config = R.normalize(config, b.catalog)
own = [('transfer.knl', knl)]
print(b.plugin_memory(config, own=own))
members, _ = b.configured_members(config)
# Use the exact published beta 27 Gin. Local generated tables can differ.
gin = R.checked(root.parent.joinpath('content_gin.knl').read_bytes(),
                'e56d9bff8de4721cf305f11b0af34aa4c1b75e231d2f6f62e1136798c5b4982a','HK beta 27 Gin')
members = [(m, gin if m.name=='content/gin.knl' else d) for m,d in members]
members, added = R.add_own(members, own)
b.validate(members, config)
files = {m.name:d for m,d in members}
assert all('content/'+x+'.knl' in files for x in ['markers','strip','transfer'])
assert all('content/'+x+'.knl' not in files for x in ['tapes','windwood'])
sys.path.insert(0,str(root/'ext/kennel/tools/kennel'))
import reloc
plugin = reloc.parse(knl)
assert plugin['type_name']=='transfer' and b'2.0.0' in knl
names=plugin['imports']
missing=[n for n in names if n.encode()+b'\0' not in files['OP1_vdk.ldr']]
assert not missing,missing
reloc.relocate(plugin,0x1000000,{n:0x1800000+4*i for i,n in enumerate(names)},stubs=True)
out = R.pack_op1(R.pack_tar(members))
with dst.open('xb') as f:
    f.write(out)
print(added,hashlib.sha256(out).hexdigest())
