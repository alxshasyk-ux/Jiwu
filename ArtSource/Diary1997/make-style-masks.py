from pathlib import Path
import numpy as np
from PIL import Image
out=Path(__file__).parent/'Style'
out.mkdir(exist_ok=True)
y,x=np.mgrid[0:1024,0:1024]/1024
rng=np.random.default_rng(1997)
def save(name,a):
 Image.fromarray(np.uint8(np.clip(a,0,1)*255)).save(out/('T_Diary'+name+'.png'))
edge=np.minimum.reduce([abs(x-i) for i in [.012,.483,.504,.989]]+[abs(y-i) for i in [.014,.653,.67,.99]])
save('WearMask',np.exp(-edge*95)*rng.uniform(.18,1,x.shape))
r=np.hypot(x-.79,y-.79)
save('StainMask',(np.exp(-abs(r-.126)*210)*.85+np.exp(-r*9)*.48)*rng.uniform(.5,1,x.shape))
c=np.exp(-abs(x+.42*y-1.22)*185)
dy,dx=np.gradient(c*2)
save('CreaseNormal',np.stack([.5-dx,.5-dy,np.ones_like(x)],axis=2))

