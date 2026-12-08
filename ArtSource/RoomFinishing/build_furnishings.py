"""Old bedside furniture, two different lamps, eyeglasses and draped fridge lace."""
import math
from pathlib import Path
ROOT=Path(__file__).parent
class Mesh:
    def __init__(self):self.v=[];self.uv=[];self.f=[]
    def vtx(self,p,uv=(0,0)):self.v.append(tuple(p));self.uv.append(uv);return len(self.v)
    def tri(self,a,b,c,m):self.f.append((a,b,c,m))
    def quad(self,ps,m,uv=None):
        ids=[self.vtx(p,t) for p,t in zip(ps,uv or [(0,0),(1,0),(1,1),(0,1)])]
        self.tri(ids[0],ids[1],ids[2],m);self.tri(ids[0],ids[2],ids[3],m)
    def box(self,c,s,m):
        x,y,z=c;a,b,h=[v/2 for v in s]
        pts=[(x+u,y+v,z+w) for u,v,w in [(-a,-b,-h),(a,-b,-h),(a,b,-h),(-a,b,-h),(-a,-b,h),(a,-b,h),(a,b,h),(-a,b,h)]]
        for f in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:self.quad([pts[i] for i in f],m)
    def tube(self,a,b,r,m,n=12):
        d=norm([b[k]-a[k] for k in range(3)]);e=norm(cross(d,(0,0,1) if abs(d[2])<.9 else (0,1,0)));f=cross(d,e)
        rows=[]
        for c in [a,b]:rows.append([self.vtx([c[k]+r*(e[k]*math.cos(t*2*math.pi/n)+f[k]*math.sin(t*2*math.pi/n)) for k in range(3)],(t/n,0)) for t in range(n)])
        for i in range(n):
            j=(i+1)%n;u,v,w,q=rows[0][i],rows[0][j],rows[1][i],rows[1][j]
            self.tri(u,v,w,m);self.tri(v,q,w,m)
        for index,c in enumerate([a,b]):
            mid=self.vtx(c)
            for i in range(n):
                j=(i+1)%n
                self.tri(mid,rows[index][j],rows[index][i],m) if index==0 else self.tri(mid,rows[index][i],rows[index][j],m)
    def lathe(self,profile,m,center=(0,0,0),n=48,pleat=0):
        rows=[]
        for j,(z,r) in enumerate(profile):
            row=[]
            for i in range(n):
                a=i*2*math.pi/n;rr=r+pleat*((i%2)*2-1)
                row.append(self.vtx((center[0]+rr*math.cos(a),center[1]+rr*math.sin(a),center[2]+z),(i/n,j/max(1,len(profile)-1))))
            rows.append(row)
        for j in range(len(rows)-1):
            for i in range(n):
                k=(i+1)%n;a,b,c,d=rows[j][i],rows[j][k],rows[j+1][i],rows[j+1][k]
                self.tri(a,b,c,m);self.tri(b,d,c,m)
    def save(self,name,smooth=False):
        ns=[]
        for a,b,c,_ in self.f:
            p,q,r=[self.v[i-1] for i in [a,b,c]];ns.append(norm(cross([q[k]-p[k] for k in range(3)],[r[k]-p[k] for k in range(3)])))
        if smooth:
            avg=[[0,0,0] for _ in self.v]
            for (a,b,c,_),n in zip(self.f,ns):
                for i in [a,b,c]:
                    for k in range(3):avg[i-1][k]+=n[k]
            ns=[norm(n) for n in avg]
        lines=['o '+name,'s 1' if smooth else 's off']+['v %.7f %.7f %.7f'%p for p in self.v]+['vt %.7f %.7f'%p for p in self.uv]+['vn %.7f %.7f %.7f'%p for p in ns]
        last=None
        for i,(a,b,c,m) in enumerate(self.f,1):
            if m!=last:lines.append('usemtl '+m);last=m
            lines.append('f '+' '.join(f'{v}/{v}/{v if smooth else i}' for v in [a,b,c]))
        (ROOT/(name+'.obj')).write_text('\n'.join(lines)+'\n',encoding='ascii')
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def norm(v):
    d=math.sqrt(sum(x*x for x in v)) or 1;return tuple(x/d for x in v)

cab=Mesh()
for x in [-17,17]:
    for y in [-14,14]:cab.box((x,y,4),(3,3,8),'Walnut')
