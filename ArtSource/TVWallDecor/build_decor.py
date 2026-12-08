"""Aged room soft goods: volumetric pillows, closed quilt, sofa throw, canvas bag and wooden peg rail."""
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

s=Mesh();s.box((0,10,0),(88,21,2.5),'Wood')
for x in [-30,30]:
    s.box((x,.6,-10),(2,1.6,19),'Metal')
    s.tube((x,1,-18),(x,18,-1.8),.55,'Metal')
    s.tube((x,1,-1.8),(x,18,-1.8),.55,'Metal')
    for z in [-17,-4]:s.tube((x,1.4,z),(x,1.7,z),.36,'Metal',10)
s.save('SM_AgedTVWallShelf')

c=Mesh();c.box((0,0,3.6),(10.7,1.8,7.2),'TapeCase')
c.box((0,.95,3.7),(9.8,.12,5.9),'TapeBody')
c.box((0,1.04,5.5),(8.9,.12,1.3),'Label')
for x in [-2.4,2.4]:
    c.tube((x,1.02,3.3),(x,1.22,3.3),1.28,'Label',28)
    c.tube((x,1.23,3.3),(x,1.28,3.3),.47,'TapeBody',18)
for z in [5.3,5.65]:c.box((.4,1.12,z),(5.8,.04,.06),'Ink')
c.box((0,1.04,1.15),(4.4,.15,.8),'TapeBody')
c.save('SM_AgedMusicCassette')

m=Mesh();m.box((0,0,.45),(17,22,.9),'Pages')
m.quad([(-8.7,-11.3,1.0),(8.7,-11.3,1.0),(8.7,11.3,1.0),(-8.7,11.3,1.0)],'Cover',[(0,0),(1,0),(1,1),(0,1)])
m.box((-8.6,0,.5),(.3,22.6,1.1),'Binding')
m.save('SM_AgedMusicMagazine')

# Pale plastic roses and drooping leaves in a small old ceramic vase.
f=Mesh();f.lathe([(0,0),(0,3.6),(.5,4.2),(2,4.4),(9,4.8),(13,3),(15,2.9),(15.3,3.1)],'Vase',n=40)
def leaf(mesh,a,b,width):
    dx,dy,dz=[b[k]-a[k] for k in range(3)];normal=norm((-dy,dx,.2));mid=[a[k]+(b[k]-a[k])*.58 for k in range(3)]
    left=[mid[k]+width*normal[k] for k in range(3)];right=[mid[k]-width*normal[k] for k in range(3)]
    ridge=[mid[0],mid[1],mid[2]+.65]
    mesh.quad([a,left,b,ridge],'Leaf');mesh.quad([a,ridge,b,right],'Leaf')
for k,(x,y,z) in enumerate([(-9,0,39),(4,3,44),(10,-3,34),(-3,-5,34),(15,8,28),(-14,6,26)]):
    pts=[(k*.25-1,0,12),(x*.25,y*.25,23),(x*.7,y*.7,z-6),(x,y,z)]
    for a,b in zip(pts,pts[1:]):f.tube(a,b,.13,'Stem',7)
    for j in range(2):
        a=pts[j+1];b=(a[0]+(-1 if (k+j)%2 else 1)*7,a[1]+3,a[2]+(3 if j==0 else -3));leaf(f,a,b,2.0)
    # Curved overlapping petals, three concentric rings.
    for ring in range(3):
        n=6+ring;radius=1.2+ring*1.1
        for i in range(n):
            ang=2*math.pi*i/n+ring*.46;rows=[]
            for j in range(9):
                v=j/8;row=[]
                for t in range(9):
                    u=t/8;aa=ang+(u-.5)*1.45;rr=.6+v*radius
                    zz=z+.6+2.4*math.sin(v*math.pi*.72)-ring*.7-1.6*v*v+.32*math.sin(u*math.pi)
                    dy=rr*math.sin(aa);dz=zz-z;tilt=-55*math.pi/180
                    row.append(f.vtx((x+rr*math.cos(aa),y+dy*math.cos(tilt)-dz*math.sin(tilt),z+dy*math.sin(tilt)+dz*math.cos(tilt)),(.15+.7*u,.15+.7*v)))
                rows.append(row)
            for j in range(8):
                for t in range(8):
                    a,b,c0,d=rows[j][t],rows[j][t+1],rows[j+1][t],rows[j+1][t+1]
                    f.tri(a,b,c0,'Rose' if k%2 else 'CreamFlower');f.tri(b,d,c0,'Rose' if k%2 else 'CreamFlower')
f.save('SM_AgedFadedPlasticFlowerVase',True)

b=Mesh();N=64;H=25
def basketpoint(a,z,offset=0):
    r=.72+.28*(z/H)**.7
    return ((23*r+offset)*math.cos(a),(16*r+offset)*math.sin(a),z)
