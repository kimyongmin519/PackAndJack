#pragma once
#include <vector>

class TileMapData;
class GridPathFinder
{
public:
	bool Build(const TileMapData& map);
	bool IsWalkable(int column, int row) const;

private:
	int m_columns = 0;
	int m_rows = 0;

	int m_tileWidth = 0;
	int m_tileHeight = 0;

	std::vector<bool> m_walkables;
};

