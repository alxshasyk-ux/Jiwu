"""Make mostly square, full-UV paper sheets with a few small edge tears."""
from pathlib import Path

OUT = Path(__file__).parent
OUTLINES = [
    [(-50,-50),(-50,20),(-49.2,21),(-50,22),(-50,50),(50,50),(50,13),(49.3,11),(50,9),(50,-50),(15,-50),(14,-49.3),(12,-50)],
    [(-50,-50),(-50,48.7),(-48.8,50),(50,50),(50,-15),(49.1,-16),(50,-17),(50,-50),(-20,-50),(-21,-49.4),(-22,-50)],
    [(-50,-50),(-50,-8),(-49.4,-7),(-50,-5),(-50,50),(18,50),(19,49.25),(20,50),(50,50),(50,-48.8),(48.9,-50)],
]
for number, outline in enumerate(OUTLINES, 1):
    points = [(0,0)] + outline
    lines = [f'o PosterPaper_{number}', 's 1']
    for x,z in points:
        # A tiny lift at one corner; the long edges and other corners stay straight.
        curl = max(0, (x-43)/7) * max(0, (z-43)/7) * 0.22
        lines.append(f'v {x:.6f} {curl:.6f} {z:.6f}')
    for x,z in points:
        # OBJ's handedness conversion reverses the sheet's front-facing X axis in UE.
        lines.append(f'vt {(50-x)/100:.8f} {(z+50)/100:.8f}')
    lines.append('vn 0.0 1.0 0.0')
    for i in range(len(outline)):
        a,b=i+2,((i+1)%len(outline))+2
        lines.append(f'f 1/1/1 {a}/{a}/1 {b}/{b}/1')
    (OUT / f'PosterPaper_{number}.obj').write_text('\n'.join(lines)+'\n', encoding='ascii')
print('Created three paper meshes with full-image UVs and minor, asymmetric edge wear.')
