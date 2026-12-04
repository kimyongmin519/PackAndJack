#pragma once
#include "Scene.h"
#include "Camera.h"
#include "Jack.h"

class GameScene : public Scene
{
public:
	void Init() override;
private:
	Jack* m_jack = nullptr;
	Camera m_camera;
};

