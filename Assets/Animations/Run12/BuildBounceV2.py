"""Bounce revision: same rig geometry; Pack head scaled once to 85%.
Load only shared function definitions, so the previous release is never rebuilt.
"""
from pathlib import Path
import sys,ast,math,json,hashlib,struct,zipfile
sys.path.insert(0,r'C:/Users/User/AppData/Local/Temp/packandjack-animation-tools')
from PIL import Image,ImageDraw,ImageChops,ImageFilter
root=Path(__file__).parent
out=root/'Delivery_BounceV2'
out.mkdir(exist_ok=True)
tree=ast.parse((root/'BuildMotion.py').read_text(encoding='utf-8'))
shared=[node for node in tree.body if isinstance(node,(ast.Import,ast.ImportFrom,ast.FunctionDef))]
for node in shared:
    if isinstance(node,ast.FunctionDef) and node.name=='template':
        # Do not overwrite the previous release's body template review images.
        node.body=[statement for statement in node.body if not (
            isinstance(statement,ast.Expr) and isinstance(statement.value,ast.Call)
            and isinstance(statement.value.func,ast.Attribute)
            and statement.value.func.attr=='save')]
rig={'root':root,'__file__':__file__,'W':132,'H':186,'N':12,'SS':4,'MAGENTA':(255,0,255)}
exec(compile(ast.Module(body=shared,type_ignores=[]),'<shared-run-rig>','exec'),rig)
W,H,N=132,186,12
MAGENTA=(255,0,255)
reports={}
character_frames={}
for name in ['Pack','Jack']:
    body,hands,hips,centers=rig['template'](name)
    head_info=None
    if name=='Pack':
        # Extract the head and resize once, keeping the neck anchor fixed.
        neck_y=110;anchor_x=65
        head=Image.new('L',(W,H));head.paste(body.crop((0,0,W,neck_y)),(0,0))
        bounds=head.getbbox();crop=head.crop(bounds)
        smaller=crop.resize((round(crop.width*.85),round(crop.height*.85)),Image.Resampling.NEAREST)
        torso=Image.new('L',(W,H));torso.paste(body.crop((0,neck_y,W,H)),(0,neck_y))
        left=round(anchor_x+(bounds[0]-anchor_x)*.85)
        top=neck_y-smaller.height
        torso.paste(smaller,(left,top))
        assert len(rig['components'](torso))==1,'Head/neck must stay connected'
        body=torso
        centers[1]=(96,120)
        head_info={'originalSize':list(crop.size),'revisedSize':list(smaller.size),'requestedScale':.85,'neckAnchor':[anchor_x,neck_y]}
    body.save(root/'Review'/f'{name}_BounceV2_BodyTemplate.png')
    template_hash=hashlib.sha256(body.tobytes()).hexdigest()
    frames=[];metadata=[];floor_rows=[]
    for i in range(N):
        phase=i/N
        # The whole pose rises, including both feet. This creates real airborne
        # intervals instead of keeping one foot planted while only the torso bobs.
        lift=round(8*math.sin(2*math.pi*phase)**2)
        bob=-lift
        main=rig['shift'](body,0,bob)
        leg_meta=[]
        for k,hip in enumerate(hips):
            points,_=rig['legpoints'](hip,phase+k*.5,0)
            points=[(x,y+bob) for x,y in points]
            main=ImageChops.lighter(main,rig['legmask'](points))
            leg_meta.append({'joints':points,'airborne':lift>0})
        hand_meta=[]
        for k,(hand,(base_x,base_y)) in enumerate(zip(hands,centers)):
            swing=math.sin(2*math.pi*phase+k*math.pi)
            cx=base_x+round(4*swing);cy=base_y+bob+round(2*swing)
            handframe=Image.new('L',(W,H))
            handframe.paste(hand,(round(cx-hand.width/2),round(cy-hand.height/2)))
            assert ImageChops.multiply(main.filter(ImageFilter.MaxFilter(3)),handframe).getbbox() is None,(name,i,'Hand touches body')
            main=ImageChops.lighter(main,handframe)
            hand_meta.append({'center':[cx,cy],'size':list(hand.size)})
        assert len(rig['components'](main))==3,(name,i,'Expected body + two hands')
        bbox=main.getbbox();assert bbox[0]>=3 and bbox[1]>=3 and bbox[2]<=W-3 and bbox[3]<=H-3
        floor_rows.append(bbox[3]-1)
        frame=rig['recolor'](main)
        frames.append(frame)
        metadata.append({'index':i,'sourceRect':[i*W,0,W,H],'bodyTranslation':[0,bob],
            'bodyTemplateHash':template_hash,'airborne':lift>0,'jumpLiftPixels':lift,
            'hands':hand_meta,'legs':leg_meta,'bounds':list(bbox)})
    assert len({hashlib.sha256(f.tobytes()).hexdigest() for f in frames})==12
    deltas=[sum(a!=b for a,b in zip(frames[i].get_flattened_data(),frames[(i+1)%12].get_flattened_data())) for i in range(12)]
    assert deltas[-1]<=max(deltas[:-1])*1.3,('Loop discontinuity',deltas)
    # At the two jump peaks both feet must actually clear the ground by 8 pixels.
    assert floor_rows[0]==floor_rows[6],floor_rows
    for i in [3,9]:assert floor_rows[0]-floor_rows[i]>=8,(name,i,floor_rows)
    sheet=Image.new('RGB',(1584,186),MAGENTA)
    for i,frame in enumerate(frames):sheet.paste(frame,(i*W,0))
    stem=f'{name}_Run12_BounceV2_132x186'
    bmp=out/f'{stem}.bmp';sheet.save(bmp);sheet.save(out/f'{stem}.png')
    check=Image.open(bmp)
    assert check.size==(1584,186)
    assert set(check.get_flattened_data())=={(0,0,0),MAGENTA}
    assert struct.unpack_from('<H',bmp.read_bytes(),28)[0]==24
    for i,frame in enumerate(frames):assert ImageChops.difference(frame,check.crop((i*W,0,(i+1)*W,H))).getbbox() is None
    rig['preview_gif'](frames,out/f'{name}_BounceV2_Preview.gif')
    contact=Image.new('RGB',(840,416),(43,45,51));draw=ImageDraw.Draw(contact)
    for i,frame in enumerate(frames):
        x=i%6*140+4;y=i//6*208
        contact.paste(frame,(x,y));draw.text((x,y+189),f'{i:02d} lift={metadata[i]["jumpLiftPixels"]}',fill='white')
    contact.save(root/'Review'/f'{name}_BounceV2_Contact.png')
    report={'frameSize':[132,186],'sheetSize':[1584,186],'frameCount':12,'columns':12,'rows':1,
        'fps':24,'cycleDurationSeconds':.5,'jumpHeightPixels':8,'bodyScaleAcrossFrames':[1,1],
        'bodyRotationAcrossFrames':0,'headRevision':head_info,'feetBottomRows':floor_rows,
        'framePixelDeltasIncludingLoop':deltas,'backgroundRGB':list(MAGENTA),'foregroundRGB':[0,0,0],
        'bodyTemplateHash':template_hash,'frames':metadata}
    (out/f'{name}_BounceV2.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    reports[name]={k:v for k,v in report.items() if k!='frames'}
    character_frames[name]=frames

previews=[]
for i in range(12):
    image=Image.new('RGB',(264,186),(228,231,237))
    for k,name in enumerate(['Pack','Jack']):
        f=character_frames[name][i].copy()
        f.putdata([(228,231,237) if rgb==MAGENTA else rgb for rgb in f.get_flattened_data()])
        image.paste(f,(k*132,0))
    previews.append(image.resize((528,372),Image.Resampling.NEAREST).convert('P',palette=Image.Palette.ADAPTIVE,colors=2))
gif=out/'Pack_Jack_BounceV2_Preview.gif'
previews[0].save(gif,save_all=True,append_images=previews[1:],duration=[40,40,40,40,40,50]*2,loop=0,disposal=2,optimize=False)
for filename in out.glob('*.gif'):
    with Image.open(filename) as check:
        assert check.n_frames==12
        duration=0
        for i in range(12):check.seek(i);duration+=check.info['duration']
        assert duration==500
(out/'README.txt').write_text('''Pack & Jack — Bounce V2

팩 머리: 머리카락을 포함한 머리 영역을 가로/세로 약 85%로 한 번만 축소.
픽셀 반올림 때문에 실제 비율은 JSON의 원본/수정 크기를 참고하세요.
이후 모든 프레임에서 같은 몸통/머리 템플릿을 재사용합니다.
잭의 머리와 몸통 비율은 기존과 동일합니다.

두 캐릭터 모두 실제 발 위치까지 최대 8픽셀 상승합니다.
각 반 주기: 착지(0) → 상승(2,6) → 정점(8) → 하강(6,2) → 다음 착지.
12프레임 중 10프레임은 양발이 기준 지면에서 떨어지는 구간입니다.
몸통을 프레임마다 확대/축소하거나 회전하지 않습니다. 떠 있는 손 2개를 유지합니다.

각 프레임: 132x186 / 한 시트: 1584x186 / 12열 x 1행
왼쪽부터 프레임 0~11 / 간격 0 / 여백 0
권장 재생: 24fps (1주기 0.5초 반복)
실제 24비트 BMP / 검정 RGB(0,0,0) / 배경 RGB(255,0,255)
모든 픽셀이 두 색 중 하나인지 저장 후 검사했습니다.
마지막 프레임과 첫 프레임을 중복하지 않습니다.
PNG는 BMP와 동일한 픽셀을 가지며 GIF만 확인용 회색 배경을 사용합니다.
이전 버전과 원본 이미지는 변경하지 않았습니다.
''',encoding='utf-8')
(out/'Validation.json').write_text(json.dumps(reports,indent=2),encoding='utf-8')
zip_path=root/'Pack_Jack_Run12_BounceV2_132x186.zip'
with zipfile.ZipFile(zip_path,'w',compression=zipfile.ZIP_DEFLATED) as z:
    for file in out.iterdir():
        if file.is_file():z.write(file,arcname=file.name)
print(json.dumps({'results':reports,'zip':str(zip_path)},indent=2))
