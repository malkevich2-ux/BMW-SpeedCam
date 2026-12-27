"""Build a local package with two matching exports kept outside the repository."""
from pathlib import Path
import os, subprocess, sys, tempfile
import daily_pack, openspeedcam

def main():
    if len(sys.argv)!=2:
        raise SystemExit('Usage: python -X utf8 release.py PATH_TO_EXPORTS')
    exports=Path(sys.argv[1]).resolve()
    os.chdir(Path(__file__).resolve().parent)
    for name,file in [('NBT_TOOLCHAIN','armv7a-nbt/qnx/target.mk'),
                      ('NBTE_SDK','nbte/c/nbte_plugin.hpp'),
                      ('NBT_AAD','milestone-7/src/most/client.cpp')]:
        if not os.getenv(name) or not (Path(os.environ[name])/file).is_file():
            raise SystemExit(f'Check {name}: missing {file}')
    with tempfile.TemporaryDirectory() as tmp:
        data=Path(tmp)/'converted'
        openspeedcam.convert(exports,data)
        for script in ('build_cds.py','build_live.py'):
            subprocess.run([sys.executable,'-X','utf8',script,'--daily'],check=True,
                           env=dict(os.environ,SPEEDCAM_DATA=str(data)))
        daily_pack.prepare(data)
        print('Verified:', list(daily_pack.checked()))

if __name__=='__main__':
    main()
