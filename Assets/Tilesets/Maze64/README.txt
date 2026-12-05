Pack and Jack — Maze64

규격
- 각 타일 64x64 px, 시트 384x192 px, 6열 x 3행, 총 18개.
- 간격(Spacing) 0, 여백(Margin) 0. 시트에는 격자선이나 번호가 없습니다.
- 회색 벽 #9D9FA4 / 검은 외곽선 #0F1012 (5px) / 어두운 바닥 #414348.
- 모든 타일은 불투명합니다. 바닥을 포함하는 1레이어용 타일셋입니다.

Tiled에서 사용
1. ZIP을 한 폴더에 풀어 PNG, TSX, TMX의 상대 경로를 유지하세요.
2. 바로 조립 예시를 보려면 Maze64_Example.tmx를 여세요.
3. 새 맵은 Orthogonal, Tile size 64x64로 만드세요.
4. 외부 타일셋 추가에서 Maze64.tsx를 선택하세요.
5. 벽은 수동 스탬프로 찍거나 Terrain Sets의 Wall connections를 선택하고
   지형 브러시로 연결하세요. 바닥은 ID 0으로 칠하세요.
6. PNG만 새 타일셋으로 불러올 때는 Tile width/height 64, Spacing/Margin 0.

타일 번호 (0부터 시작, 왼쪽에서 오른쪽 / 위에서 아래)
0: 기본 바닥. 17: 중앙에 미세한 선이 있는 바닥 변형.
1~16: 연결 비트마스크 + 1.
상 N=1, 우 E=2, 하 S=4, 좌 W=8.
1: 독립 기둥, 6: 상하 직선(N+S), 11: 좌우 직선(E+W), 16: 십자.
모서리, 끝부분, T자 등 네 방향 연결의 모든 조합을 포함합니다.
TileIndex.json과 TileGuide.png에서 각 타일의 배치를 확인할 수 있습니다.

일관성과 재사용
BuildTileset.cjs가 공통 중심 도형과 같은 너비의 연결 팔을 합쳐 16종을 만듭니다.
모서리 둥글기, 벽 너비, 외곽선, 색상이 하나의 정의를 재사용합니다.
Maze64.svg는 같은 도형의 벡터 원본입니다.
node BuildTileset.cjs로 PNG/TSX/예시/검사 결과를 다시 만들 수 있습니다.
자동 검사: 호환되는 모든 타일 쌍의 경계 픽셀 전체 비교 및 예시 통로 연결 검사.
실제 설치된 Tiled의 tmxrasterizer로 예시를 렌더링하여 PNG 조립 결과와 비교했습니다.
벽의 물리 충돌/게임 로더 연결은 포함하지 않습니다.
기존 게임 코드와 리소스는 수정하지 않았습니다.

파일
Maze64.png: Tiled에서 쓰는 시트
Maze64.tsx: 외부 타일셋 및 edge Wang 연결 정보
Maze64_Example.tmx: 타일 재사용 예시 맵 (21x13칸)
Maze64_Example.png: 위 맵 미리보기 (1344x832)
Maze64_TiledRender.png: Tiled에서 실제 렌더링한 결과
TileGuide.png: 번호/연결 방향을 표시한 별도 안내 이미지
Maze64.svg, BuildTileset.cjs: 편집 가능한 공통 도형 원본 및 생성기
TileIndex.json, Validation.json: 인덱스 및 검사 결과

Tiled 형식 기준: https://doc.mapeditor.org/en/stable/reference/tmx-map-format/
