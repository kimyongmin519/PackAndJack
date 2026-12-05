"""Redesigned sprint, not a translated version of the old walking poses.
One fixed head/core master per character; independently articulated sprint legs.
"""
from pathlib import Path
import sys,math,json,hashlib,struct,zipfile
from collections import deque
sys.path.insert(0,r'C:/Users/User/AppData/Local/Temp/packandjack-animation-tools')
from PIL import Image,ImageDraw,ImageChops,ImageFilter
root=Path(__file__).parent
out=root/'Delivery_SprintV3';out.mkdir(exist_ok=True)
W,H,N,SS=132,186,12,4
MAGENTA=(255,0,255)
def threshold(im):return im.point(lambda c:255 if c>=128 else 0)
def shift(im,dx,dy):
    result=Image.new('L',(W,H));result.paste(im,(dx,dy));return result
def components(im):
    points={(x,y) for y in range(H) for x in range(W) if im.getpixel((x,y))};result=[]
    while points:
        p=points.pop();group=[p];queue=deque([p])
        while queue:
            x,y=queue.popleft()
            for q in [(x-1,y),(x+1,y),(x,y-1),(x,y+1)]:
                if q in points:points.remove(q);queue.append(q);group.append(q)
        result.append(group)
    return sorted(result,key=len,reverse=True)
def polygon(points):
    result=Image.new('L',(W*SS,H*SS))
    ImageDraw.Draw(result).polygon([(round(x*SS),round(y*SS)) for x,y in points],fill=255)
    return threshold(result.resize((W,H),Image.Resampling.BOX))
def master(name):
    # Keep Pack's approved 85%-sized head, not the too-large first release.
    source=Image.open(root/'Review'/f'{name}_BounceV2_BodyTemplate.png').convert('L')
    if name=='Pack':
        head=Image.new('L',(W,H));head.paste(source.crop((0,0,W,110)),(0,0))
    else:
        # Separate the head from the scarf so it can be repositioned correctly.
        clip=polygon([(48,25),(125,25),(125,107),(88,107),(71,104),(60,97),(54,89),(49,76)])
        head=ImageChops.multiply(source,clip)
    head=head.crop(head.getbbox())
    area=sum(v>0 for v in head.get_flattened_data())
    # A single forward tilt is baked into the sprint master, never changed per frame.
    head=threshold(head.rotate(-14,resample=Image.Resampling.BICUBIC,expand=True))
    head=head.crop(head.getbbox())
    x=127-head.width;y=112-head.height
    body=Image.new('L',(W,H));body.paste(head,(x,y))
    core=polygon([(73,101),(85,113),(53,136),(33,126),(34,118)])
    body=ImageChops.lighter(body,core)
    if name=='Jack':
        scarf=polygon([(70,100),(79,106),(71,116),(61,112),(40,104),(27,105),(33,99),(27,94),(44,96),(58,102)])
        body=ImageChops.lighter(body,scarf)
        pouch=polygon([(52,122),(59,124),(62,132),(58,138),(50,137),(46,132),(48,126)])
        body=ImageChops.lighter(body,pouch)
    groups=components(body)
    assert all(len(g)<=2 for g in groups[1:]),(name,'Core must be connected to head',[len(g) for g in groups])
    for group in groups[1:]:
        for p in group:body.putpixel(p,0)
    body.save(root/'Review'/f'{name}_SprintV3_Master.png')
    return body,{'headSize':list(head.size),'headBlackPixelAreaBeforeRotation':area,'headBlackPixelAreaAfterRotation':sum(v>0 for v in head.get_flattened_data()),'headPosition':[x,y],'bakedForwardHeadTiltDegrees':14,'coreForwardLeanFromVerticalDegrees':55}

# Angles are measured from vertical down, positive toward screen right.
# Contact -> support -> long rear drive -> heel recovery -> high front knee -> reach.
THIGH=[35,15,-10,-35,-65,-80,-35,25,70,95,75,55]
SHIN =[15,-10,-30,-30,-55,-145,-165,-135,-75,-25,10,25]
STANCE={0,1,2,3}
def limb_points(phase,leg,bob):
    hip=(47+leg*5,126+leg*2+bob)
    a=math.radians(THIGH[phase]);b=math.radians(SHIN[phase])
    knee=(hip[0]+23*math.sin(a),hip[1]+23*math.cos(a))
    ankle=(knee[0]+24*math.sin(b),knee[1]+24*math.cos(b))
    if phase in STANCE:
        # Plant the support foot on one ground plane, rather than letting the
        # sprite's leg lengthening masquerade as another body bounce.
        ground=167
        dy=ground-hip[1]
        max_dx=math.sqrt((23+24-.2)**2-dy**2)
        dx=max(-max_dx,min(max_dx,ankle[0]-hip[0]))
        ankle=(hip[0]+dx,ground)
        distance=math.hypot(dx,dy)
        along=(23**2-24**2+distance**2)/(2*distance)
        side=math.sqrt(max(0,23**2-along**2))
        candidates=[(hip[0]+dx*along/distance+sign*dy*side/distance,
                     hip[1]+dy*along/distance-sign*dx*side/distance) for sign in [-1,1]]
        knee=min(candidates,key=lambda p:math.dist(p,knee))
    # Flat contact feet, pointed toe at push-off/recovery, ready to reach forward.
    foot_angle=[0,0,0,0,.65,1.1,.7,.4,.2,0,0,0][phase]
    toe=(ankle[0]+7*math.cos(foot_angle),ankle[1]+7*math.sin(foot_angle))
    return [hip,knee,ankle,toe]
