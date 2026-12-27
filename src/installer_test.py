"""Offline protocol tests with fake SSH. No NBT connection."""
from pathlib import Path
from unittest.mock import patch
import io, tempfile, subprocess, sys
import installer as app

files={n:(n+' example\n').encode() for n in app.NAMES}
body=b''.join(files.values())

class Input(io.BytesIO):
    def close(self):pass

class Fake:
    def __init__(self,cmd,**opts):
        self.stdin=Input()
        self.stdout=io.BytesIO(reply)
        assert cmd[-1]==app.remote(files,remove)
    def __enter__(self):return self
    def __exit__(self,*args):sent.append(self.stdin.getvalue())
    def wait(self):return 0

for remove in (False,True):
    script=app.remote(files,remove)
    if len(sys.argv)>1:
        subprocess.run([sys.argv[1],'-n'],input=script.encode(),check=True)
    for bad in (False,True):
        sent=[]
        reply=(b'' if remove else b'READY\n')+(body[:-1]+b'!' if bad else body)+(b'REMOVED\n' if remove else b'INSTALLED\n')
        with patch('builtins.input',return_value='REMOVE' if remove else 'INSTALL'),patch('subprocess.Popen',Fake),patch('shutil.which',return_value='ssh'),patch('builtins.print'):
            try:app.transfer(files,remove)
            except ValueError:assert bad
            else:assert not bad
        expect=b'' if remove else b'begin\n'+body
        if not bad:expect+=b'remove\n' if remove else b'commit\n'
        assert sent==[expect]
with tempfile.TemporaryDirectory() as tmp:
    folder=Path(tmp)
    for name,data in files.items():(folder/name).write_bytes(data)
    (folder/'SHA256SUMS').write_text(''.join(app.digest(b)+'  '+n+'\n' for n,b in files.items()))
    assert app.read_package(folder)==files
    (folder/'worker').write_bytes(b'wrong')
    try:app.read_package(folder)
    except ValueError:pass
    else:raise AssertionError('corruption accepted')
print('PASS install, remove, corrupt readback, local corruption')
