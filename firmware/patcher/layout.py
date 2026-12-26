import pathlib as pl,json,tarfile,sys
P=pl.Path
a=tarfile.open('a.raw');b=tarfile.open('b.raw')
buf=bytearray(P('b.raw').read_bytes())
jobs=[]
for name,ranges in json.loads(P('../hk/build/generated/patcher/data/drumtrim.json').read_text()).items():
 s=a.getmember(name);t=b.getmember(name)
 assert t.size==sum(2*(v-u+1) for u,v,c in ranges)
 jobs.append([s.offset_data,t.offset_data,ranges])
 buf[t.offset_data:t.offset_data+t.size]=bytes(t.size)
for t in b:
 if t.size>1 and t.name.endswith(".raw") and t.name not in json.loads(P("../hk/build/generated/patcher/data/drumtrim.json").read_text()):
  assert b.extractfile(t).read()==a.extractfile(t.name).read(),t.name
  jobs.append([a.getmember(t.name).offset_data,t.offset_data,[[0,t.size//2-1,0]]])
  buf[t.offset_data:t.offset_data+t.size]=bytes(t.size)
P('layout.json').write_text(json.dumps(jobs,separators=(',',':')))
P('clean.raw').write_bytes(buf)
