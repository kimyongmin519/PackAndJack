#include "pch.h"
#include "GameScene.h"
#include "GameMap.h"

void GameScene::Init()
{
    //¸Ê ¼¼ÆÃ
    GameMap* map = AddObject<GameMap>(Layer::BackGround);
    map->SetCamera(&m_camera);


    m_jack = AddObject<Jack>(Layer::Player);

    // ÀÏ´Ü ¸Ê ÁÂÇ¥·Î ÃÊ±â À§Ä¡ ¼¼ÆÃ
    m_jack->SetPos({MAP_WIDTH / 2.f,MAP_HEIGHT / 2.f});

    m_camera.SetTarget(m_jack);
    m_jack->SetCamera(&m_camera);

}

