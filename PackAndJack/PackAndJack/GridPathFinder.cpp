#include "pch.h"
#include "GridPathFinder.h"

bool GridPathFinder::Build(const TileMapData& map)
{
	return false;
}

bool GridPathFinder::IsWalkable(int row, int column) const
{
	if (column < 0 || column >= m_columns ||
		row < 0 || row >= m_rows)
		return false;

	const int index = row * m_columns + column;

	return m_walkables[index];
}