for row in range(22):
    z=1+row*1.1
    ps=[basketpoint(i*2*math.pi/N,z,.22*math.sin(i*math.pi/2+row*math.pi)) for i in range(N+1)]
    for a,c0 in zip(ps,ps[1:]):b.tube(a,c0,.38,'WickerLight' if row%3 else 'WickerDark',6)
for i in range(40):
    a=i*2*math.pi/40;ps=[basketpoint(a,H*j/44,.35*math.cos(j*math.pi+i)) for j in range(45)]
    for p,q in zip(ps,ps[1:]):b.tube(p,q,.31,'WickerDark' if i%4==0 else 'WickerLight',6)
for z in [.5,24.7,25.3]:
    ps=[basketpoint(i*2*math.pi/N,z) for i in range(N+1)]
    for p,q in zip(ps,ps[1:]):b.tube(p,q,.53,'WickerDark',8)
for side in [-1,1]:
    ps=[(side*22,5.6*math.cos(j*math.pi/30),24+7*math.sin(j*math.pi/30)) for j in range(31)]
    for p,q in zip(ps,ps[1:]):b.tube(p,q,.65,'WickerDark',8)
b.box((0,0,.8),(30,20,1),'WickerDark');b.save('SM_AgedWickerSewingBasket',True)

# Loose fabric visible inside the basket and draped over its front rim.
t=Mesh();nx,ny=42,62
for j in range(ny+1):
    rawy=-13+52*j/ny;over=max(0,rawy-15)
    y=rawy if over==0 else 15+2*(1-math.exp(-over/2))
    for i in range(nx+1):
        x=-17+34*i/nx;z=20+2.0*math.sin(x*.27+rawy*.12)+1.0*math.cos(rawy*.31)-over*.82
        z+=5*math.exp(-((rawy-13)/5)**2)
        t.vtx((x,y,z),(.12+.76*i/nx,.12+.76*j/ny))
for j in range(ny):
    for i in range(nx):
        a=j*(nx+1)+i+1;c0=a+nx+1;t.tri(a,a+1,c0,'Cloth');t.tri(a+1,c0+1,c0,'Cloth')
t.save('SM_AgedBasketFloralCloth',True)

yarn=Mesh()
for z in [-.5,0,.5]:yarn.lathe([(-4,0),(-3.5,2.3),(-1,4.3),(1,4.3),(3.5,2.3),(4,0)],'Yarn',center=(0,0,4),n=32)
for i in range(24):
    a=i*.37;ps=[]
    for j in range(49):
        t0=j*2*math.pi/48;r=4.16
        ps.append((r*math.cos(t0)*math.cos(a)-.4*math.sin(a),r*math.cos(t0)*math.sin(a)+.4*math.cos(a),4+r*math.sin(t0)*.9))
    for p,q in zip(ps,ps[1:]):yarn.tube(p,q,.08,'Thread',5)
yarn.save('SM_AgedLooseYarnBall',True)

fan=Mesh();fan.tube((0,0,0),(0,0,17),.62,'WickerDark',12)
# Thin woven palm leaf, broad at its head, gently cupped.
nt,nr=72,20
for j in range(nr+1):
    r=j/nr
    for i in range(nt+1):
        a=2*math.pi*i/nt;x=11*r*math.cos(a);z=24+13*r*math.sin(a)
        y=.8*r*r+.13*math.cos(a*24)*r
        fan.vtx((x,y,z),(x/25+.5,(z-11)/28))
for j in range(nr):
    for i in range(nt):
        a=j*(nt+1)+i+1;c0=a+nt+1;fan.tri(a,a+1,c0,'Palm');fan.tri(a+1,c0+1,c0,'Palm')
ps=[(11*math.cos(i*2*math.pi/72),.8,24+13*math.sin(i*2*math.pi/72)) for i in range(73)]
for p,q in zip(ps,ps[1:]):fan.tube(p,q,.18,'WickerDark',6)
for i in range(17):
    a=i*2*math.pi/17;fan.tube((0,0,13),(10.7*math.cos(a),.82,24+12.7*math.sin(a)),.055,'WickerDark',5)
fan.save('SM_AgedPalmHandFan',True)

remote=Mesh();remote.box((0,0,.7),(4.4,14,1.4),'RemoteBody')
for j in range(6):
    for i in range(3):remote.box(((i-1)*.95,-3.8+j*1.4,1.52),(.63,.68,.22),'Button')
remote.box((0,5.2,1.5),(1.0,.8,.25),'Power');remote.save('SM_AgedTVRemote')
print('Built shelf, cassette, magazine, plastic bouquet, woven basket, draped cloth, yarn, palm fan and remote.')

