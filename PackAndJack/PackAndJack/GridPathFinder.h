#pragma once
#include "Vec2.h"
#include <vector>
#include <limits>

class TileMapData;
class GridPathFinder
{
public:
	bool Build(const TileMapData& map);
	bool IsWalkable(int column, int row) const;
	bool WorldToCell(Vec2 worldPos, int& refColumn, int& refRow) const;
	Vec2 CellToWorld(int column, int row) const; //저 격자에 중심 반환
	bool FindPath(Vec2 startWorld, Vec2 goalWorld, std::vector<Vec2>& outPath) const;
private:
	int m_columns = 0;
	int m_rows = 0;

	int m_tileWidth = 0;
	int m_tileHeight = 0;

	std::vector<bool> m_walkables;
private:
	//예상치 구하는 용도
	int CalculateHeuristic(int column, int row, int goalColumn, int goalRow) const;
	
private:
	struct PathNode
	{
		int gCost = std::numeric_limits<int>::max(); //비용을 모르니 일단 최댓값
		int parentIndex = -1;
		bool closed = false;
	};
};

