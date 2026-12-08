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

def pillow(w,d,h,name):
    m=Mesh();nx,ny=44,40;rows=[]
    for side in [1,-1]:
        rows.append([])
        for j in range(ny+1):
            v=2*j/ny-1;row=[]
            for i in range(nx+1):
                u=2*i/nx-1
                x=w/2*u*(1-.07*abs(v)**8);y=d/2*v*(1-.07*abs(u)**8)
                fullness=max(0,(1-abs(u)**3.6)*(1-abs(v)**3.6))**.52
                wrinkle=.36*math.sin(21*u+6*v)*math.exp(-(1-abs(v))*9)+.3*math.sin(24*v-4*u)*math.exp(-(1-abs(u))*9)
                z=side*(.38+h/2*fullness)+wrinkle+.25*math.sin(3*u-2*v)
                row.append(m.vtx((x,y,z),(.12+(u+1)*.38,.12+(v+1)*.38)))
            rows[-1].append(row)
        for j in range(ny):
            for i in range(nx):
                a,b,c,d0=rows[-1][j][i],rows[-1][j][i+1],rows[-1][j+1][i],rows[-1][j+1][i+1]
                if side==1:m.tri(a,b,c,'Cotton');m.tri(b,d0,c,'Cotton')
                else:m.tri(a,c,b,'Cotton');m.tri(b,c,d0,'Cotton')
    edge=[(i,0) for i in range(nx+1)]+[(nx,j) for j in range(1,ny+1)]+[(i,ny) for i in range(nx-1,-1,-1)]+[(0,j) for j in range(ny-1,0,-1)]
    ps=[]
    for i,j in edge:
        a=rows[0][j][i];b=rows[1][j][i];p=m.v[a-1];q=m.v[b-1];ps.append(tuple((p[k]+q[k])/2 for k in range(3)))
    for k,(i,j) in enumerate(edge):
        ii,jj=edge[(k+1)%len(edge)];a=rows[0][j][i];b=rows[1][j][i];c=rows[0][jj][ii];d0=rows[1][jj][ii]
        m.tri(a,b,c,'Piping');m.tri(b,d0,c,'Piping')
    for a,b in zip(ps,ps[1:]+ps[:1]):m.tube(a,b,.12,'Piping',6)
    m.save(name,True)

pillow(55,33,13,'SM_AgedPlumpSleepingPillow')
pillow(41,39,12,'SM_AgedFloralSofaCushion')
pillow(35,30,10,'SM_AgedRoseSmallCushion')

# A closed, thick quilt: broad soft folds, a turned-back head edge and a
# hanging right side. Coordinates are centimetres; OBJ import reverses Y.
q=Mesh();nx,ny=90,96;surfaces=[]
for side in [1,-1]:
    rows=[]
    for j in range(ny+1):
        y=-64+128*j/ny;row=[]
        for i in range(nx+1):
            rawx=-46+112*i/nx;over=max(0,rawx-42)
            x=rawx if over==0 else 42+3.2*(1-math.exp(-over/3.2))
            x+=.6*math.sin(y*.14)*math.exp(-(rawx-42)**2/100)
            yy=y+1.7*math.sin(rawx*.065)+.8*math.sin(rawx*.18+y*.04)
            edgefade=max(0,min(1,(rawx+46)/9,(65-rawx)/8,(y+64)/7,(64-y)/7))
            folds=3.5*math.sin(.12*rawx+.067*y)*math.sin(.045*y+1.5)+2.3*math.cos(.088*y-.061*rawx)
            dome=5*math.exp(-((rawx+6)**2/500+(y-4)**2/1800))
            z=4+edgefade*(4+folds+dome)-over*.92
            # The top is turned back in a soft, irregular roll near the head.
            z+=7.5*math.exp(-((y-48-1.8*math.sin(rawx*.09))/8)**2)
            z+=.16*(math.sin(rawx*.61)+math.sin(y*.53+rawx*.17))
            if side==-1:z-=max(1,4.8*edgefade)
            row.append(q.vtx((x,yy,z),(.12+(rawx+46)/112*.76,.12+(y+64)/128*.76)))
        rows.append(row)
    for j in range(ny):
        for i in range(nx):
            a,b,c,d=rows[j][i],rows[j][i+1],rows[j+1][i],rows[j+1][i+1]
            mat='FoldLining' if j>82 else 'Quilt'
            if side==1:q.tri(a,b,c,mat);q.tri(b,d,c,mat)
            else:q.tri(a,c,b,'FoldLining');q.tri(b,c,d,'FoldLining')
    surfaces.append(rows)
edge=[(i,0) for i in range(nx+1)]+[(nx,j) for j in range(1,ny+1)]+[(i,ny) for i in range(nx-1,-1,-1)]+[(0,j) for j in range(ny-1,0,-1)]
for k,(i,j) in enumerate(edge):
    ii,jj=edge[(k+1)%len(edge)];a=surfaces[0][j][i];b=surfaces[1][j][i];c=surfaces[0][jj][ii];d=surfaces[1][jj][ii]
    q.tri(a,b,c,'Binding');q.tri(b,d,c,'Binding')
