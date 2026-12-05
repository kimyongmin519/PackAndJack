"""Crop existing color art; mirror Pack; export exact-magenta 24-bit icons."""
from pathlib import Path
import sys,math,json,struct,zipfile
from collections import deque
sys.path.insert(0,r'C:/Users/User/AppData/Local/Temp/packandjack-animation-tools')
from PIL import Image,ImageDraw,ImageChops,ImageFilter,ImageOps
root=Path(__file__).parent
out=root/'Delivery';out.mkdir(exist_ok=True)
sources=Path(r'C:/Users/User/Pictures/픽셀아트/팩과 잭')
MAGENTA=(255,0,255)
def magenta(c):
    r,g,b=c
    return min(r,b)-g>30 and abs(r-b)<60
def skin(c):return min(c)>=180 and max(c)-min(c)<35
def connected_component(mask,seed):
    w,h=mask.size;pix=mask.load();seen=set();q=deque([seed]);seen.add(seed)
    while q:
        x,y=q.popleft()
        for p in [(x-1,y),(x+1,y),(x,y-1),(x,y+1)]:
            if 0<=p[0]<w and 0<=p[1]<h and pix[p] and p not in seen:seen.add(p);q.append(p)
    result=Image.new('L',mask.size)
    for p in seen:result.putpixel(p,255)
    return result
def cutline(y):
    # The hand overlaps the rim in the source. Follow the rim's existing outer
    # curve to separate the hand while retaining the spectacles on the head.
    keys=[(540,244),(560,255),(580,263),(600,269),(620,275),(640,281),(660,288),(680,296),(710,314)]
    for (a,x),(b,z) in zip(keys,keys[1:]):
        if a<=y<=b:return x+(z-x)*(y-a)/(b-a)
    return 0
report={}
icons=[]
for name,file,seed in [('Pack','exec-735c07f5-b71a-49f9-a525-1c74101b8c07.png',(550,790)),('Jack','Jack.bmp',(650,750))]:
    im=Image.open(sources/file).convert('RGB');w,h=im.size;rgb=im.load()
    white=Image.new('L',im.size);white.putdata([255 if skin(c) else 0 for c in im.get_flattened_data()])
    face=connected_component(white,seed)
    border=face.filter(ImageFilter.MaxFilter(37))
    bp=border.load();fp=face.load();mask=Image.new('L',im.size);mp=mask.load()
    for y in range(h):
        for x in range(w):
            c=rgb[x,y]
            if magenta(c):continue
            if name=='Pack':
                upper=y<=820
                lower=bool(bp[x,y]) and (bool(fp[x,y]) or max(c)<100)
                keep=(upper or lower) and 205<=x<=930 and y>=180
                if 540<=y<=710 and x<cutline(y):keep=False
            else:
                upper=y<=690 and x>=380
                lower=bool(bp[x,y]) and (bool(fp[x,y]) or max(c)<100)
                keep=(upper or lower) and x>=380 and y>=230
            if keep:mp[x,y]=255
    # Discard any isolated sampling noise, retaining the head component only.
    mask=connected_component(mask,(550,790) if name=='Pack' else (650,750))
    cropbox=mask.getbbox()
    rgba=im.convert('RGBA');rgba.putalpha(mask);rgba=rgba.crop(cropbox)
    if name=='Pack':rgba=ImageOps.mirror(rgba)
    rgba.save(root/'Review'/f'{name}_Head_Cropped.png')
    scale=min(58/rgba.width,58/rgba.height)
    size=(round(rgba.width*scale),round(rgba.height*scale))
    resized=rgba.convert('RGBa').resize(size,Image.Resampling.LANCZOS).convert('RGBA')
    icon=Image.new('RGB',(64,64),MAGENTA)
    left=(64-size[0])//2;top=(64-size[1])//2
    background=set()
    for y in range(64):
        for x in range(64):
            ix,iy=x-left,y-top
            if 0<=ix<size[0] and 0<=iy<size[1]:
                r,g,b,a=resized.getpixel((ix,iy))
                if a>=128 and not magenta((r,g,b)):
                    icon.putpixel((x,y),(r,g,b));continue
            background.add((x,y))
    bmp=out/f'{name}_Head_Right_64.bmp'
    icon.save(bmp);icon.save(out/f'{name}_Head_Right_64.png')
    loaded=Image.open(bmp).convert('RGB')
    assert loaded.size==(64,64)
    assert struct.unpack_from('<H',bmp.read_bytes(),28)[0]==24
    assert ImageChops.difference(icon,loaded).getbbox() is None
    assert all(loaded.getpixel(p)==MAGENTA for p in background)
    assert all(not magenta(loaded.getpixel((x,y))) for y in range(64) for x in range(64) if (x,y) not in background)
    report[name]={'source':str(sources/file),'cropBox':list(cropbox),'iconSize':[64,64],'headSize':list(size),'horizontalMirror':name=='Pack','bmpBitsPerPixel':24,'exactMagentaBackgroundPixels':len(background),'invalidBackgroundPixels':0}
    icons.append(icon)
preview=Image.new('RGB',(512,256),MAGENTA)
for i,im in enumerate(icons):preview.paste(im.resize((256,256),Image.Resampling.NEAREST),(i*256,0))
preview.save(root/'Review'/'Pack_Jack_Heads64_Preview.png')
(out/'Validation.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
with zipfile.ZipFile(root/'Pack_Jack_Heads_Right_64.zip','w',compression=zipfile.ZIP_DEFLATED) as z:
    for file in out.iterdir():z.write(file,arcname=file.name)
print(json.dumps(report,indent=2))
