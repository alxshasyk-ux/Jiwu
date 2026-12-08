"""Static draped cotton bed curtain, hanging rings, rod and wall brackets; cm."""
import math
from pathlib import Path

verts=[]; uvs=[]; faces=[]
def vertex(p,uv=(0,0)):
    verts.append(tuple(p)); uvs.append(uv); return len(verts)-1
def face(a,b,c,material): faces.append((a,b,c,material))
def cross(a,b): return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def normalize(a):
    d=math.sqrt(sum(x*x for x in a)) or 1
    return tuple(x/d for x in a)

NU,NV=96,54
for j in range(NV+1):
    t=j/NV
    for i in range(NU+1):
        u=i/NU
        x=(u-.5)*182
        amplitude=2.3+3.3*t
        depth=.5+amplitude*(.5+.5*math.sin(2*math.pi*(10*u+.025*math.sin(t*4))))
        depth+=.28*math.sin(2*math.pi*(23*u+.7*t))*(.3+.7*t)
        bottom=-169.5+1.7*math.sin(u*math.pi*4.1)+.5*math.sin(u*47)
        for center,width in [(.185,.014),(.762,.02)]:
            bottom+=6.5*max(0,1-abs(u-center)/width)
        z=-3.5*(1-t)+bottom*t-.65*math.sin(u*math.pi*24)**2*(1-t)
        vertex((x,depth,z),(1-u,1-t))
for j in range(NV):
    for i in range(NU):
        a=j*(NU+1)+i; b=a+1; c=a+NU+1; d=c+1
        face(a,b,c,'AgedFloralCotton'); face(b,d,c,'AgedFloralCotton')

def cylinder(start,end,radius,segments=16):
    direction=normalize(tuple(end[k]-start[k] for k in range(3)))
    seed=(0,0,1) if abs(direction[2])<.9 else (0,1,0)
    a=normalize(cross(direction,seed)); b=cross(direction,a)
    rows=[]
    for center in [start,end]:
        row=[]
        for i in range(segments):
            angle=i*2*math.pi/segments
            row.append(vertex(tuple(center[k]+radius*(a[k]*math.cos(angle)+b[k]*math.sin(angle)) for k in range(3)),(i/segments,0)))
        rows.append(row)
    for i in range(segments):
        n=(i+1)%segments
        face(rows[0][i],rows[0][n],rows[1][i],'RustIron')
        face(rows[0][n],rows[1][n],rows[1][i],'RustIron')
    for end_index in [0,1]:
        center=vertex([start,end][end_index])
        for i in range(segments):
            n=(i+1)%segments
            if end_index: face(center,rows[end_index][i],rows[end_index][n],'RustIron')
            else: face(center,rows[end_index][n],rows[end_index][i],'RustIron')

cylinder((-99,0,0),(99,0,0),.72,20)
for x in [-96,96]:
    cylinder((x,-6.2,0),(x,-.1,0),.5,12)
    cylinder((x,-6.5,0),(x,-6.0,0),2.0,16)
for ring in range(12):
    x=-88+176*ring/11
    grid=[]
    for i in range(20):
        angle=i*2*math.pi/20
        row=[]
        for j in range(6):
            tube=j*2*math.pi/6
            radius=1.65+.22*math.cos(tube)
            row.append(vertex((x+.22*math.sin(tube),radius*math.cos(angle),-1.15+radius*math.sin(angle))))
        grid.append(row)
    for i in range(20):
        for j in range(6):
            a,b=grid[i][j],grid[(i+1)%20][j]
            c,d=grid[i][(j+1)%6],grid[(i+1)%20][(j+1)%6]
            face(a,b,c,'RustIron'); face(b,d,c,'RustIron')

normals=[[0,0,0] for _ in verts]
for a,b,c,_ in faces:
    n=cross(tuple(verts[b][k]-verts[a][k] for k in range(3)),tuple(verts[c][k]-verts[a][k] for k in range(3)))
    for index in [a,b,c]:
        for k in range(3): normals[index][k]+=n[k]
normals=[normalize(n) for n in normals]
lines=['o AgedFloralBedCurtain','s 1']
lines+=['v %.8f %.8f %.8f'%v for v in verts]
lines+=['vt %.8f %.8f'%v for v in uvs]
lines+=['vn %.8f %.8f %.8f'%v for v in normals]
last=None
for a,b,c,material in faces:
    if material!=last: lines.append('usemtl '+material); last=material
    lines.append('f '+' '.join(f'{v+1}/{v+1}/{v+1}' for v in [a,b,c]))
out=Path(__file__).with_name('SM_AgedFloralBedCurtain.obj')
out.write_text('\n'.join(lines)+'\n',encoding='ascii')
print(f'{len(verts)} vertices; {len(faces)} triangles; cloth and mounting hardware.')