q.save('SM_AgedRumpledCottonQuilt',True)

# A throw laid diagonally across the sofa's right cushion and draped over
# the front. The rest of the seat stays readable.
t=Mesh();nx,ny=58,60
for j in range(ny+1):
    y=-37+74*j/ny
    for i in range(nx+1):
        rawx=-29+87*i/nx;over=max(0,rawx-22)
        x=rawx if over==0 else 22+2.8*(1-math.exp(-over/2.8))
        yy=y+3*math.sin(rawx*.05)+1.2*math.cos(rawx*.16+y*.04)
        z=.8+1.4*math.sin(y*.17+rawx*.08)+.8*math.cos(rawx*.22-y*.08)-over*.82
        if rawx< -19:z+=(-19-rawx)*1.9
        t.vtx((x,yy,z),(.12+(rawx+29)/87*.76,.12+(y+37)/74*.76))
for j in range(ny):
    for i in range(nx):
        a=j*(nx+1)+i+1;b=a+1;c=a+nx+1;d=c+1;t.tri(a,b,c,'Throw');t.tri(b,d,c,'Throw')
for j in range(0,ny+1,2):
    y=-37+74*j/ny;rawx=58;x=24.8;yy=y+3*math.sin(rawx*.05)+1.2*math.cos(rawx*.16+y*.04)
    z=.8+1.4*math.sin(y*.17+rawx*.08)+.8*math.cos(rawx*.22-y*.08)-36*.82
    t.tube((x,yy,z),(x+.4,yy+.6*math.sin(j),z-2.7),.09,'Fringe',5)
t.save('SM_AgedDrapedSofaThrow',True)

# Soft crescent-shaped zip pouch, with two slouched handles and a seam.
b=Mesh();ns,nz=64,24;rows=[]
for j in range(nz+1):
    z=24*j/nz;r=.88+.12*math.sin(math.pi*j/nz);row=[]
    for i in range(ns+1):
        a=i*2*math.pi/ns;x=14*r*math.copysign(abs(math.cos(a))**.45,math.cos(a));y=5*r*math.copysign(abs(math.sin(a))**.5,math.sin(a))
        zz=z+.7*math.sin(3*a+.3*z)*math.sin(math.pi*j/nz)
        x+=1.3*math.sin(z*.12);y+=.8*math.sin(z*.15)
        row.append(b.vtx((x,y,zz),(.12+.76*i/ns,.12+.76*j/nz)))
    rows.append(row)
for j in range(nz):
    for i in range(ns):
        a,c=rows[j][i],rows[j+1][i];b0,d=rows[j][i+1],rows[j+1][i+1]
        b.tri(a,b0,c,'Canvas');b.tri(b0,d,c,'Canvas')
for side in [-1,1]:
    ps=[(8*math.cos(math.pi*k/30),side*3.4+1.4*math.sin(k*.11),23+13*math.sin(math.pi*k/30)) for k in range(31)]
    for a,c in zip(ps,ps[1:]):b.tube(a,c,.48,'Strap',8)
b.box((0,0,.4),(21,7,.8),'Canvas');b.box((1.5,0,23.7),(23,.7,.7),'Strap')
b.save('SM_AgedSoftCanvasHandbag',True)

# Old wooden peg rail; X lies along the wall, Y projects into the room.
r=Mesh();r.box((0,0,0),(68,2.4,7),'Walnut')
for x in [-25,-9,9,25]:
    r.tube((x,0,0),(x,7,1),.85,'Walnut',12);r.lathe([(0,0),(0,1.15),(1.6,1.3),(2.1,0)],'Walnut',center=(x,7,1),n=16)
for x in [-30,30]:r.tube((x,1.25,0),(x,1.5,0),.3,'Brass',12)
r.save('SM_AgedWoodenWallPegRail')

s=Mesh();nx,ny=26,72
for j in range(ny+1):
    z=-72*j/ny
    for i in range(nx+1):
        u=i/nx;wave=math.sin(u*6*math.pi+.035*z)
        x=(u-.5)*21+.04*z+1.4*math.sin(z*.08)
        y=3.1+2.1*wave+.5*math.sin(z*.18)
        zz=z+1.4*math.sin(u*math.pi*2)+2*math.sin(z*.04)
        s.vtx((x,y,zz),(.12+.76*u,.12+.76*j/ny))
for j in range(ny):
    for i in range(nx):
        a=j*(nx+1)+i+1;b0=a+1;c=a+nx+1;d=c+1;s.tri(a,b0,c,'Scarf');s.tri(b0,d,c,'Scarf')
for i in range(18):
    x=(i/17-.5)*21-2.88+1.4*math.sin(-72*.08);y=3.1+2.1*math.sin(i/17*6*math.pi+.035*-72)+.5*math.sin(-72*.18)
    s.tube((x,y,-72),(x+.3,y+.3,-76+math.sin(i)),.07,'Fringe',5)
s.save('SM_AgedHangingFloralScarf',True)
print('Built seven distinct soft goods and one wall rail; dimensions in cm.')

