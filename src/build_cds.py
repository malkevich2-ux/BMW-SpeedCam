import os
from pathlib import Path
import json,subprocess,re,tempfile,os
import sys
if sys.argv[1:]!=['--daily']:raise SystemExit('Use --daily')
daily='--daily' in sys.argv
menu='--menu' in sys.argv or daily
os.chdir(Path(__file__).resolve().parent)
root=Path(os.environ['NBT_TOOLCHAIN'])
q=root/'armv7a-nbt/qnx'
v={'NBT_QNX':q.as_posix()}
for line in (q/'target.mk').read_text().replace(chr(92)+'\n',' ').splitlines():
 if line.startswith('NBT_'):
  key,val=line.split('=',1)
  v[key.strip(' :')]=re.sub(r'\$\((\w+)\)',lambda m:v[m[1]],val)
def run(tool,*args):
 if daily and tool=='clang++':args=('-DSC_DAILY',*args)
 if menu and tool=='clang++' and 'cds_plugin.cpp' in args:
  args=('-DSC_MENU',*args)
 if menu and tool=='ld.lld' and args[-1]=='libSpeedCam.so':
  args=(*args[:-2],store_obj,'-o','daily/SpeedCam' if daily else 'menu/SpeedCam')
 subprocess.run([root/'bin'/(tool+'.exe'),*args],check=True)
lib=Path(os.environ['NBT_AAD'])/Path('milestone-7/rhmiapp/lib')
with tempfile.TemporaryDirectory(dir='.') as d:
 if menu:
  Path('daily').mkdir(exist_ok=True)
  store_obj=Path(d)/'store.o'
  run('clang++',*v['NBT_QNX_CXXFLAGS'].split(),'-std=c++11','-fno-exceptions','-fno-rtti','-O2','-fvisibility=hidden','-c','menu_store.cpp','-o',store_obj)
 shapes=json.JSONDecoder().raw_decode(Path('G31-HUD.html').read_text(encoding='utf8').split('const shapes=')[1])[0]
 assert list(map(len,shapes))==[22,8]
 (Path(d)/'test_polys.inc').write_text('static const int polys[][32]={'+','.join('{'+','.join(map(str,[len(p)]+sum(p,[])))+'}' for shape in shapes for p in shape)+'};')
 from hud_masks import generate
 generate(d)
 frames=Path(d)/'frames.o'
 reader=Path(d)/'receiver.o'
 for target,flag in [(frames,'-DSC_PLUGIN'),(reader,'-DSC_READER')]:
  run('clang++',*v['NBT_QNX_CXXFLAGS'].split(),'-I'+d,flag,'-std=c++11','-fno-exceptions','-fno-rtti','-O2','-fvisibility=hidden','-Wall','-c','frame_channel.cpp','-o',target)
 obj=Path(d)/'cds.o' 
 run('clang++',*v['NBT_QNX_CXXFLAGS'].split(),'-std=c++11','-fno-exceptions','-fno-rtti','-O2','-fvisibility=hidden','-Wall','-c','cds_channel.cpp','-o',obj)
 channel=Path(d)/'channel.o'
 obj.rename(channel)
 sdk=Path(os.environ['NBTE_SDK'])/'nbte/c'
 for name in ['nbte_plugin.hpp','bmw_pluginapp.hpp']:
  (Path(d)/name).write_text((sdk/name).read_text(encoding='utf8').replace('kVtblSlots = 34','kVtblSlots = 41'),encoding='utf8')
 run('clang++',*v['NBT_QNX_CXXFLAGS'].split(),'-std=c++11','-fno-exceptions','-fno-rtti','-O2','-fvisibility=hidden','-Wall','-DQNX_TARGET','-I'+d,'-I'+str(sdk),'-ffreestanding','-fno-builtin','-fno-threadsafe-statics','-c','cds_plugin.cpp','-o',obj)
 stub=Path(d)/'new.s'
 stub.write_text('.text\n.global _Znwj\n.type _Znwj,%function\n_Znwj: bx lr\n')
 run('clang','--target=armv7-none-eabi','-c',stub,'-o',stub.with_suffix('.o'))
 run('ld.lld','-shared','-soname','libstdc++.so.6',stub.with_suffix('.o'),'-o',stub.with_suffix('.so'))
 run('ld.lld','-shared','--no-rosegment','--hash-style=sysv','-z','norelro','-z','max-page-size=4096','--target2=got-rel','--no-undefined','-soname','libSpeedCam.so','-L'+str(q/'lib'),obj,channel,frames,stub.with_suffix('.so'),lib/'libAppFramework.A.so',lib/'libCoreFramework.A.so','-lc',q/'lib/libclang_rt.builtins.a','-o','libSpeedCam.so')
 if menu:
  print('Built daily/SpeedCam' if daily else 'Built isolated menu/SpeedCam')