cab.box((0,0,51),(40,36,2),'Walnut');cab.box((0,0,9.5),(37,33,1.6),'Walnut')
for x in [-19,19]:cab.box((x,0,30),(2,35,42),'Walnut')
cab.box((0,-17,30),(37,1,41),'Backing')
cab.box((0,0,31),(37,34,1.5),'Walnut')
cab.box((0,17.5,40),(36,1.5,14),'Walnut')
cab.box((0,18.55,40),(5.5,.65,1.2),'Brass')
cab.save('SM_AgedWalnutBedsideCabinet')

desk=Mesh()
desk.lathe([(0,0),(0,5.8),(.4,6.3),(1.7,6),(2.2,4.7),(2.2,0)],'GreenMetal')
points=[(0,0,2),(0,0,14),(0,1.1,21),(0,4.5,26),(0,9,27.5)]
for a,b in zip(points,points[1:]):desk.tube(a,b,.48,'Brass')
desk.lathe([(0,1.1),(-1.2,2),(-6,6.2),(-6.3,6.2),(-6.3,5.9),(-1.4,1.65),(0,1.1)],'GreenMetal',center=(0,9,27.5),n=48)
desk.lathe([(0,0),(1,1.8),(2.5,2),(3.7,1.3),(4,0)],'Bulb',center=(0,9,21.3),n=24)
for a,b in zip([(0,-4,.4),(-2,-7,.2),(-3,-12,.1),(-2,-17,.1)], [(-2,-7,.2),(-3,-12,.1),(-2,-17,.1),(-.5,-21,.1)]):desk.tube(a,b,.14,'Cable',8)
desk.save('SM_AgedGreenDeskLamp',smooth=True)

bed=Mesh()
bed.lathe([(0,0),(0,5),(.8,5.6),(2.5,4.8),(6,3.4),(10,4.5),(15,3.1),(18,1.5),(18.2,0)],'Ceramic')
bed.tube((0,0,18),(0,0,29),.4,'Brass')
bed.lathe([(27,11.5),(42,6.5)],'Shade',n=96,pleat=.36)
bed.lathe([(27,11.2),(42,6.2)],'ShadeInner',n=96,pleat=.32)
bed.lathe([(27,11.6),(27.5,11.6)],'Brass',n=96)
bed.lathe([(41.7,6.6),(42.2,6.6)],'Brass',n=96)
bed.lathe([(0,0),(1,1.8),(3.5,2.3),(5.2,0)],'Bulb',center=(0,0,30),n=24)
bed.tube((0,0,42),(0,0,45),.4,'Brass')
bed.save('SM_AgedPleatedBedsideLamp',smooth=True)

glasses=Mesh()
for cx in [-3.1,3.1]:
    ps=[(cx+2.6*math.cos(i*2*math.pi/40),1.9*math.sin(i*2*math.pi/40),.18) for i in range(41)]
    for a,b in zip(ps,ps[1:]):glasses.tube(a,b,.075,'Brass',6)
glasses.tube((-.6,0,.18),(.6,0,.18),.08,'Brass',6)
for x in [-5.7,5.7]:
    ps=[(x,0,.2),(x,4,.4),(x*.95,7,.55),(x*.88,7.8,.3)]
    for a,b in zip(ps,ps[1:]):glasses.tube(a,b,.075,'Brass',6)
glasses.save('SM_AgedReadingGlasses',smooth=True)

lace=Mesh();NX,NY=44,52
for j in range(NY+1):
    rawy=-46+92*j/NY;ey=max(0,abs(rawy)-32)
    y=rawy if not ey else math.copysign(32+2.0*(1-math.exp(-ey/2)),rawy)
    for i in range(NX+1):
        rawx=-43+73*i/NX;ex=max(0,-rawx-29)
        x=rawx if not ex else -29-2*(1-math.exp(-ex/2))
        z=.06-math.hypot(ex,ey)+.035*math.sin(rawx*.4)*math.cos(rawy*.3)
        z+=1.35*math.exp(-((rawx+27)**2+(abs(rawy)-31)**2)/7)
        if i==0 or j in [0,NY]:z+=.6*math.cos(rawy*.7+rawx*.5)
        lace.vtx((x,y,z),((rawx+43)/36,(rawy+46)/36))
for j in range(NY):
    for i in range(NX):
        a=j*(NX+1)+i;b=a+1;c=a+NX+1;d=c+1
        lace.tri(a+1,b+1,c+1,'Lace');lace.tri(b+1,d+1,c+1,'Lace')
lace.save('SM_AgedFridgeLaceCloth',smooth=True)
print('Built bedside cabinet, two distinct lamps, wire glasses and draped lace cloth.')
