"""Pack the two BGRA alpha masks as runs, outside the iDrive UI thread."""
import json,bisect
from pathlib import Path
def generate(out):
    shapes=json.JSONDecoder().raw_decode(Path('G31-HUD.html').read_text(encoding='utf8').split('const shapes=')[1])[0]
    assert list(map(len,shapes))==[22,8]
    xs=[5+x*266/521 for x in range(522)]
    runs=[]
    for icon,group in enumerate(shapes):
        count=0
        for y in range(313):
            b=y*159/312
            spans=[]
            for poly in group:
                edges=sorted((s-u)*(b-v)/(t-v)+u for (u,v),(s,t) in zip(poly,poly[-1:]+poly[:-1]) if (v>b)!=(t>b))
                assert len(edges)%2==0
                spans.extend((bisect.bisect_left(xs,l),bisect.bisect_left(xs,r)) for l,r in zip(edges[::2],edges[1::2]))
            end=0
            for l,r in sorted(spans):
                l=max(l,end)
                if r>l:
                    runs.append((icon,y,49+l,r-l))
                    count+=r-l
                    end=r
        assert count==[11721,8951][icon],count
    Path(out,'hud_runs.inc').write_text(','.join('{%d,%d,%d,%d}'%r for r in runs))
