import os
from pathlib import Path
import primary
import sys, subprocess, re
if sys.argv[1:] not in (['--installer'],['--daily']):raise SystemExit('Use --installer or --daily')
local_db=sys.argv[1:]==['--installer']
if local_db:sys.argv[1]='--daily'
else:primary.pack(Path(os.environ.get('SPEEDCAM_DATA','OSC-RU/G31')))
root=Path(os.environ['NBT_TOOLCHAIN'])
q=root/'armv7a-nbt/qnx'
v={'NBT_QNX':q.as_posix()}
for line in (q/'target.mk').read_text().replace(chr(92)+'\n',' ').splitlines():
 if line.startswith('NBT_'):
  key,val=line.split('=',1)
  v[key.strip(' :')]=re.sub(r'\$\((\w+)\)',lambda m:v[m[1]],val)
def run(tool,*args):
 subprocess.run([root/'bin'/(tool+'.exe'),*args],check=True)
if local_db:v['NBT_QNX_CXXFLAGS']+=' -DSC_LOCAL_DB'
src=Path(os.environ['NBT_AAD'])/Path('milestone-7/src')
objects=[]
daily=sys.argv[1:]==['--daily']
road=daily or sys.argv[1:]==['--road-hud']
if sys.argv[1:] and not road:raise ValueError()
if road:
 v['NBT_QNX_CXXFLAGS']+=' -DSC_ROAD'+(' -DSC_DAILY' if daily else '')
 if daily:Path('daily').mkdir(exist_ok=True)
 run('clang++',*v['NBT_QNX_CXXFLAGS'].split(),'-std=c++11','-fno-exceptions','-fno-rtti','-O2','-I'+str(src),'-c','road_output.cpp','-o','road_output.o')
 objects.append('road_output.o')
for file in [Path('live.cpp'),Path('menu_store.cpp'),src/'most/client.cpp',src/'dsi_client.cpp']:
 obj=file.stem+'.o'
 run('clang++',*v['NBT_QNX_CXXFLAGS'].split(),'-std=c++11','-fexceptions','-fno-rtti','-O2','-I'+str(src),'-I'+str(src.parent/'include'),'-c',file,'-o',obj)
 objects.append(obj)
run('ld.lld',*v['NBT_QNX_LDFLAGS'].split(),*objects,*(['-lscreen','-lsocket'] if road else []),'-lm',*v['NBT_QNX_LDLIBS'].split(),'-o','installer-worker' if local_db else 'daily/worker' if daily else 'speedcam-road' if road else 'speedcam-live')
