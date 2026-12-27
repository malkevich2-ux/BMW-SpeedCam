"""SpeedCam Daily 1.0.0 — local import and interactive NBT installation."""
from pathlib import Path
from hashlib import sha256
import argparse, json, re, shutil, subprocess, sys, tempfile, webbrowser
from datetime import datetime
from xml.etree import ElementTree as ET
import openspeedcam, primary

ROOT = Path(__file__).resolve().parent
BASE = '/fs/sda1/opt/hmi/data/ID5/Plugins'
URL = 'https://openspeedcam.net/export'
NAMES = ('SpeedCam','SpeedCam.xml','worker','cameras.bin','config.ini','daily.sh','SpeedCam.manifest')
digest = lambda data: sha256(data).hexdigest()

def verify(files, manifest):
    if manifest.splitlines() != [digest(data)+'  '+name for name,data in files.items()]:
        raise ValueError('Контрольные суммы не совпадают. Используйте чистый комплект.')

def read_package(folder):
    files = {name:(folder/name).read_bytes() for name in NAMES}
    verify(files,(folder/'SHA256SUMS').read_text('ascii'))
    return files

def prepare(exports, destination):
    if destination.exists():
        raise ValueError('Папка уже существует. Сохраните прошлый комплект для удаления и выберите новую папку.')
    data = ROOT/'payload'
    files = {name:(data/name).read_bytes() for name in NAMES if name!='cameras.bin'}
    verify(files,(data/'SHA256SUMS').read_text('ascii'))
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)/'converted'
        openspeedcam.convert(exports,folder)
        info = json.loads((folder/'manifest.json').read_text('utf8'))
        stamp = info['exports'][0].split()[1]
        if not re.fullmatch(r'\d\d-\d\d-\d{4}',stamp):
            raise ValueError('Неизвестный формат даты OpenSpeedcam')
        points = info['camera_points']-info['categories'].get('Муляж',0)
        rows = info['rows']['without-dummies.csv']
        primary.pack(folder,folder/'cameras.bin')
        files['cameras.bin'] = (folder/'cameras.bin').read_bytes()
        xml = ET.fromstring(files['SpeedCam.xml'])
        for index,text in enumerate([stamp,f'Без муляжей: {points}',f'С направлениями: {rows}'],17484):
            xml.find(f".//label[@id='{index}']").set('text',text)
        files['SpeedCam.xml'] = ET.tostring(xml,encoding='utf-8',xml_declaration=True)
    destination.mkdir()
    for name in NAMES:
        (destination/name).write_bytes(files[name])
    (destination/'SHA256SUMS').write_text(''.join(digest(files[n])+'  '+n+'\n' for n in NAMES),encoding='ascii')
    print(f'База от {stamp}. Объектов без муляжей {points}, направлений {rows}.')
    print('Сохраните для отката',destination)
    return read_package(destination)

def remote(files, remove):
    script = f'''cd {BASE} && test "$(pwd -P)" = {BASE} && test "$(uname -n)" = hu-omap || exit 10
umask 022
absent() {{ test ! -e "$1" && test ! -L "$1"; }}
empty() {{
 for i in ./* ./.[!.]* ./..?*; do absent "$i" || return 1; done
 return 0
}}
'''
    if remove:
        script += f'''test ! -L SpeedCam && cd SpeedCam && test "$(pwd -P)" = {BASE}/SpeedCam || exit 20
absent /tmp/idriver-kombi-demo.lock || exit 21
'''
    else:
        script += '''absent SpeedCam && absent /dev/shmem/speedcam-cds && absent /dev/shmem/speedcam-hud-frames-v1 || exit 11
absent /fs/ram5/speedcam-daily && absent /fs/ram5/speedcam-stop && absent /tmp/idriver-kombi-demo.lock || exit 12
test -x /bin/sh || exit 13
for f in */*.manifest; do
 test -f "$f" || continue
 grep '<id>[[:space:]]*418[[:space:]]*</id>' "$f" >/dev/null
 test "$?" = 1 || exit 14
done
echo READY
read reply && test "$reply" = begin || exit 15
mkdir SpeedCam && cd SpeedCam || exit 16
'''
    script += f'''clean() {{
 test "$(pwd -P)" = {BASE}/SpeedCam || return 1
 rm -f ./SpeedCam.manifest ./SpeedCam.xml ./SpeedCam ./worker ./cameras.bin ./daily.sh ./config.ini {'./profile ./profile.part' if remove else './SpeedCam.manifest.part'} || return 1
 empty && cd .. && test "$(pwd -P)" = {BASE} && test ! -L SpeedCam && rm -r {BASE}/SpeedCam && absent SpeedCam
}}
'''
    if not remove:
        script += "trap clean 0\ntrap 'exit 17' 1 2 15\n"
    for name in NAMES:
        n = len(files[name])
        path = name+'.part' if not remove and name.endswith('manifest') else name
        if not remove:
            script += f'dd bs=1 count={n} of={path} || exit 18\n'
        script += f'''test -f {path} && test ! -L {path} || exit 22
set -- $(ls -ln {path})
test "$5" = {n} && cat {path} || exit 23
'''
    if remove:
        return script+'''read reply && test "$reply" = remove || exit 24
absent /tmp/idriver-kombi-demo.lock || exit 25
mkdir /fs/ram5/speedcam-stop || exit 26
stop_clear(){
 (test ! -L /fs/ram5/speedcam-stop && cd /fs/ram5/speedcam-stop &&
 test "$(pwd -P)" = /fs/ram5/speedcam-stop && empty && cd / && rm -r /fs/ram5/speedcam-stop)
}
trap stop_clear 0
for i in 1 2 3 4 5 6 7 8 9 10; do
 absent /fs/ram5/speedcam-daily && break
 sleep 1
done
absent /fs/ram5/speedcam-daily && absent /tmp/idriver-kombi-demo.lock || exit 27
clean || exit 28
stop_clear || exit 29
trap - 0
echo REMOVED
'''
    return script+'''read reply && test "$reply" = commit || exit 30
chmod 755 SpeedCam worker && mv SpeedCam.manifest.part SpeedCam.manifest || exit 31
trap - 0
echo INSTALLED
'''

