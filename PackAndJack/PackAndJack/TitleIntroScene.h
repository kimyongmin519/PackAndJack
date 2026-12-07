#pragma once
#include "Scene.h"
#include "MoveTween.h"

constexpr float SPOTLIGHT_RADIUS = 370.f;
constexpr float GROUND_Y_OFFSET = 50.f;

constexpr float SMALL_SPOTLIGHT_RADIUS = 200.f;
constexpr float SPOTLIGHT_MOVE_DURATION = 1.f;
constexpr float SPOTLIGHT_TARGET_OFFSET_X = 375.f;
constexpr float SPOTLIGHT_TARGET_OFFSET_Y = 250.f;

class Texture;
class TitleJack;
class TitlePack;
class TitleIntroScene : public Scene
{
public:
	void Init() override;

protected:
	void OnUpdate() override;
	void OnRenderBackground(HDC hdc) override;
	void OnRender(HDC hdc) override;
	void OnRelease() override;
	void RenderSpotlightMask(HDC hdc) const;
	void RenderSubSpotlightInit();
	void RenderSubSpotlightMoveTwo();
	bool RenderSubSpotlight(HRGN visibleRegion) const;

private:
	float m_elapsed = 0.f;
	bool m_transitionRequested = false;
	bool m_firstMoveEnd = false;
	TitleJack* m_jack = nullptr;
	TitlePack* m_pack = nullptr;
	Texture* m_logoTex = nullptr;

	MoveTween m_leftSpotlightMove;
	MoveTween m_rightSpotlightMove;

};
