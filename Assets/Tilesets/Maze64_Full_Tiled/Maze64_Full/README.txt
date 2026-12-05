Maze64 Full — 한 칸 두께의 벽

각 타일 64x64 px / 시트 512x384 px / 8열 x 6행 / 총 48개.
타일 여백(Margin) 0 / 간격(Spacing) 0.
바닥 #414348, 벽 #9D9FA4, 외곽선 #0F1012.
벽은 한 칸 전체를 차지합니다. 외곽선 5px는 벽 안쪽에 그립니다.
붙은 벽 사이에는 선이 없고 바닥에 노출된 바깥 테두리만 검게 표시합니다.
같은 형태 정의로 벽 47종을 생성합니다. 새로 그린 무작위 변형이 아닙니다.

사용법
1. ZIP을 '모두 압축 풀기'로 풀어 주세요. ZIP 내부에서 TMX만 바로 열지 마세요.
2. Maze64_Full_Example.tmx를 Tiled에서 열면 새 벽으로 조립한 미로가 나옵니다.
3. 새 맵은 Orthogonal / 타일 64x64로 생성하고 Maze64_Full.tsx를 추가하세요.
4. PNG만 가져오는 경우 Tile size 64x64, Margin 0, Spacing 0을 지정하세요.
5. ID 0은 바닥, ID 47은 내부를 채우는 벽입니다.
6. 벽 가장자리와 모서리는 TileGuide.png를 보고 주변 벽에 맞는 타일을 선택하세요.
   N/E/S/W는 연결되는 방향, NE/SE/SW/NW는 대각선 벽의 유무입니다.
   검은 테두리가 필요한 면에는 이웃 벽이 없는 타일을 사용하세요.

이 버전은 47종 블롭 타일을 수동으로 조합하는 시트입니다.
이전 얇은 벽용 16종 edge terrain 규칙과는 호환되지 않으며 자동 지형 브러시
설정은 넣지 않았습니다. TSX를 불러온 뒤 스탬프로 원하는 타일을 선택해 사용하세요.

파일
Maze64_Full.png: 실제 시트 (번호/격자선 없음)
Maze64_Full.tsx: 외부 타일셋
Maze64_Full_Example.tmx: 새 타일 조립 예시
Maze64_Full_Example.png: 조립 예시 미리보기
Maze64_Full_TiledRender.png: 설치된 Tiled로 실제 렌더한 결과
TileGuide.png: 타일 번호 및 이웃 방향 안내
TileIndex.json: 타일 인덱스
BuildTileset.cjs, ExampleLayout.json: 공통 생성기 및 재사용 배치
Validation.json: 생성/경계/회전 대칭 검사 결과

재생성: Node.js로 node BuildTileset.cjs 실행.
기존 타일셋과 게임 코드는 수정하지 않았습니다.
