#pragma once
#include "Scene.h"

class Texture;
class Button;
class StageScene : public Scene
{
public:
	void Init() override;
protected:
	void OnRender(HDC hdc) override;
	void OnRelease() override;

private:
	Button* m_startBtn = nullptr;	
	Texture* m_startBtnTex = nullptr;
};

