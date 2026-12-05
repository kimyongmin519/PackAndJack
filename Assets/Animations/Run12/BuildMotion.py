"""Reuse each character's single 132x186 bitmap body with a deterministic leg rig.
No independent redraw, scaling, rotation or morphing of the body between frames.
"""
from pathlib import Path
import sys, math, json, hashlib, struct
from collections import deque
sys.path.insert(0,r'C:/Users/User/AppData/Local/Temp/packandjack-animation-tools')
from PIL import Image,ImageDraw,ImageChops
root=Path(__file__).parent
delivery=root/'Delivery'
delivery.mkdir(exist_ok=True)
W,H,N=132,186,12
MAGENTA=(255,0,255)
SS=4
def components(mask):
    pix=mask.load();seen=set();groups=[]
    for y in range(H):
        for x in range(W):
            if not pix[x,y] or (x,y) in seen:continue
            group=[];q=deque([(x,y)]);seen.add((x,y))
            while q:
                px,py=q.popleft();group.append((px,py))
                for nx,ny in [(px-1,py),(px+1,py),(px,py-1),(px,py+1)]:
                    if 0<=nx<W and 0<=ny<H and pix[nx,ny] and (nx,ny) not in seen:
                        seen.add((nx,ny));q.append((nx,ny))
            groups.append(group)
    return sorted(groups,key=len,reverse=True)
def pointmask(points):
    mask=Image.new('L',(W,H))
    for p in points:mask.putpixel(p,255)
    return mask
def threshold(im):return im.point(lambda v:255 if v>=128 else 0)
def shift(mask,dx,dy):
    out=Image.new('L',(W,H));out.paste(mask,(int(dx),int(dy)));return out
def template(name):
    im=Image.open(root/'Review'/f'{name}_Source132.bmp').convert('RGB')
    mask=Image.new('L',(W,H));mask.putdata([255 if c==(0,0,0) else 0 for c in im.get_flattened_data()])
    groups=components(mask)
    main=pointmask(groups[0])
    if name=='Pack':
        hands=sorted([pointmask(g) for g in groups[1:3]],key=lambda m:m.getbbox()[0])
        cutoff=126
        hem=[(40,124),(69,124),(68,130),(62,133),(53,133),(45,130),(40,127)]
        hips=[(49,128),(63,130)]
        centers=[(30,112),(91,118)]
    else:
        hands=[pointmask(groups[1])]
        # Original Jack's front hand touches his chin by one pixel after reduction.
        # Separate that hand once in the rig instead of carrying a false arm/bridge.
        handroi=(90,100,105,116)
        front=Image.new('L',(W,H));front.paste(main.crop(handroi),handroi[:2])
        frontpts=max(components(front),key=len)
        front=pointmask(frontpts)
        main=ImageChops.subtract(main,front)
        hands.append(front)
        cutoff=124
        hem=[(39,122),(76,122),(75,127),(71,130),(62,132),(52,131),(44,128),(40,125)]
        hips=[(49,127),(64,129)]
        centers=[(28,112),(103,120)]
    body=Image.new('L',(W,H));body.paste(main.crop((0,0,W,cutoff+1)),(0,0))
    ImageDraw.Draw(body).polygon(hem,fill=255)
    handcrops=[]
    for hand in hands:
        box=hand.getbbox();handcrops.append(hand.crop(box))
    assert len(components(body))==1
    body.save(root/'Review'/f'{name}_BodyTemplate.png')
    return body,handcrops,hips,centers
def legpoints(hip,phase,bob):
    hx,hy=hip[0],hip[1]+bob
    phase%=1
    if phase<.5:
        s=phase*2
        x=20-38*s
        y=158
        pitch=0
    else:
        s=(phase-.5)*2
        x=-18+38*s-76/(2*math.pi)*math.sin(2*math.pi*s)
        y=158-18*math.sin(math.pi*s)**2
        pitch=-.7*math.sin(2*math.pi*s)
    ankle=(hx+x,y)
    dx,dy=ankle[0]-hx,ankle[1]-hy
    distance=math.hypot(dx,dy)
    upper,lower=19,20
    assert distance<upper+lower, (distance,phase)
    along=(upper**2-lower**2+distance**2)/(2*distance)
    height=math.sqrt(max(0,upper**2-along**2))
    # Bend the knee toward screen right, consistent with the run direction.
    knee=(hx+dx*along/distance+dy*height/distance,hy+dy*along/distance-dx*height/distance)
    toe=(ankle[0]+7*math.cos(pitch),ankle[1]+7*math.sin(pitch))
    return [(hx,hy),knee,ankle,toe],phase<.5
def legmask(points):
    canvas=Image.new('L',(W*SS,H*SS));draw=ImageDraw.Draw(canvas)
    pts=[(round(x*SS),round(y*SS)) for x,y in points]
    draw.line(pts[:3],fill=255,width=6*SS,joint='curve')
    draw.line(pts[2:],fill=255,width=5*SS)
    for x,y in pts[:3]:draw.ellipse((x-3*SS,y-3*SS,x+3*SS,y+3*SS),fill=255)
    x,y=pts[3];draw.ellipse((x-2.5*SS,y-2.5*SS,x+2.5*SS,y+2.5*SS),fill=255)
    return threshold(canvas.resize((W,H),Image.Resampling.BOX))
def recolor(mask,background=MAGENTA):
    frame=Image.new('RGB',(W,H),background);frame.paste((0,0,0),(0,0,W,H),mask);return frame