def transfer(files,remove=False):
    ssh=shutil.which('ssh')
    if not ssh:raise ValueError('Установите клиент OpenSSH для Windows')
    print('Машина в P, ENET подключён, SSH открыт. Проверьте ключ NBT при первом входе.')
    action='REMOVE' if remove else 'INSTALL'
    print('Удаление SpeedCam и профиля.' if remove else 'Запись плагина с автозапуском на NBT Evo ID6. При включении используется vlan73.')
    if input(f'Для подтверждения введите {action}: ').strip()!=action:
        print('Отменено до подключения.')
        return
    args=[ssh,'-T','-o','StrictHostKeyChecking=ask','-o','HostKeyAlgorithms=+ssh-rsa',
          '-o','MACs=+hmac-sha1','-o','PreferredAuthentications=password',
          '-o','ConnectTimeout=8','root@169.254.199.119',remote(files,remove)]
    with subprocess.Popen(args,stdin=subprocess.PIPE,stdout=subprocess.PIPE) as p:
        try:
            if not remove:
                if p.stdout.readline()!=b'READY\n':raise ValueError('NBT не готов или приложение уже установлено.')
                p.stdin.write(b'begin\n')
            for name in NAMES:
                data=files[name]
                print('Проверка',name,len(data),'байт. Не отключайте ENET.',flush=True)
                if not remove:
                    p.stdin.write(data)
                    p.stdin.flush()
                if p.stdout.read(len(data))!=data:raise ValueError('Ошибка сверки '+name)
            p.stdin.write(b'remove\n' if remove else b'commit\n')
        finally:
            p.stdin.close()
            reply=p.stdout.read().splitlines()
            rc=p.wait()
            print('SSH exit',rc)
    if rc or (b'REMOVED' if remove else b'INSTALLED') not in reply:
        raise ValueError('Операция не подтверждена. Проверьте состояние NBT перед повтором.')
    print('Удаление подтверждено.' if remove else 'Установка подтверждена.','Перезапустите NBT на стоянке.')

def main():
    parser=argparse.ArgumentParser()
    group=parser.add_mutually_exclusive_group()
    for option in ['prepare','install','remove']:
        group.add_argument('--'+option,type=Path)
    args=parser.parse_args()
    if args.install or args.remove:
        return transfer(read_package(args.install or args.remove),bool(args.remove))
    exports=args.prepare
    if not exports:
        print('Скачайте PocketGisPlus.txt и Strelka.txt для одного региона России. Распакуйте оба в одну папку.')
        print(URL,flush=True)
        webbrowser.open(URL,new=2)
        input('После загрузки нажмите Enter и выберите папку с обоими TXT... ')
        from tkinter import Tk,filedialog
        root=Tk()
        root.withdraw()
        choice=filedialog.askdirectory(title='Папка с PocketGisPlus.txt и Strelka.txt',parent=root)
        root.destroy()
        if not choice:return
        exports=Path(choice)
    folder=ROOT/('MySpeedCam-'+datetime.now().strftime('%Y%m%d-%H%M%S'))
    files=prepare(exports,folder)
    if not args.prepare:transfer(files)

if __name__=='__main__':
    try:main()
    except (ValueError,OSError,KeyError,IndexError,StopIteration,EOFError) as e:
        print('STOP:',e,'Проверьте оба экспорта и целостность комплекта.')
        sys.exit(1)
