from pathlib import Path
import sys
sys.path.insert(0, r'C:/Users/User/AppData/Local/Temp/packandjack-animation-tools')
from PIL import Image, ImageDraw
import imageio_ffmpeg
root = Path(__file__).parent
video = r'C:/Users/User/Downloads/2026-12-05 11-02-34 (online-video-cutter.com).mp4'
reader = imageio_ffmpeg.read_frames(video)
meta = next(reader)
frames = [Image.frombytes('RGB', meta['size'], raw) for raw in reader]
print(meta, 'decoded_frames', len(frames))
overview = Image.new('RGB', (4*480, 3*298), '#34363a')
draw = ImageDraw.Draw(overview)
for i in range(12):
    index = round(i * (len(frames)-1) / 11)
    thumb = frames[index].resize((480,270))
    x,y = i%4*480, i//4*298
    overview.paste(thumb,(x,y))
    draw.text((x+8,y+275), f'frame {index:02d} / {index/meta["fps"]:.3f}s', fill='white')
overview.save(root/'Review'/'Reference_Overview.png')
tracked=[]
contact=Image.new('RGB',(8*160,3*202),'#34363a')
contact_draw=ImageDraw.Draw(contact)
for i in range(len(frames)):
    center=690+4.7*i
    crop=frames[i].crop((round(center-65),560,round(center+65),720))
    tracked.append(crop)
for k in range(24):
    i=k*2
    thumb=tracked[i].resize((160,180))
    x,y=k%8*160,k//8*202
    contact.paste(thumb,(x,y))
    contact_draw.text((x+8,y+184),f'{i:02d} / {i/60:.3f}s',fill='white')
contact.save(root/'Review'/'Reference_Tracked.png')
if len(sys.argv)>1:
    # User clip's runner bounding region, optionally set after overview inspection.
    box = tuple(map(int, sys.argv[1].split(',')))
    overview=Image.new('RGB',(8*240,4*260),'#34363a')
    draw=ImageDraw.Draw(overview)
    for i in range(32):
        index=round(i*(len(frames)-1)/31)
        crop=frames[index].crop(box)
        crop.thumbnail((240,235))
        x,y=i%8*240,i//8*260
        overview.paste(crop,(x+(240-crop.width)//2,y))
        draw.text((x+8,y+240),f'{index:02d} / {index/meta["fps"]:.3f}s',fill='white')
    overview.save(root/'Review'/'Reference_Runner_Phases.png')
