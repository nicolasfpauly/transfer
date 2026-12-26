from pathlib import Path
import struct,hashlib
f=Path('stress.wav').read_bytes()
assert hashlib.sha256(f).hexdigest()=='a85a0b0ea280eb1abbfb68df08f93fe5c3cb97cff549810be53b9f1a58a97936'
data=f[44+(161608+13230000+4096+64)*16:]
def byte(i):
 return sum((data[(8*i+4*(k//4))*16+4*(k%4)+1]==2)<<k for k in range(8))
b=bytes(byte(i) for i in range(4268))
print(struct.unpack_from('<4s4I2BH4I',b))
assert b[:4]==b'SPL1'
Path('map.bin').write_bytes(b)
