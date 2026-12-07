#pragma once
#include "Object.h"
#include "TileMapData.h"

class Camera;
class Texture;
class Scene;
class GameMap : public Object
{
public:
    GameMap();
    ~GameMap();

    bool Load(const fs::path& filePath);

    void SetCamera(const Camera* camera)
    {
        m_camera = camera;
    }

    void Render(HDC hdc) override;

    int CreateColliders(Scene& scene);
    bool BlockSight(Vec2 worldPosition);

    Vec2 CastSightRay(Vec2 origin, Vec2 direction,float maxDistance);
    const TileMapData& GetTileMapData() const
    {
        return m_tileMapdata;
    }
private:
    //맵 캐시 부분
    bool BuildRenderCache();
    void ReleaseRenderCache();

    HDC m_hRenderCacheDC = nullptr;
    HBITMAP m_hRenderCacheBitmap = nullptr;
    HBITMAP m_hOldRenderCacheBitmap = nullptr;
    int m_cacheWidth = 0;
    int m_cacheHeight = 0;

    //일반 필드들
    Texture* m_texture = nullptr;
    const Camera* m_camera = nullptr;

    TileMapData m_tileMapdata;
};