#include "pch.h"

#pragma push_macro("new")
#undef new
#include <tileson.hpp>
#pragma pop_macro("new")

#include "TileMapData.h"
#include <utility>


//Tileson파일의 데이터를 게임용 데이터로 변환 시켜주는 역할 함수.
bool TileMapData::Load(const fs::path& filePath)
{
	tson::Tileson parser; //파일을 해석해줄 Tileson 객체 생성.
	auto map = parser.parse(filePath); //parse로 제이슨 파일을 tson::Map으로 해석시킨다.

	if (map == nullptr || map->getStatus() != tson::ParseStatus::OK) // map 객체가 비어있나?, 해석이 잘되었는가?
	{
		if (map)
			::OutputDebugStringA(map->getStatusMessage().c_str());

		return false;
	}

	//우선 현재 튜토리얼 맵 지원 형식으로
	if (map->isInfinite() || map->getOrientation() != "orthogonal" ||
		map->getTilesets().size() != 1) //리소스 매니저에 맞추기 위해 맵이 고정맵인가?, 일반 사각 격자 모양인가?, 타일셋이 하나만 존재하는가? 를 검사. 
		return false;

	auto mapSize = map->getSize(); //맵의 실제 크기 (가로,세로 칸 수)
	auto tileSize = map->getTileSize(); //타일 하나당 크기

	if (mapSize.x <= 0 || mapSize.y <= 0 ||
		tileSize.x <= 0 || tileSize.y <= 0)
		return false;

	auto& tileSet = map->getTilesets().front(); //타일 셋들 중에 첫번째를 가져온다 (어차피 이 겜에서는 맵 당 타일셋 한개일꺼라)

	int firstGid = tileSet.getFirstgid(); // 이 타일셋의 첫 타일이 맵에서 사용하는 GID. 현재는 1
	int tileCount = tileSet.getTileCount(); //타일셋에 들어있는 타일 개수

	//실패했을 때 기준 데이터를 유지하기 위한 임시 저장소.
	constexpr int tileLayerLength = static_cast<int>(TileLayer::END);

	std::vector<TileCell> loadedLayers[tileLayerLength];

	size_t cellCount = static_cast<size_t>(mapSize.x) * mapSize.y; //한 레이어의 칸수를 구한다.

	for (auto& layer : loadedLayers)
		layer.resize(cellCount); //감지된 사이즈만큼 해당 레이어의 칸수를 리사이즈 시켜준다.

	const char* layerNames[] = {
		"Background",
		"Floor",
		"Obstacle"
	}; //tiled에 저장된 레이어이름을 이 게임 이넘 레이어값으로 변환하기 위함.

	for (int index = 0; index < tileLayerLength; ++index)
	{
		tson::Layer* layer = map->getLayer(layerNames[index]); //이 layer객체는 tileson map객체 안에 실제 레이어를 가리키는 포인터

		// 현재 맵에는 background가 없으므로 빈 상태로 해두기.
		if (layer == nullptr)
		{
			if (index == static_cast<int>(TileLayer::Background))
				continue;

			return false;
		}

		if (layer->getType() != tson::LayerType::TileLayer)
			return false;

		auto layerSize = layer->getSize();

		if (layerSize.x != mapSize.x || layerSize.y != mapSize.y)
			return false;

		const auto& gids = layer->getData();

		if (gids.size() != cellCount)
			return false;

		for (size_t i = 0; i < gids.size(); ++i) //모든 칸을
		{
			auto gid = gids[i];

			//tiled에서 0은 빈칸이라고 하네용.
			if (gid == 0)
				continue;

			// Tiled는 0이 빈칸이므로, 현재 1부터 시작하는 번호를 내부 0번 기준으로 변환.
			auto localIdAuto = static_cast<std::int64_t>(gid) - firstGid; //이렇게 빼는 이유는 gid1이고 firstGid가 1이면 그걸 빼서 첫번째 gid가 0이 되도록 1씩 당기는겨
			//gid는 부호없는 32비트 정수라서 언더플로우를 방지하기 위해 int64_t로 캐스트

			if (localIdAuto < 0 || localIdAuto >= tileCount)
				return false;

			int localId = static_cast<int>(localIdAuto);
			loadedLayers[index][i].tileId = localId;// index는 레이어, i는 배치 칸. 이 칸이 사용할 타일 그림 번호를 저장.

			//충돌 정보 연결하기.
			TileCell& cell = loadedLayers[index][i];

			cell.tileId = localId;

			tson::Tile* tile = tileSet.getTile(localId + 1);

			if (tile == nullptr)
				return false;

			cell.hasCollision = false; //혹시나 속성이 아예 없으면 걍 false처리

			tson::Property* collidable = tile->getProp("Collidable");

			if (collidable != nullptr)
			{
				if (collidable->getType() != tson::Type::Boolean)
					return false;

				cell.hasCollision = collidable->getValue<bool>();
			}
		}
	}

	//모두 정상적으로 읽는데 성공했으면 실제 데이터를 교체해준다.

	m_columns = mapSize.x;
	m_rows = mapSize.y;
	m_tileWidth = tileSize.x;
	m_tileHeight = tileSize.y;

	for (int index = 0; index < tileLayerLength; ++index)
	{
		m_layers[index] = std::move(loadedLayers[index]); //검사와 변환이 전부 끝났으니 실제 타일레이어로 옮긴다.
	}

	int collisionCellCount = 0;

	for (const auto& layer : m_layers)
	{
		for (const TileCell& cell : layer)
		{
			if (cell.hasCollision)
				++collisionCellCount;
		}
	}

	cout << "Collision cells: " << collisionCellCount << endl;

	return true;
}