#pragma once
#include "pch.h"
#include "Scene.h"

class Texture;
class TitleScene : public Scene
{
public:
	~TitleScene() override;
	void Init() override;
protected:
	void InitRender();
	void OnUpdate() override;
	void OnRenderBackground(HDC hdc) override;
	void OnRender(HDC hdc) override;
	void OnRelease() override;
private:
	void ReleaseRenderCache();

	HDC m_hBackgroundCacheDC = nullptr;
	HBITMAP m_hBackgroundCacheBitmap = nullptr;
	HBITMAP m_hOldBackgroundCacheBitmap = nullptr;

	float m_blinkElapsed = 0.f;
	bool m_showPrompt = true;

private://텍스쳐들
	Texture* m_logoTex = nullptr;
	Texture* m_titleTex = nullptr;
	
};

