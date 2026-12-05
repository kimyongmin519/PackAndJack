from pathlib import Path
import sys,json
sys.path.insert(0,r'C:/Users/User/AppData/Local/Temp/packandjack-animation-tools')
from PIL import Image,ImageDraw
from collections import deque
root=Path(__file__).parent
folder=Path(r'C:/Users/User/Pictures/픽셀아트/팩과 잭')
sources={'Pack':'Pack_running_black_silhouette_half.bmp','Jack':'Jack_black_silhouette_half.bmp'}
def components(mask):
    w,h=mask.size;pix=mask.load();seen=set();result=[]
    for y in range(h):
        for x in range(w):
            if not pix[x,y] or (x,y) in seen:continue
            group=[];q=deque([(x,y)]);seen.add((x,y))
            while q:
                px,py=q.popleft();group.append((px,py))
                for nx,ny in [(px-1,py),(px+1,py),(px,py-1),(px,py+1)]:
                    if 0<=nx<w and 0<=ny<h and pix[nx,ny] and (nx,ny) not in seen:
                        seen.add((nx,ny));q.append((nx,ny))
            result.append(group)
    return sorted(result,key=len,reverse=True)
overview=Image.new('RGB',(2*528,744),(50,52,56))
for i,(name,filename) in enumerate(sources.items()):
    image=Image.open(folder/filename).convert('RGB').resize((132,186),Image.Resampling.NEAREST)
    image.save(root/'Review'/f'{name}_Source132.bmp')
    mask=Image.new('L',image.size);mask.putdata([255 if rgb==(0,0,0) else 0 for rgb in image.getdata()])
    groups=components(mask)
    print(name,[(len(g),(min(x for x,y in g),min(y for x,y in g),max(x for x,y in g),max(y for x,y in g))) for g in groups])
    draw=ImageDraw.Draw(image)
    for y in [120,125,130,135,140,150,160]:
        draw.line((0,y,131,y),fill=(0,200,255),width=1)
        draw.text((0,y-8),str(y),fill='white')
    overview.paste(image.resize((528,744),Image.Resampling.NEAREST),(i*528,0))
overview.save(root/'Review'/'Rig_Reference132.png')
