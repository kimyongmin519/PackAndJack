#pragma once
#include "Scene.h"

class Texture;
class Button;
class GameOverScene : public Scene
{
public:
	void Init() override;
	void OnUpdate() override;
	void OnRender(HDC hdc) override;
	void OnRelease() override;
private:
	Texture* m_cut1Tex = nullptr;
	Texture* m_cut2Tex = nullptr;
	Texture* m_cut3Tex = nullptr;
	Texture* m_curCutTex = nullptr;

	int m_curChangeNumber = 0;
	float m_elapsed = 0;
	bool m_isHitCut = false;
	bool m_end = false;

	const Texture* m_retryButtonTex = nullptr;
	const Texture* m_stageSelectButtonTex = nullptr;
	Object* m_retryButtonOwner = nullptr;
	Object* m_stageSelectButtonOwner = nullptr;
	Button* m_retryButton = nullptr;
	Button* m_stageSelectButton = nullptr;
};

