#include "pch.h"
#include "GridPathFinder.h"
#include "TileMapData.h"	


bool GridPathFinder::Build(const TileMapData& map)
{
	m_columns = map.GetColumns();
	m_rows = map.GetRows();

	m_tileWidth = map.GetTileWidth();
	m_tileHeight = map.GetTileHeight();

	if (m_columns <= 0 || m_rows <= 0 ||
		m_tileWidth <= 0 || m_tileHeight <= 0)
	{
		m_columns = 0;
		m_rows = 0;
		m_walkables.clear();
		return false;
	}

	//일단 전부다 이동가능하게 세팅
	m_walkables.assign(static_cast<size_t>(m_columns) * m_rows, true);

	for (int row = 0; row < m_rows; ++row)
	{
		for (int column = 0; column < m_columns; ++column)
		{
			const int index = (row * m_columns) + column;

			for (int layerIdx = 0; layerIdx < static_cast<int>(TileLayer::END); ++layerIdx)
			{
				const TileCell* cell =
					map.GetCell(static_cast<TileLayer>(layerIdx), column, row);

				if (cell != nullptr && cell->tileId >= 0 &&
					cell->hasCollision)
				{
					m_walkables[index] = false;
					break;
				}
			}
		}
	}

	return true;
}

bool GridPathFinder::IsWalkable(int column, int row) const
{
	if (column < 0 || column >= m_columns ||
		row < 0 || row >= m_rows)
		return false;

	const int index = row * m_columns + column;

	return m_walkables[index];
}

bool GridPathFinder::WorldToCell(Vec2 worldPos, int& outColumn, int& outRow) const
{
	outColumn = -1;
	outRow = -1;

	if (m_tileWidth <= 0 || m_tileHeight <= 0)
		return false;

	outColumn = static_cast<int>(std::floor(worldPos.x / m_tileWidth));
	outRow = static_cast<int>(std::floor(worldPos.y / m_tileHeight));

	return outColumn >= 0 && outColumn < m_columns &&
		outRow >= 0 && outRow < m_rows;
}

Vec2 GridPathFinder::CellToWorld(int column, int row) const
{
	return {
		(column + 0.5f) * m_tileWidth,
		(row + 0.5f) * m_tileHeight
	};
}

bool GridPathFinder::FindPath(Vec2 startWorld, Vec2 goalWorld, std::vector<Vec2>& outPath) const
{
	outPath.clear();

	int startColumn;
	int startRow;
	int goalColumn;
	int goalRow;

	//여기서 아웃 값을 넣어주기 때문에 IsWalkable보다 더 먼저.
	if (!WorldToCell(startWorld, startColumn, startRow) ||
		!WorldToCell(goalWorld, goalColumn, goalRow))
		return false;

	if (!IsWalkable(startColumn, startRow) ||
		!IsWalkable(goalColumn, goalRow))
		return false;

	const int startIdx = startRow * m_columns + startColumn;
	const int goalIdx = goalRow * m_columns + goalColumn;

	std::vector<PathNode> nodes(m_walkables.size()); //모든 칸을 기록하는 벡터
	std::vector<int> openList; //다음 탐지? 대상만 넣을 벡터

	nodes[startIdx].gCost = 0;
	openList.push_back(startIdx);

	while (!openList.empty())
	{
		int bestPos = 0;
		int bestCost = std::numeric_limits<int>::max();

		for (int i = 0; i < openList.size(); ++i)
		{
			const int idx = openList[i];

			//m_colums를 나눠서 지나온 줄을 다 빼고 나머지만 뽑으면 된다.
			const int column = idx % m_columns;
			const int row = idx / m_columns;

			const int hCost = CalculateHeuristic(column, row, goalColumn, goalRow);
			//출발점에서 지금까지 찾은 이 칸까지의 경로 비용 + 이 칸에서 목적지까지의 예상 경로 비용
			const int totalCost = nodes[idx].gCost + hCost;

			if (totalCost < bestCost)
			{
				bestCost = totalCost;
				bestPos = i;
			}
		}

		const int currentIdx = openList[bestPos];
		openList.erase(openList.begin() + bestPos);
		nodes[currentIdx].closed = true;

		//다음 이웃을 조사하기 전에 이미 목적지에 왔는지 검사
		if (currentIdx == goalIdx)
		{
			int pathIdx = goalIdx;

			while (pathIdx != startIdx)
			{
				const int column = pathIdx % m_columns;
				const int row = pathIdx / m_columns;

				outPath.push_back(CellToWorld(column, row));

				pathIdx = nodes[pathIdx].parentIndex;
			}

			std::reverse(outPath.begin(), outPath.end());
			return true;
		}

		const int currentColumn = currentIdx % m_columns;
		const int currentRow = currentIdx / m_columns;

		constexpr int offsets[][2] = {
			{1,0}, {-1,0}, {0,1}, {0,-1} //오른쪽, 왼쪽, 아래, 위
		}; //Vec2는 정수라서 걍 이렇게
		
		
		for (const auto& offset : offsets)
		{
			const int nextColumn = currentColumn + offset[0];
			const int nextRow = currentRow + offset[1];

			if (!IsWalkable(nextColumn, nextRow))
				continue;

			const int nextIdx = nextRow * m_columns + nextColumn; //저 행,열에서 벡터의 인덱스는 어디?
			PathNode& nextNode = nodes[nextIdx];

			if (nextNode.closed)
				continue;

			//현재 칸에서 이웃칸으로 한칸 더 이동하기 때문에 +1
			const int nextCost = nodes[currentIdx].gCost + 1;

			if (nextCost >= nextNode.gCost)
				continue;

			const bool firstVisit =
				nextNode.gCost == std::numeric_limits<int>::max();

			nextNode.gCost = nextCost;
			nextNode.parentIndex = currentIdx;

			if (firstVisit)
				openList.push_back(nextIdx);
		}
	}

	return false;
}

int GridPathFinder::CalculateHeuristic(int column, int row, int goalColumn, int goalRow) const
{
	return std::abs(goalColumn - column) + std::abs(goalRow - row);
}
