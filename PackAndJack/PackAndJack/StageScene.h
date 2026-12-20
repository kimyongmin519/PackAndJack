#pragma once
#include "Scene.h"
#include "StageSelectionManager.h"

class Texture;
class Button;
class StageScene : public Scene
{
public:
	void Init() override;
protected:
	void OnRender(HDC hdc) override;
	void OnRenderBackground(HDC hdc) override;
	void OnRelease() override;
	void OnRenderSubWindow(SubWindowType type, HDC hdc, const RECT& area) override;
private:
	void InitRender();
private:
	Button* m_startBtn = nullptr;	
	Texture* m_startBtnTex = nullptr;

	HDC m_hBackgroundCacheDC = nullptr;
	HBITMAP m_hBackgroundCacheBitmap = nullptr;
	HBITMAP m_hOldBackgroundCacheBitmap = nullptr;

	StageSelectionManager m_stageSelection;

	Button* CreateArrowButton(SubWindowType type);
	Button* m_leftArrowBtn = nullptr;
	Button* m_rightArrowBtn = nullptr;
	const Texture* m_arrowTex = nullptr;
	const Texture* m_filledStarTex = nullptr;
	const Texture* m_emptyStarTex = nullptr;
};

