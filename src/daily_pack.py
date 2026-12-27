from pathlib import Path
import hashlib, zipfile
D=Path(__file__).resolve().parent
out=D/'daily'
names=('SpeedCam','SpeedCam.xml','worker','config.ini','daily.sh','SpeedCam.manifest')
def prepare(folder=Path('OSC-RU/G31')):
    import json
    m=json.loads((folder/'manifest.json').read_text(encoding='utf8'))
    count=m['camera_points']-m['categories'].get('Муляж',0)
    rows=m['rows']['without-dummies.csv']
    xml=(D/'SpeedCam.xml').read_text(encoding='utf8')
    xml=xml.replace('21.12.2026',m['exports'][0].split()[1]).replace('86 323 объекта без муляжей',f'Без муляжей: {count}').replace('90 231 запись с направлениями',f'С направлениями: {rows}')
    (out/'SpeedCam.xml').write_bytes(xml.encode())
    for name in ['SpeedCam.manifest','daily.sh']:
        (out/name).write_bytes((D/name).read_bytes())
    (out/'config.ini').write_bytes((D/'config.ini').read_bytes())
    (D/'daily.sha256').write_text(''.join(hashlib.sha256((out/n).read_bytes()).hexdigest()+'  '+n+'\n' for n in names))
    with zipfile.ZipFile(D/'SpeedCam-Daily.zip','w',zipfile.ZIP_DEFLATED) as z:
        for n in names:z.write(out/n,'SpeedCam/'+n)
def checked():
    files={n:(out/n).read_bytes() for n in names}
    if (D/'daily.sha256').read_text().splitlines()!=[hashlib.sha256(b).hexdigest()+'  '+n for n,b in files.items()]:raise ValueError('Daily package changed')
    for n in ('SpeedCam','worker'):
        if files[n][:6]!=b'\x7fELF\x01\x01' or files[n][18:20]!=b'\x28\0':raise ValueError(n)
    with zipfile.ZipFile(D/'SpeedCam-Daily.zip') as z:
        for n,b in files.items():
            if z.read('SpeedCam/'+n)!=b:raise ValueError(n)
    return files
if __name__=='__main__':
    prepare()
    print({n:len(b) for n,b in checked().items()})
