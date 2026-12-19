"""Make a 30-second CRT news clip, preserving the original 1991 outputs."""
from pathlib import Path
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT/'_tools'))
import numpy as np
import imageio_ffmpeg
from PIL import Image
import build_tv as crt

FF = imageio_ffmpeg.get_ffmpeg_exe()
SOURCE = ROOT/'source'/'HKNews_19970623_full.mp4'
CLEAN = ROOT/'source'/'HKNews_19970623_selected_30s.mp4'
OUT = ROOT.parents[1]/'Content'/'Movies'/'HauntedTV'/'HKTV_1997_News_30s_CRT.mp4'
START = 31.5

subprocess.run([FF,'-y','-hide_banner','-loglevel','error','-ss',str(START),'-i',str(SOURCE),
    '-t','30','-vf','crop=492:360:74:0,scale=640:480:flags=lanczos,setsar=1,fps=25',
    '-c:v','libx264','-crf','18','-preset','fast','-pix_fmt','yuv420p',
    '-c:a','aac','-b:a','128k','-ar','48000','-ac','1',str(CLEAN)],check=True)

decode=subprocess.Popen([FF,'-hide_banner','-loglevel','error','-i',str(CLEAN),'-an',
    '-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE)
encode=crt.encoder(OUT,CLEAN,False)
rng=np.random.default_rng(19970623)
frame_size=640*480*3
count=0
try:
    while True:
        data=decode.stdout.read(frame_size)
        if not data:
            break
        assert len(data)==frame_size
        frame=np.frombuffer(data,dtype=np.uint8).reshape(480,640,3)
        aged=crt.treatment(frame,count,False,rng).astype(np.float32)
        # Keep the broadcast readable and retain more of its original colour.
        result=aged*.72+frame.astype(np.float32)*.28
        t=count/25
        if 13.52<=t<13.68 or 29.72<=t<30:
            # A brief receiver dropout rather than a prolonged flashing effect.
            result=result*.35+crt.snow(rng)*.48
        if 13.24<=t<13.8:
            row=int((t*490)%430)
            result[row:row+16]=np.roll(result[row:row+16],25,axis=1)
        result=np.clip(result,0,255).astype(np.uint8)
        encode.stdin.write(result.tobytes())
        if count in (75,200,340,550):
            Image.fromarray(result).save(ROOT/f'news1997_preview_{count}.jpg')
        count+=1
        if count%250==0:
            print(f'Rendered {count/25:.0f}/30 seconds',flush=True)
finally:
    decode.stdout.close()
    encode.stdin.close()
assert decode.wait()==0
assert encode.wait()==0
assert count==750,count

info={
    'source_url':'https://www.youtube.com/watch?v=8wmIUQcmzz4',
    'source_title':'李燦榮舊日經典：1997-6-23 六點半新聞 - 回歸前八日 (上)',
    'source_channel':'LiChanWingChannel',
    'broadcast_date':'1997-06-23','source_start_seconds':START,'duration_seconds':30,
    'frames':count,'fps':25,'resolution':[640,480],
    'crop':[492,360,74,0],
    'effects':['subtle scanlines','slightly faded colour','horizontal ghosting','mild vignette',
               'fine grain','brief reception dropouts','mono filtered original audio with quiet noise'],
    'output':str(OUT),
    'rights':'Historical television footage; no distribution license acquired. Internal game atmosphere reference.'
}
(ROOT/'news1997_source.json').write_text(json.dumps(info,ensure_ascii=False,indent=2),encoding='utf-8')
print('Completed: '+str(OUT),flush=True)