def limb_mask(points):
    im=Image.new('L',(W*SS,H*SS));d=ImageDraw.Draw(im)
    pts=[(round(x*SS),round(y*SS)) for x,y in points]
    d.line(pts[:3],fill=255,width=6*SS,joint='curve')
    for x,y in pts[:3]:d.ellipse((x-3*SS,y-3*SS,x+3*SS,y+3*SS),fill=255)
    d.line(pts[2:],fill=255,width=5*SS)
    x,y=pts[3];d.ellipse((x-2.5*SS,y-2.5*SS,x+2.5*SS,y+2.5*SS),fill=255)
    return threshold(im.resize((W,H),Image.Resampling.BOX))
def hand_disk(radius=6):
    im=Image.new('L',(13*SS,13*SS));d=ImageDraw.Draw(im)
    d.ellipse((.5*SS,.5*SS,12.5*SS,12.5*SS),fill=255)
    return threshold(im.resize((13,13),Image.Resampling.BOX))
def recolor(mask):
    im=Image.new('RGB',(W,H),MAGENTA);im.paste((0,0,0),(0,0,W,H),mask);return im
def gif_frame(im,scale=3):
    im=im.copy();im.putdata([(228,231,237) if rgb==MAGENTA else rgb for rgb in im.get_flattened_data()])
    return im.resize((im.width*scale,im.height*scale),Image.Resampling.NEAREST)
