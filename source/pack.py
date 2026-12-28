"""Compress each model independently. Both app and browser validate the raw asset before decoding it."""
from pathlib import Path
from struct import pack
import zlib
root=Path(__file__).resolve().parent.parent
out=root/'portable'/'models'
out.mkdir(exist_ok=True)
checks=[]
for i in range(6):
    data=(root/'bin'/f'model{i}.bin').read_bytes()
    assert data[:8]==b'TRAIL2M1'
    blob=pack('<I',len(data))+zlib.compress(data,9)
    assert zlib.decompress(blob[4:])==data
    (out/f'{i}.ptm').write_bytes(blob)
    checks.append((len(data),zlib.crc32(data)))
    print(i,len(blob))
(root/'portable'/'assets.hpp').write_text('#pragma once\nnamespace trail {\nconstexpr unsigned assetChecks[6][2]={\n'+''.join(' {%du,0x%08xu},\n'%x for x in checks)+'};\n}\n',encoding='utf-8')
