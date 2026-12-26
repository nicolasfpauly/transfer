from pathlib import Path as P
import base64
def code():
 return 'const targetHeader='+str(list(P('../Transfer-2.0.0-HK27.op1').read_bytes()[:17]))+';\n'+P('codec.js').read_text()+P('engine.js').read_text()+'\nconst jobs='+P('layout.json').read_text()+';\n'+''.join("const "+key+"64='"+base64.b64encode(P(key+'.gz').read_bytes()).decode()+"';\n" for key in ['delta','plan'])
def render():
 import hashlib
 raw=P('b.raw').read_bytes()
 target=P('../Transfer-2.0.0-HK27.op1').read_bytes()
 return (P('page.html').read_text().replace('/*engine*/',code())
         .replace('__TARGET_SHA__',hashlib.sha256(target).hexdigest())
         .replace('__RAW_SHA__',hashlib.sha256(raw).hexdigest())
         .replace('__RAW_LEN__',str(len(raw))))
