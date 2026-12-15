#pragma once
#include "pch.h"
#include <vector>
#include "Defines.h"

enum class TileLayer
{
    Floor,
    Obstacle,
    END
};

struct TileCell
{
    int tileId = -1;        // -1이면 빈칸
    bool hasCollision = false;

    bool flipHorizontal = false; // 좌우 반전
    bool flipVertical = false;   // 상하 반전
};

class TileMapData
{
public:
    TileMapData() = default;

    TileCell* GetCell(TileLayer layer, int column, int row)
    {
        int layerIndex = static_cast<int>(layer);

        if (layerIndex < 0 ||
            layerIndex >= static_cast<int>(TileLayer::END))
            return nullptr; //혹시나 잘 못 넣어서 좆되는거 예외처리.

        if (column < 0 || column >= m_columns ||
            row < 0 || row >= m_rows)
            return nullptr; //범위를 넘어선 것도 예외처리.

        return &m_layers[layerIndex][row * m_columns + column];
    }

    int GetColumns() const { return m_columns; } //맵 전체 행 가져오기.
    int GetRows() const { return m_rows; } //맵 전체 열 가져오기.

    bool Load(const fs::path& filePath);

    int GetTileWidth() const { return m_tileWidth; }
    int GetTileHeight() const { return m_tileHeight; }

    int GetWorldWidth() const
    {
        return m_columns * m_tileWidth;
    }

    int GetWorldHeight() const
    {
        return m_rows * m_tileHeight;
    }

    const TileCell* GetCell(TileLayer layer,int column,int row) const
    {
        int layerIndex = static_cast<int>(layer);

        if (layerIndex < 0 || layerIndex >= static_cast<int>(TileLayer::END))
            return nullptr;

        if (column < 0 || column >= m_columns ||
            row < 0 || row >= m_rows)
            return nullptr;

        return &m_layers[layerIndex][row * m_columns + column];
    }
private:
    int m_columns = 0;
    int m_rows = 0;

    int m_tileWidth = 0;
    int m_tileHeight = 0;

    std::vector<TileCell>
        m_layers[static_cast<int>(TileLayer::END)];
};