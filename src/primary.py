import hashlib,json,struct,zlib
from pathlib import Path
def pack(folder=Path('OSC-RU/G31'),external=None):
    src=folder/'without-dummies.csv'
    info=json.loads((folder/'manifest.json').read_text(encoding='utf8'))
    if hashlib.sha256(src.read_bytes()).hexdigest()!=info['sha256'][src.name]:
        raise ValueError('Incorrect OpenSpeedcam source')
    data=bytearray()
    ids=set()
    last=-900000000
    for line in src.read_text().splitlines():
        y,x,h,i,t,v,d=line.split(',')
        lat,lon=round(float(y)*1e7),round(float(x)*1e7)
        h,i,t,v,d=map(int,(h,i,t,v,d))
        if not (1<=t<=31 or t in (32,48) or 129<=t<=159 and t&1) or not 0<=v<=255 or i in ids or lat<last or not 0<i<=4294967295:raise ValueError(line)
        last=lat
        ids.add(i)
        data.extend(struct.pack('<iiIhHBB',lat,lon,i,h,d,t,v))
    if not ids or len(ids)!=info['rows'][src.name]:raise ValueError('Unexpected release')
    if external:
        external.write_bytes(struct.pack('<4sII',b'SC01',len(ids),zlib.crc32(data))+data)
        return
    Path('primary.bin').write_bytes(data)
    Path('primary_meta.hpp').write_text(f'#pragma once\n#define OSC_ROWS {len(ids)}u\n#define OSC_CRC {zlib.crc32(data)}u\n')
    print('OpenSpeedcam RU',len(ids),len(data),'bytes')
if __name__=='__main__':pack()
