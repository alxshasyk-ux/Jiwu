"""Build two CRT treatments and a separate static loop; never edits the source."""
from pathlib import Path
import argparse
import json
import math
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / '_tools'))
import numpy as np
import imageio_ffmpeg
from PIL import Image, ImageDraw

FF = imageio_ffmpeg.get_ffmpeg_exe()
W, H, FPS = 640, 480, 25
OUT = ROOT.parents[1] / 'Content' / 'Movies' / 'HauntedTV'
OUT.mkdir(parents=True, exist_ok=True)


def encoder(path, source=None, strong=False):
    args = [FF, '-y', '-hide_banner', '-loglevel', 'error', '-f', 'rawvideo',
            '-pixel_format', 'rgb24', '-video_size', f'{W}x{H}', '-framerate', str(FPS), '-i', '-']
    if source:
        args += ['-i', str(source), '-f', 'lavfi', '-i', 'anoisesrc=color=pink:amplitude=0.08:sample_rate=48000',
                 '-filter_complex', f'[1:a]highpass=f=180,lowpass=f=3200,volume=0.7[a];'
                 f'[2:a]volume={0.42 if strong else 0.13}[n];[a][n]amix=inputs=2:duration=first:normalize=0[m]',
                 '-map', '0:v', '-map', '[m]', '-c:a', 'aac', '-b:a', '128k', '-ac', '1', '-ar', '48000']
    else:
        args += ['-f', 'lavfi', '-i', 'anoisesrc=color=pink:amplitude=0.045:sample_rate=48000',
                 '-map', '0:v', '-map', '1:a', '-c:a', 'aac', '-b:a', '96k', '-ac', '1']
    args += ['-c:v', 'libx264', '-preset', 'fast', '-crf', '24', '-pix_fmt', 'yuv420p',
             '-movflags', '+faststart', '-shortest', str(path)]
    return subprocess.Popen(args, stdin=subprocess.PIPE)


yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
vignette = np.clip(1 - 0.26 * (((xx-W/2)/(W/2))**2 + ((yy-H/2)/(H/2))**2), 0.48, 1)[..., None]
scan = np.where(np.arange(H) % 2, 0.87, 1).astype(np.float32)[:, None, None]
rows = np.arange(H)
cols = np.arange(W)


def snow(rng):
    n = rng.integers(22, 224, (H, W//2), dtype=np.uint8).repeat(2, axis=1)
    return np.repeat(n[..., None], 3, axis=2).astype(np.float32)


def treatment(frame, index, strong, rng):
    t = index / FPS
    f = frame.astype(np.float32)
    mono = f.mean(axis=2, keepdims=True)
    f = (mono * 0.68 + f * 0.32) * np.array([0.90, 0.98, 0.95], dtype=np.float32)
    # Analog ghosting and mild horizontal time-base instability.
    f = f * 0.92 + np.roll(f, 4 if strong else 2, axis=1) * 0.08
    offsets = np.rint(np.sin(rows/47 + t*2.2)*(1.7 if strong else 0.65)).astype(int)
    f = f[rows[:, None], (cols[None, :] + offsets[:, None]) % W]
    n = rng.normal(0, 8.0 if strong else 4.3, (H, W, 1)).astype(np.float32)
    f += n
    f *= scan * vignette * (0.95 + 0.012 * math.sin(t*12.1))
    band = (yy[:, 0] - (t*63 % (H+100) - 50))
    f *= (1 - (0.18 if strong else 0.07)*np.exp(-(band/31)**2))[:, None, None]
    # Sparse, brief loss of reception rather than constant full-screen flashing.
    burst = strong and any(a <= t < b for a,b in [(0,0.28),(8.1,8.30),(19.6,19.92),(31.1,31.30),(39.6,40.0)])
    if strong:
        for a,b in [(7.7,8.5),(19.2,20.3),(30.7,31.7),(39.3,40.3)]:
            if a <= t < b:
                y0 = int((t*430)% (H-30))
                f[y0:y0+22] = np.roll(f[y0:y0+22], int(45*math.sin(t*56)), axis=1)
    # Thin, moving head-switching noise along the lower edge.
    depth = 5 + (index % 3)
    f[-depth:] = 0.45*f[-depth:] + 0.55*snow(rng)[-depth:]
    if burst:
        f = f*0.13 + snow(rng)*0.68
    return np.clip(f,0,255).astype(np.uint8)


def build(source, name, strong):
    decoder = subprocess.Popen([FF, '-hide_banner', '-loglevel', 'error', '-i', str(source),
        '-an', '-vf', f'fps={FPS},scale={W}:{H}:flags=bilinear,setsar=1',
        '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], stdout=subprocess.PIPE)
    enc = encoder(OUT/name, source, strong)
    rng = np.random.default_rng(1991 if strong else 1999)
    count = 0
    try:
        while True:
            data = decoder.stdout.read(W*H*3)
            if not data:
                break
            if len(data) != W*H*3:
                raise RuntimeError('Incomplete decoded frame')
            frame = np.frombuffer(data,dtype=np.uint8).reshape(H,W,3)
            result = treatment(frame,count,strong,rng)
            enc.stdin.write(result.tobytes())
            if count in [150, 203, 400, 495, 780]:
                Image.fromarray(result).save(ROOT/f'{"haunted" if strong else "aged"}_{count}.jpg')
            count += 1
            if count % 250 == 0:
                print(f'{name}: {count/FPS:.0f}s rendered',flush=True)
    finally:
        decoder.stdout.close()
        enc.stdin.close()
    if decoder.wait() or enc.wait():
        raise RuntimeError('Video conversion failed')
    return {'file': str(OUT/name), 'frames':count, 'duration':count/FPS}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--source', type=Path, default=ROOT/'source'/'KCRC_1991.mp4')
    args = parser.parse_args()
    results = [build(args.source, 'HKTV_1991_AgedCRT.mp4', False),
               build(args.source, 'HKTV_1991_HauntedCRT.mp4', True)]
    rng = np.random.default_rng(1999)
    enc = encoder(OUT/'TV_Static_4s.mp4')
    for i in range(FPS*4):
        f = snow(rng)*scan*vignette*0.74
        enc.stdin.write(np.clip(f,0,255).astype(np.uint8).tobytes())
    enc.stdin.close()
    if enc.wait():
        raise RuntimeError('Static export failed')
    results.append({'file':str(OUT/'TV_Static_4s.mp4'),'duration':4.0,'frames':100})
    (ROOT/'renders.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
    sheet=Image.new('RGB',(960,780),(18,19,18))
    draw=ImageDraw.Draw(sheet)
    for row,(label,prefix) in enumerate([('AGED CRT','aged'),('HAUNTED CRT','haunted')]):
        draw.text((10,row*390+8),label,fill=(210,210,194))
        for col,index in enumerate([150,203,495]):
            im=Image.open(ROOT/f'{prefix}_{index}.jpg').resize((320,240))
            sheet.paste(im,(col*320,row*390+40))
            draw.text((col*320+10,row*390+290),f'{index/FPS:.2f}s',fill=(210,210,194))
    sheet.save(ROOT/'preview.jpg')
    print(json.dumps(results,indent=2),flush=True)


if __name__ == '__main__':
    main()
