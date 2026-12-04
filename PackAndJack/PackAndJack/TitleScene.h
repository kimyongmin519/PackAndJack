#pragma once
#include "pch.h"
#include "Scene.h"

class Texture;
class TitleScene : public Scene
{
public:
	void Init() override;
protected:
	void OnUpdate() override;
	void OnRender(HDC hdc) override;
	void OnRelease() override;
private:
	float m_blinkElapsed = 0.f;
	bool m_showPrompt = true;

private://텍스쳐들
	Texture* m_logoTex;
	
	//GDI
	HFONT m_titleFont;
};

