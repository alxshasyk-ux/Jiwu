"""Small painted keepsakes for the refrigerator top; units in cm."""
import math
from pathlib import Path
ROOT=Path(__file__).parent

class Mesh:
    def __init__(self): self.v=[]; self.uv=[]; self.f=[]
    def vert(self,p,uv=(0,0)):
        self.v.append(p);self.uv.append(uv);return len(self.v)
    def quad(self,points,mat,uv=None):
        uv=uv or [(0,0),(1,0),(1,1),(0,1)]
        q=[self.vert(p,t) for p,t in zip(points,uv)]
        self.f.extend([(q[0],q[1],q[2],mat),(q[0],q[2],q[3],mat)])
    def box(self,c,size,mat,angle=0):
        x,y,z=c;a,b,h=[s/2 for s in size]
        def pt(u,v,w):
            ca,sa=math.cos(angle),math.sin(angle)
            return (x+u,y+v*ca-w*sa,z+v*sa+w*ca)
        corners=[pt(u,v,w) for u,v,w in [(-a,-b,-h),(a,-b,-h),(a,b,-h),(-a,b,-h),(-a,-b,h),(a,-b,h),(a,b,h),(-a,b,h)]]
        for ids in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]: self.quad([corners[i] for i in ids],mat)
    def lathe(self,profile,mat,segments=24):
        rings=[]
        for z,r in profile:
            rings.append([self.vert((r*math.cos(i*2*math.pi/segments),r*math.sin(i*2*math.pi/segments),z),(i/segments,z/12)) for i in range(segments)])
        for j in range(len(rings)-1):
            for i in range(segments):
                k=(i+1)%segments;a,b,c,d=rings[j][i],rings[j][k],rings[j+1][i],rings[j+1][k]
                self.f.extend([(a,b,c,mat),(b,d,c,mat)])
        for ring,z,reverse in [(rings[0],profile[0][0],True),(rings[-1],profile[-1][0],False)]:
            center=self.vert((0,0,z))
            for i in range(segments):
                a,b=ring[i],ring[(i+1)%segments]
                self.f.append((center,b,a,mat) if reverse else (center,a,b,mat))
    def save(self,name):
        lines=['o '+name,'s off']+['v %.7f %.7f %.7f'%p for p in self.v]+['vt %.7f %.7f'%p for p in self.uv]
        normals=[]
        for a,b,c,_ in self.f:
            p,q,r=[self.v[i-1] for i in [a,b,c]];u=[q[k]-p[k] for k in range(3)];v=[r[k]-p[k] for k in range(3)]
            n=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]);d=math.sqrt(sum(t*t for t in n)) or 1
            normals.append(tuple(t/d for t in n))
        lines+=['vn %.7f %.7f %.7f'%n for n in normals]
        last=None
        for i,(a,b,c,mat) in enumerate(self.f,1):
            if mat!=last: lines.append('usemtl '+mat);last=mat
            lines.append(f'f {a}/{a}/{i} {b}/{b}/{i} {c}/{c}/{i}')
        (ROOT/(name+'.obj')).write_text('\n'.join(lines)+'\n',encoding='ascii')

frame=Mesh()
for x in [-5.75,5.75]:frame.box((x,-.1,8.4),(1.15,1.25,16.8),'IvoryPaint')
for z in [.55,16.25]:frame.box((0,-.1,z),(10.5,1.25,1.1),'IvoryPaint')
frame.box((0,-.8,8.4),(10.7,.18,15),'Backing')
# The front is +Y in the OBJ, corrected by the Unreal import handedness conversion.
frame.quad([(-5.2,.57,1.0),(-5.2,.57,15.8),(5.2,.57,15.8),(5.2,.57,1.0)],'Photo',[(1,0),(1,1),(0,1),(0,0)])
frame.box((0,-2.35,4.5),(2.0,.42,9.0),'Backing',angle=-.40)
frame.box((0,-3.9,.22),(3.3,2.0,.44),'Backing')
frame.save('SM_AgedKeepsakePhotoFrame')

box=Mesh()
box.box((0,0,2.25),(12,8,4.5),'RosePaint')
box.box((0,0,4.68),(12.2,8.2,.72),'RosePaint')
box.box((0,4.18,3.9),(1.25,.32,1.3),'OldBrass')
box.box((0,0,5.12),(2.2,.7,.2),'OldBrass')
for x in [-4.8,4.8]:
    for y in [-2.8,2.8]:box.box((x,y,.25),(.8,.8,.5),'OldBrass')
box.save('SM_AgedRoseTrinketBox')

bottle=Mesh()
bottle.lathe([(0,1.6),(.25,1.9),(1,2.1),(6.8,2.1),(7.6,1.8),(8.3,.8),(9.0,.8)],'IvoryPaint')
bottle.lathe([(8.9,.95),(9.1,1.1),(11.3,1.1),(11.5,.95)],'OldBrass',16)
bottle.box((0,2.12,4.5),(2.4,.06,3.0),'RosePaint')
bottle.save('SM_AgedVanityBottle')
print('Built photo frame, keepsake box and small vintage vanity bottle.')
