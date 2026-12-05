"""Keep the chosen original 12 poses; resize only one shared head master."""
from pathlib import Path
import sys,json,hashlib,struct
from collections import deque
sys.path.insert(0,r'C:/Users/User/AppData/Local/Temp/packandjack-animation-tools')
from PIL import Image,ImageDraw,ImageChops
root=Path(__file__).parent
out=root/'Delivery_OriginalMotion_SmallHead';out.mkdir(exist_ok=True)
W,H,N=132,186,12
magenta=(255,0,255)
source=Image.open(root/'Delivery'/'Pack_Run12_132x186.bmp').convert('RGB')
info=json.loads((root/'Delivery'/'Pack_Run12.json').read_text())
body=Image.open(root/'Review'/'Pack_BodyTemplate.png').convert('L')
head=Image.new('L',(W,H));head.paste(body.crop((0,0,W,110)),(0,0))
headbox=head.getbbox();headcrop=head.crop(headbox)
small=headcrop.resize((round(headcrop.width*.85),round(headcrop.height*.85)),Image.Resampling.NEAREST)
left=round(65+(headbox[0]-65)*.85)
top=110-small.height
def shift(mask,dy):
    result=Image.new('L',(W,H));result.paste(mask,(0,dy));return result
def maskof(frame):
    mask=Image.new('L',(W,H));mask.putdata([255 if rgb==(0,0,0) else 0 for rgb in frame.get_flattened_data()]);return mask
def groups(mask):
    points={(x,y) for y in range(H) for x in range(W) if mask.getpixel((x,y))};result=[]
    while points:
        p=points.pop();q=deque([p]);g=[p]
        while q:
            x,y=q.popleft()
            for dx in [-1,0,1]:
                for dy in [-1,0,1]:
                    p=(x+dx,y+dy)
                    if p in points:points.remove(p);q.append(p);g.append(p)
        result.append(g)
    return sorted(result,key=len,reverse=True)
original_masks=[maskof(source.crop((i*W,0,(i+1)*W,H))) for i in range(N)]
original_hand_sets=[{frozenset(g) for g in groups(mask)[1:]} for mask in original_masks]
candidate=None
for up in range(7):
    headmaster=Image.new('L',(W,H));headmaster.paste(small,(left,top-up))
    if up:
        # Reconnect just the narrow neck when a small upward clearance is needed.
        bottom=[x for x in range(W) if headmaster.getpixel((x,109-up))]
        torso_edge=[x for x in range(W) if body.getpixel((x,110))]
        assert bottom and torso_edge
        ImageDraw.Draw(headmaster).polygon([(min(bottom),109-up),(max(bottom),109-up),
            (max(torso_edge),110),(min(torso_edge),110)],fill=255)
    masks=[];unchanged_pixels=0
    for i,old in enumerate(original_masks):
        dy=info['frames'][i]['bodyTranslation'][1]
        removed=shift(head,dy);added=shift(headmaster,dy)
        result=ImageChops.lighter(ImageChops.subtract(old,removed),added)
        parts=groups(result)
        if len(parts)!=3 or {frozenset(g) for g in parts[1:]}!=original_hand_sets[i]:break
        # Every pixel outside the old/new head-and-neck region must stay exact.
        allowed=ImageChops.lighter(removed,added)
        diff=ImageChops.difference(old,result)
        assert ImageChops.subtract(diff,allowed).getbbox() is None
        masks.append(result)
    if len(masks)==N:candidate=(up,masks,headmaster);break
assert candidate is not None,'Could not keep both original floating hands detached'
up,masks,headmaster=candidate
frames=[]
for mask in masks:
    frame=Image.new('RGB',(W,H),magenta);frame.paste((0,0,0),(0,0,W,H),mask);frames.append(frame)
sheet=Image.new('RGB',(W*N,H),magenta)
for i,frame in enumerate(frames):sheet.paste(frame,(i*W,0))
stem='Pack_Run12_SmallHead15_132x186'
bmp=out/f'{stem}.bmp';png=out/f'{stem}.png'
sheet.save(bmp);sheet.save(png)
for file in [bmp,png]:
    check=Image.open(file).convert('RGB')
    assert check.size==(1584,186)
    assert set(check.get_flattened_data())=={(0,0,0),magenta}
    assert ImageChops.difference(sheet,check).getbbox() is None
assert struct.unpack_from('<H',bmp.read_bytes(),28)[0]==24
assert len({hashlib.sha256(f.tobytes()).hexdigest() for f in frames})==12
preview=[]
for frame in frames:
    p=frame.copy();p.putdata([(228,231,237) if rgb==magenta else rgb for rgb in frame.get_flattened_data()])
    preview.append(p.resize((264,372),Image.Resampling.NEAREST).convert('P',palette=Image.Palette.ADAPTIVE,colors=2))
preview[0].save(out/'Pack_Run12_SmallHead15_Preview.gif',save_all=True,append_images=preview[1:],duration=[40,40,40,40,40,50]*2,loop=0,disposal=2,optimize=False)
contact=Image.new('RGB',(840,416),(43,45,51));draw=ImageDraw.Draw(contact)
for i,f in enumerate(frames):
    x=i%6*140+4;y=i//6*208;contact.paste(f,(x,y));draw.text((x,y+189),str(i).zfill(2),fill='white')
contact.save(root/'Review'/'Pack_OriginalMotion_SmallHead15_Contact.png')
report={'frameSize':[132,186],'sheetSize':[1584,186],'frameCount':12,'fps':24,
    'headOriginalSize':list(headcrop.size),'headRevisedSize':list(small.size),'headScale':.85,
    'headUpwardClearancePixels':up,'neckAdjustmentPixels':up,'handsExactOriginalPixels':True,
    'legsExactOriginalPixels':True,'originalBodyTranslationsPreserved':True,
    'changesOutsideHeadAndNeck':0,'background':[255,0,255],'bmpBitsPerPixel':24}
(out/'Validation.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(json.dumps(report,indent=2))
