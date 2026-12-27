"""Assemble the public installer by explicit allow-list only."""
from pathlib import Path
import hashlib,os,zipfile
D=Path(__file__).resolve().parent
root=D.parent
tool=Path(os.environ['NBT_TOOLCHAIN'])
license_dir=tool/'share/licenses'
payload={n:(D/n).read_bytes() for n in ('SpeedCam.xml','config.ini','daily.sh','SpeedCam.manifest')}
payload['worker']=(D/'installer-worker').read_bytes()
payload['SpeedCam']=(D/'daily/SpeedCam').read_bytes()
for n in ('worker','SpeedCam'):
    assert payload[n][:6]==b'\x7fELF\x01\x01' and payload[n][18:20]==b'\x28\0'
assert b'cameras.bin\0' in payload['worker'] and len(payload['worker'])<1200000
order=('SpeedCam','SpeedCam.xml','worker','config.ini','daily.sh','SpeedCam.manifest')
payload['SHA256SUMS']=''.join(hashlib.sha256(payload[n]).hexdigest()+'  '+n+'\n' for n in order).encode()
out=root/'BMW-SpeedCam-1.0.0-Windows.zip'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as z:
    for n in ('installer.py','openspeedcam.py','primary.py'):z.write(D/n,n)
    for n in ('Install.cmd','README.md','TECHNICAL.md','SDK-LICENSE.txt','NBT-AAD-LICENSE.md','docs/icons.png','docs/hud.png'):
        z.write(root/n,n)
    for n in ('nbt-toolchain/LICENSE','picolibc/COPYING.NEWLIB','picolibc/COPYING.picolibc'):
        z.write(license_dir/n,'licenses/'+n)
    z.write(tool/'VERSION','licenses/VERSION')
    for n,b in payload.items():z.writestr('payload/'+n,b)
checksum=hashlib.sha256(out.read_bytes()).hexdigest()
out.with_suffix('.zip.sha256').write_bytes((checksum+'  '+out.name+'\n').encode())
print(out.name,checksum)
