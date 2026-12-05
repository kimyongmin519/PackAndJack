from pathlib import Path
import sys,json,zipfile,hashlib,struct
sys.path.insert(0,r'C:/Users/User/AppData/Local/Temp/packandjack-animation-tools')
from PIL import Image,ImageDraw,ImageChops
root=Path(__file__).parent
out=root/'Delivery'
frames=[]
strips={name:Image.open(out/f'{name}_Run12_132x186.bmp').convert('RGB') for name in ['Pack','Jack']}
for i in range(12):
    preview=Image.new('RGB',(264,186),(228,231,237))
    for k,(name,sheet) in enumerate(strips.items()):
        frame=sheet.crop((i*132,0,(i+1)*132,186))
        frame.putdata([(228,231,237) if rgb==(255,0,255) else rgb for rgb in frame.get_flattened_data()])
        preview.paste(frame,(k*132,0))
    frames.append(preview.resize((528,372),Image.Resampling.NEAREST).convert('P',palette=Image.Palette.ADAPTIVE,colors=2))
frames[0].save(out/'Pack_Jack_Run12_Preview.gif',save_all=True,append_images=frames[1:],duration=[40,40,40,40,40,50]*2,loop=0,disposal=2,optimize=False)
checks={}
for name,sheet in strips.items():
    assert sheet.size==(1584,186)
    assert set(sheet.get_flattened_data())=={(0,0,0),(255,0,255)}
    assert len({hashlib.sha256(sheet.crop((i*132,0,(i+1)*132,186)).tobytes()).hexdigest() for i in range(12)})==12
    assert struct.unpack_from('<H',(out/f'{name}_Run12_132x186.bmp').read_bytes(),28)[0]==24
    preview=Image.open(out/f'{name}_Run12_Preview.gif')
    assert preview.n_frames==12
    durations=[]
    for i in range(12):preview.seek(i);durations.append(preview.info['duration'])
    assert sum(durations)==500
    info=json.loads((out/f'{name}_Run12.json').read_text())
    assert len({f['bodyTemplateHash'] for f in info['frames']})==1
    assert {tuple(f['bodyTranslation']) for f in info['frames']}=={(0,0),(0,-1),(0,-2)}
    checks[name]={'sheet':[1584,186],'frame':[132,186],'frames':12,'uniqueFrames':12,'bmpBitsPerPixel':24,'colors':[[0,0,0],[255,0,255]],'bodyTemplateInvariant':True,'gifCycleMs':500,'passed':True}
(out/'Validation.json').write_text(json.dumps(checks,indent=2),encoding='utf-8')
(out/'README.txt').write_text('''Pack & Jack — 12-frame rightward run

각 프레임: 132 x 186 px
시트: 1584 x 186 px, 가로 12칸 x 세로 1칸
프레임 순서: 왼쪽에서 오른쪽, 인덱스 0~11
Spacing / Margin: 모두 0
BMP: 실제 24비트, 압축 없음
캐릭터: RGB(0,0,0)
배경: 모든 배경 픽셀 RGB(255,0,255)
권장 재생: 24fps, 한 주기 0.5초, 반복
프레임 i의 영역: x=i*132, y=0, width=132, height=186

원본 528x746 BMP를 먼저 132x186으로 줄여 고정 원본으로 사용했습니다.
머리/몸통은 캐릭터별 한 장을 재사용하며 프레임별 확대/축소/회전/형태 변형을 하지 않습니다.
몸통은 발걸음에 따라 정해진 y 위치 0, -1, -2 픽셀로만 움직입니다.
같은 손 두 개를 이동시켰고, 팔은 없습니다. 손과 몸 사이의 틈을 검사했습니다.
다리는 일정한 상하 다리 길이를 사용하는 관절 궤도로 조립했습니다.
12프레임 모두 다르며, 마지막 프레임을 첫 프레임과 중복하지 않았습니다.
기존 게임 코드와 원본 BMP 파일은 변경하지 않았습니다.

영상 분석과 적용
참고 영상: 제공된 1.65초 / 60fps / 1920x1080 클립 (99개 프레임 확인).
관찰한 특징: 진행 방향으로 몸을 유지하면서 다리가 넓게 벌어지는 공중 동작,
다리가 몸 아래로 모이는 동작, 접지와 작은 상하 바운스가 반복됩니다.
그 리듬을 참고해 팩과 잭의 두 발 교대 달리기로 재구성했습니다.
원본 달걀의 과장된 몸 기울기/모양 변화는 요청하신 형태 일관성을 위해 사용하지 않았습니다.
24fps는 제작한 시트의 권장 재생값이며 참고 영상 원본의 프레임레이트와 다릅니다.

GIF는 확인용으로 배경을 밝은 회색으로 표시합니다.
게임에 사용할 BMP/PNG 시트의 배경은 정확한 마젠타입니다.
GIF의 시간 단위 제약 때문에 40/50ms를 섞어 한 주기 합계 500ms로 맞췄습니다.
PNG도 BMP와 동일한 2색 픽셀의 시트입니다.
JSON에는 프레임 영역과 몸통/손/다리의 좌표가 들어 있습니다.
''',encoding='utf-8')
archive=root/'Pack_Jack_Run12_132x186.zip'
with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED) as z:
    for file in out.iterdir():
        if file.is_file():z.write(file,arcname=file.name)
print(json.dumps({'checks':checks,'zip':str(archive),'zipBytes':archive.stat().st_size},indent=2))
