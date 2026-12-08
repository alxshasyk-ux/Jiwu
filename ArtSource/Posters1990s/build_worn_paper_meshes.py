"""Five full-UV poster sheets with unequal missing pieces and lifted edges."""
import math
from pathlib import Path

OUT=Path(__file__).parent
SHAPES=[
 [(-50,-50),(-50,-20),(-46,-18),(-49,-15),(-50,-10),(-50,34),(-48,38),(-50,41),(-50,50),(50,50),(50,23),(46,20),(48,18),(43,16),(50,12),(50,-30),(45,-33),(44,-38),(37,-40),(35,-44),(28,-47),(26,-50)],
 [(-50,-50),(-50,30),(-47,32),(-43,35),(-45,39),(-38,40),(-34,46),(-27,50),(50,50),(50,3),(47,1),(45,-3),(49,-5),(50,-11),(50,-50),(15,-50),(13,-46),(9,-49),(5,-50)],
 [(-50,-50),(-50,-6),(-44,-2),(-47,3),(-50,6),(-50,50),(12,50),(14,47),(17,49),(20,50),(50,50),(50,-33),(47,-35),(46,-40),(40,-42),(38,-46),(30,-50),(-10,-50),(-12,-47),(-15,-50)],
 [(-50,-50),(-50,-32),(-43,-30),(-47,-26),(-41,-24),(-44,-19),(-50,-14),(-50,50),(50,50),(50,37),(47,34),(49,30),(50,25),(50,-50),(1,-50),(-2,-46),(-5,-49),(-8,-50)],
 [(-50,-50),(-50,50),(27,50),(29,46),(34,45),(33,41),(41,38),(44,32),(50,27),(50,-4),(47,-6),(50,-9),(50,-50),(-25,-50),(-28,-46),(-31,-48),(-35,-44),(-41,-46),(-45,-41),(-50,-40)],
]
CORNERS=[(1,-1),(-1,1),(1,1),(-1,-1),(1,1)]

def cross_normal(a,b,c):
    u=[b[k]-a[k] for k in range(3)]
    v=[c[k]-a[k] for k in range(3)]
    n=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]]
    d=math.sqrt(sum(t*t for t in n))
    return tuple(t/d for t in n)

for number,outline in enumerate(SHAPES,1):
    sx,sz=CORNERS[number-1]
    ring=[(x*.76,z*.76) for x,z in outline]
    flat=[(0,0)]+ring+outline
    points=[]
    for x,z in flat:
        cx=max(0,(sx*x-29)/21)
        cz=max(0,(sz*z-29)/21)
        corner_lift=6.2*(cx*cz)**2
        edge_lift=max(0,(abs(x)-40)/10)**2*(.6+.4*math.sin(z*.17+number))
        lower_lift=max(0,(-z-40)/10)**2*(.35+.35*math.cos(x*.11+number))
        points.append((x,corner_lift+edge_lift+lower_lift,z))
    n=len(outline)
    faces=[]
    for i in range(n):
        nxt=(i+1)%n
        inner,ninner=1+i,1+nxt
        outer,nouter=1+n+i,1+n+nxt
        faces.extend([(0,inner,ninner),(inner,outer,nouter),(inner,nouter,ninner)])
    lines=[f'o WornPosterPaper_{number}','s off']
    lines += ['v %.8f %.8f %.8f'%p for p in points]
    lines += ['vt %.8f %.8f'%((50-x)/100,(z+50)/100) for x,z in flat]
    lines += ['vn %.8f %.8f %.8f'%cross_normal(*(points[j] for j in f)) for f in faces]
    for normal,f in enumerate(faces,1):
        lines.append('f '+' '.join(f'{j+1}/{j+1}/{normal}' for j in f))
    (OUT/f'WornPosterPaper_{number}.obj').write_text('\n'.join(lines)+'\n',encoding='ascii')
print('Built five ragged poster sheets with full-cover UVs and visible edge lift.')