def preview_gif(frames,path):
    # 500ms total / 12 frames; GIF timing is quantized to 10ms.
    images=[]
    for frame in frames:
        rgb=frame.copy()
        rgb.putdata([(228,231,237) if c==MAGENTA else c for c in frame.get_flattened_data()])
        images.append(rgb.resize((W*3,H*3),Image.Resampling.NEAREST).convert('P',palette=Image.Palette.ADAPTIVE,colors=2))
    images[0].save(path,save_all=True,append_images=images[1:],duration=[40,40,40,40,40,50]*2,loop=0,disposal=2,optimize=False)
reports={}
for name in ['Pack','Jack']:
    body,hands,hips,centers=template(name)
    frames=[];metadata=[];template_hash=hashlib.sha256(body.tobytes()).hexdigest()
    for i in range(N):
        phase=i/N
        # Two small hops per full left/right stride; template shape is never altered.
        bob=-round(2*(1-math.cos(4*math.pi*phase))/2)
        bodyframe=shift(body,0,bob)
        combined=bodyframe.copy()
        legmeta=[]
        for k,hip in enumerate(hips):
            points,planted=legpoints(hip,phase+k*.5,bob)
            combined=ImageChops.lighter(combined,legmask(points))
            legmeta.append({'joints':points,'stance':planted})
        handmeta=[]
        for k,(hand,(base_x,base_y)) in enumerate(zip(hands,centers)):
            swing=math.sin(2*math.pi*phase+k*math.pi)
            cx=base_x+round(4*swing)
            cy=base_y+bob+round(2*swing)
            handframe=Image.new('L',(W,H))
            handframe.paste(hand,(round(cx-hand.width/2),round(cy-hand.height/2)))
            # Hands must be detached, with at least one empty pixel around them.
            expanded=combined.filter(__import__('PIL.ImageFilter',fromlist=['MaxFilter']).MaxFilter(3))
            overlap=ImageChops.multiply(expanded,handframe).getbbox()
            assert not overlap,(name,i,k,'Hand too close to body',overlap)
            combined=ImageChops.lighter(combined,handframe)
            handmeta.append({'center':[cx,cy],'size':list(hand.size)})
        parts=components(combined)
        assert len(parts)==3,(name,i,'Expected one body and two floating hands',len(parts))
        box=combined.getbbox()
        assert box[0]>=3 and box[1]>=3 and box[2]<=W-3 and box[3]<=H-3,(name,i,box)
        frame=recolor(combined)
        assert set(frame.get_flattened_data())=={MAGENTA,(0,0,0)}
        frames.append(frame)
        metadata.append({'index':i,'sourceRect':[i*W,0,W,H],'bodyTranslation':[0,bob],
            'bodyTemplateHash':template_hash,'hands':handmeta,'legs':legmeta,'bounds':list(box)})
    hashes=[hashlib.sha256(f.tobytes()).hexdigest() for f in frames]
    assert len(set(hashes))==12,(name,'Duplicate frames')
    deltas=[sum(a!=b for a,b in zip(frames[i].get_flattened_data(),frames[(i+1)%N].get_flattened_data())) for i in range(N)]
    assert max(deltas)<W*H*.08,(name,'Large inter-frame jump',deltas)
    assert deltas[-1]<=max(deltas[:-1])*1.3,(name,'Loop seam jump',deltas)
    sheet=Image.new('RGB',(W*N,H),MAGENTA)
    for i,frame in enumerate(frames):sheet.paste(frame,(i*W,0))
    bmp=delivery/f'{name}_Run12_132x186.bmp'
    sheet.save(bmp)
    sheet.save(delivery/f'{name}_Run12_132x186.png')
    actual=Image.open(bmp)
    assert actual.size==(1584,186)
    assert set(actual.get_flattened_data())=={MAGENTA,(0,0,0)}
    assert struct.unpack_from('<H',bmp.read_bytes(),28)[0]==24
    for i,frame in enumerate(frames):assert ImageChops.difference(actual.crop((i*W,0,(i+1)*W,H)),frame).getbbox() is None
    preview_gif(frames,delivery/f'{name}_Run12_Preview.gif')
    # Readable contact sheet; guide borders do not enter the actual sprite sheet.
    contact=Image.new('RGB',(6*(W+8),2*(H+22)),(43,45,51));draw=ImageDraw.Draw(contact)
    for i,frame in enumerate(frames):
        x=i%6*(W+8)+4;y=i//6*(H+22)
        contact.paste(frame,(x,y));draw.text((x,y+H+3),f'{i:02d}',fill='white')
    contact.save(root/'Review'/f'{name}_ContactSheet.png')
    report={'frameSize':[W,H],'frameCount':N,'sheetSize':[W*N,H],'columns':12,'rows':1,
        'fps':24,'cycleDurationSeconds':.5,'frameDurationMs':1000/24,
        'backgroundRGB':list(MAGENTA),'silhouetteRGB':[0,0,0],
        'bodyTemplateHash':template_hash,'bodyScaleAcrossAllFrames':[1,1],
        'bodyRotationDegrees':0,'bodyBobPixels':2,'handComponentsPerFrame':2,
        'uniqueFrames':12,'framePixelDeltasIncludingLoop':deltas,'frames':metadata}
    (delivery/f'{name}_Run12.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    reports[name]={k:v for k,v in report.items() if k!='frames'}
print(json.dumps(reports,indent=2))
(root/'Validation.json').write_text(json.dumps(reports,indent=2),encoding='utf-8')
