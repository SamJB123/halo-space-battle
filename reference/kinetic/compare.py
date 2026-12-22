"""A silent native-frame comparison. Top is 03 from the project, in its original
colour and exposure. Bottom is the continuous external track."""
from pathlib import Path
import subprocess as sp,sys
key=sys.argv[1]
assert key.isalnum()
base=Path('build/kinetic')
remaster=Path('film/29a-The-Catch.mp4') if key=='final' else base/f'brace/build/launch{key}.mp4'
pair=Path('reference/kinetic/Source-and-remaster.mp4') if key=='final' else base/f'Compare-the-Catch-{key}.mp4'
a,b=2556,2655
shift=3480
match='scale=1920:804:flags=lanczos:in_color_matrix=bt709:out_color_matrix=bt709:in_range=tv:out_range=tv,' if key=='final' else ''
def side(index,start,crop,label):
    return (f'[{index}:v]trim=start_frame={start}:end_frame={start+b-a},'
            f'{crop}setsar=1,settb=1/30000,setpts=4004*N[{label}]')
flt=';'.join([side(0,a,'crop=1920:804:0:138,','top'),
              side(1,a+shift-5800,match,'bot'),'[top][bot]vstack=inputs=2:shortest=1[check]'])
sp.run(['ffmpeg','-v','error','-xerror','-nostdin','-y','-threads','3','-i','03_Cairo_Closing_1080p.mp4','-i',remaster,
        '-filter_complex_threads','2','-filter_complex',flt,'-map','[check]','-an','-r','7500/1001','-frames:v',str(b-a),
        '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-c:v','libx264','-threads:v','4',
        '-pix_fmt','yuv420p','-crf','14','-preset','fast','-movflags','+faststart',pair],check=True)
out=sp.check_output(['ffprobe','-v','error','-count_frames','-select_streams','v:0','-show_entries',
    'stream=width,height,nb_read_frames,r_frame_rate,duration','-of','default=nw=1',pair]).decode()
print(out)
assert f'nb_read_frames={b-a}' in out and 'r_frame_rate=7500/1001' in out
