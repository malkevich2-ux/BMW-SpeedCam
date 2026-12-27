"""python openspeedcam.py OSC-RU NEW_FOLDER. Local processing only."""
from pathlib import Path
from collections import Counter
from hashlib import sha256
import csv,json,sys
def check(condition,msg):
    if not condition: raise ValueError(msg)
categories={'Статическая камера':(1,1),'Контроль проезда на красный':(3,8),
 'Контроль движения по полосе':(11,2),'Мобильная засада':(5,129),
 'Видеоконтроль':(12,32),'Муляж':(10,64)}
extra={'Движение по полосе':2,'Полоса ОТ':2,'Стоп-линия':4,'Скорость':1,
       'Обгон и сплошная':16,'Светофор':8}
def read(path):
    with path.open(encoding='cp1251') as f:
        for line in f:
            fields,meta=line.rstrip().split(' // ',1)
            yield fields.split(','),[x.strip() for x in meta.split('|')]
def convert(src,dest):
    pocket=src/'PocketGisPlus.txt'
    strelka=src/'Strelka.txt'
    st=read(strelka); pg=read(pocket)
    dates=[next(it)[1][0] for it in (pg,st)]
    refs={}
    for f,m in st:
        check(m[0] not in refs,'duplicate Strelka ID')
        refs[m[0]]=(f,m[3])
    counts=Counter(); modes=Counter(); skipped=Counter(); records={}; total=0
    for f,m in pg:
        total+=1
        key,cat=m[:2]
        if cat not in categories:
            skipped[cat]+=1
            continue
        base,mask=categories[cat]
        other,flags=refs[key]
        check(other[1:3]+other[4:7]==f[1:3]+f[4:7] and int(other[3])==base,'export mismatch '+key)
        check(key not in records,'duplicate camera '+key)
        for label in m[2:]:mask|=extra.get(label,0)
        _,lon,lat,_,limit,mode,angle,dist,tolerance=f
        mode,limit,dist,angle=map(int,(mode,limit,dist,angle))
        check(mode in (0,1,2) and 0<=angle<=360 and 0<=limit<=299 and 0<=dist<=2000 and
              abs(float(lat))<89 and abs(float(lon))<=180,'bad record '+key)
        counts[cat]+=1
        for bit in (1,2,4,8,16,32,64,128):
            if mask&bit:modes[bit]+=1
        records[key]=(float(lat),float(lon),mode,angle,mask,limit,dist,cat,flags,tolerance)
    check(len(records)==sum(int(f[3]) in (1,3,5,10,11,12) for f,_ in refs.values()),'camera count mismatch')
    rows=[]; ids=set(); collisions=0
    for key,(lat,lon,mode,angle,mask,limit,dist,cat,flags,tol) in sorted(records.items()):
        ident=int(sha256(key.encode()).hexdigest()[:8],16)&0x7fffffff
        while not ident or ident in ids:
            collisions+=1
            ident=(ident+1)&0x7fffffff
        ids.add(ident)
        for side in range(2 if mode==2 else 1):
            heading=(angle+180+180*side)%360 if mode else -1
            rows.append((lat,lon,heading,ident*2+side,mask,limit if mask&1 else 0,dist,key,cat,flags,tol))
    check(0<len(rows)<=250000,'capacity')
    dest.mkdir(exist_ok=False)
    rows.sort()
    with (dest/'index.csv').open('w',encoding='utf-8-sig',newline='') as fp:
        w=csv.writer(fp);w.writerow(['id','OpenSpeedcam','category','flags','angle_tolerance'])
        for r in rows:w.writerow([r[3],*r[7:]])
    sizes={}
    for name,exclude in [('cameras.csv',0),('without-dummies.csv',64)]:
        with (dest/name).open('w',encoding='ascii',newline='') as fp:
            sizes[name]=0
            for r in rows:
                if r[4]&exclude:continue
                fp.write(f'{r[0]:.7f},{r[1]:.7f},'+','.join(map(str,r[2:7]))+'\n')
                sizes[name]+=1
    report=dict(source='https://openspeedcam.net/export',country='RUS',exports=dates,
        pocket_rows=total,strelka_rows=len(refs),camera_points=len(records),categories=counts,
        masks=modes,combined=sum((r[4]&31).bit_count()>1 for r in records.values()),
        other_objects=skipped,rows=sizes,id_collisions=collisions,
        sha256={p.name:sha256(p.read_bytes()).hexdigest() for p in [pocket,strelka,*dest.glob('*.csv')]})
    (dest/'manifest.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf8')
    print(counts,modes,sizes,collisions,report['combined'])
if __name__=='__main__':convert(Path(sys.argv[1]),Path(sys.argv[2]))