all_frames={};reports={}
for name in ['Pack','Jack']:
    core,master_info=master(name)
    core_hash=hashlib.sha256(core.tobytes()).hexdigest()
    frames=[];metadata=[]
    for i in range(12):
        # Low, fast forward drive with almost no pogo motion.
        bob=[0,1,1,0,-1,-2,0,1,1,0,-1,-2][i]
        pose=shift(core,0,bob)
        legs=[]
        for k in [0,1]:
            phase=(i+6*k)%12
            points=limb_points(phase,k,bob)
            assert all(3<=x<W-3 and 3<=y<H-3 for x,y in points),(name,i,k,points)
            pose=ImageChops.lighter(pose,limb_mask(points))
            legs.append({'phase':phase,'joints':points,'contactPhase':phase in STANCE})
        # Large opposing hand pumps, no arms. Paths stay outside the forward core.
        hands=[]
        for k in [0,1]:
            s=math.sin(2*math.pi*i/12+k*math.pi)
            if k==0 and name=='Pack':cx=22+round(9*s);cy=103+round(3*s)+bob
            elif k==0:cx=14+round(5*s);cy=94+round(3*s)+bob
            else:cx=107+round(7*s);cy=133-round(3*s)+bob
            hm=Image.new('L',(W,H));hm.paste(hand_disk(),(cx-6,cy-6))
            assert ImageChops.multiply(pose.filter(ImageFilter.MaxFilter(3)),hm).getbbox() is None,(name,i,k,'Hand too close')
            pose=ImageChops.lighter(pose,hm)
            hands.append([cx,cy])
        assert len(components(pose))==3,(name,i,'Disconnected parts or touching hand',len(components(pose)))
        box=pose.getbbox();assert box[0]>=3 and box[1]>=3 and box[2]<=W-3 and box[3]<=H-3,(name,i,box)
        frames.append(recolor(pose))
        metadata.append({'index':i,'sourceRect':[i*W,0,W,H],'bodyTemplateHash':core_hash,'bodyTranslation':[0,bob],
            'hands':hands,'legs':legs,'bounds':list(box),'bothLegsInFlight':all(not l['contactPhase'] for l in legs)})
    assert len({hashlib.sha256(f.tobytes()).hexdigest() for f in frames})==12
    ground_rows=[f['bounds'][3]-1 for f in metadata]
    assert len({ground_rows[i] for i in [0,1,2,3,6,7,8,9]})==1,ground_rows
    assert all(ground_rows[i]<ground_rows[0] for i in [4,5,10,11]),ground_rows
    deltas=[sum(a!=b for a,b in zip(frames[i].get_flattened_data(),frames[(i+1)%12].get_flattened_data())) for i in range(12)]
    assert deltas[-1]<=max(deltas[:-1])*1.4,('Loop seam',deltas)
    strip=Image.new('RGB',(1584,186),MAGENTA)
    for i,f in enumerate(frames):strip.paste(f,(i*W,0))
    stem=f'{name}_Sprint12_132x186'
    strip.save(out/f'{stem}.bmp');strip.save(out/f'{stem}.png')
    check=Image.open(out/f'{stem}.bmp')
    assert check.size==(1584,186) and set(check.get_flattened_data())=={MAGENTA,(0,0,0)}
    assert struct.unpack_from('<H',(out/f'{stem}.bmp').read_bytes(),28)[0]==24
    for i,f in enumerate(frames):assert ImageChops.difference(f,check.crop((i*W,0,(i+1)*W,H))).getbbox() is None
    # Sprint pace: 12 animation frames in 0.4s, 30fps average.
    previews=[gif_frame(f).convert('P',palette=Image.Palette.ADAPTIVE,colors=2) for f in frames]
    previews[0].save(out/f'{name}_Sprint12_Preview.gif',save_all=True,append_images=previews[1:],duration=[30,30,40]*4,loop=0,disposal=2,optimize=False)
    contact=Image.new('RGB',(840,416),(43,45,51));d=ImageDraw.Draw(contact)
    for i,f in enumerate(frames):
        x=i%6*140+4;y=i//6*208
        contact.paste(f,(x,y));d.text((x,y+189),str(i).zfill(2),fill='white')
    contact.save(root/'Review'/f'{name}_SprintV3_Contact.png')
    report={'frameSize':[W,H],'frameCount':12,'sheetSize':[1584,186],'columns':12,'rows':1,'fps':30,'cycleMs':400,
        'design':'new forward sprint core / long rear push-off / high knee recovery / large floating hand pumps',
        'master':master_info,'bodyHash':core_hash,'fixedBodyScale':[1,1],'bodyAngleNeverChangesBetweenFrames':True,
        'thighLength':23,'shinLength':24,'foregroundRGB':[0,0,0],'backgroundRGB':list(MAGENTA),
        'framePixelDeltasIncludingLoop':deltas,'frames':metadata}
    (out/f'{name}_Sprint12.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    reports[name]={k:v for k,v in report.items() if k!='frames'}
    all_frames[name]=frames

previews=[]
for i in range(12):
    p=Image.new('RGB',(264,186),(228,231,237))
    for k,name in enumerate(['Pack','Jack']):p.paste(gif_frame(all_frames[name][i],1),(k*W,0))
    previews.append(p.resize((528,372),Image.Resampling.NEAREST).convert('P',palette=Image.Palette.ADAPTIVE,colors=2))
previews[0].save(out/'Pack_Jack_Sprint12_Preview.gif',save_all=True,append_images=previews[1:],duration=[30,30,40]*4,loop=0,disposal=2,optimize=False)
for file in out.glob('*.gif'):
    with Image.open(file) as im:
        assert im.n_frames==12
        elapsed=0
        for i in range(12):im.seek(i);elapsed+=im.info['duration']
        assert elapsed==400
(out/'Validation.json').write_text(json.dumps(reports,indent=2),encoding='utf-8')
(out/'README.txt').write_text('''Pack & Jack — Sprint V3

이전 걷기/바운스 포즈를 위아래로 움직인 버전이 아닙니다.
전방으로 약 55도 기울인 새 몸통, 한 번만 앞으로 기울여 배치한 머리,
길게 차는 뒷다리와 높게 들어올리는 앞무릎, 큰 손 펌핑으로 새로 구성했습니다.
팩의 머리는 승인한 15% 축소본을 사용합니다. 프레임별 추가 크기 변화는 없습니다.
동일한 몸통/머리 템플릿을 12프레임에 재사용하며 팔다리만 관절 동작으로 움직입니다.
상하 이동은 -2~+1픽셀로 제한해 과장된 통통 뛰기를 없앴습니다.
떠 있는 손 두 개이며 팔은 없습니다.

132x186 픽셀 / 12프레임 / 가로 12칸 x 세로 1칸
시트 1584x186 / 여백 0 / 간격 0
프레임 i: x=i*132, y=0, width=132, height=186
권장 재생 30fps / 1주기 400ms / 반복
24비트 BMP / 검정 RGB(0,0,0) / 배경 정확히 RGB(255,0,255)
PNG도 동일한 두 색입니다. GIF는 확인용 회색 배경입니다.
머리/몸통 형태 고정, 두 손 분리, 프레임 잘림 없음, 12개 고유 프레임,
BMP 색상/형식 및 GIF 프레임 수와 반복 타이밍을 검사했습니다.
원본과 이전 결과는 덮어쓰지 않았습니다.
''',encoding='utf-8')
archive=root/'Pack_Jack_Sprint12_132x186.zip'
with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED) as z:
    for f in out.iterdir():
        if f.is_file():z.write(f,arcname=f.name)
print(json.dumps({'reports':reports,'zip':str(archive)},indent=2))
