#include "pch.h"
#include "TitleIntroScene.h"
#include "TitleJack.h"
#include "TitlePack.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "Texture.h"
#include "SoundManager.h"

void TitleIntroScene::Init()
{
	m_elapsed = 0.f;
	m_transitionRequested = false;
	m_firstMoveEnd = false;

	m_logoTex = GET_SINGLE(ResourceManager)->GetTexture(L"LogoBlackWhite");

	m_jack = AddObject<TitleJack>(Layer::Default);
	m_pack = AddObject<TitlePack>(Layer::Default);

	const float y = WINDOW_HEIGHT * RUN_HEIGHT_RATIO;
	const float startX = -OFFSCREEN_MARGIN;

	// Pack leads; both actors keep the same speed and separation.
	m_jack->SetPos({ startX, y });
	m_pack->SetPos({ startX - RUNNER_GAP, y });
	m_jack->SetMoveSpeed(RUN_SPEED);
	m_pack->SetMoveSpeed(RUN_SPEED);

	RenderSubSpotlightOne();

	GET_SINGLE(SoundManager)->Play("Spotlight");
}

void TitleIntroScene::OnUpdate()
{
	if (m_transitionRequested)
		return;

	const float dt = Time::GetUnscaledDT();

	m_leftSpotlightMove.Update(dt);
	m_rightSpotlightMove.Update(dt);

	m_elapsed += dt;

	if (!m_firstMoveEnd &&
		!m_leftSpotlightMove.IsPlaying() &&
		!m_rightSpotlightMove.IsPlaying())
	{
		m_firstMoveEnd = true;
		RenderSubSpotlightMoveTwo();
	}
	if (Input::GetAnyKeyDown() || m_elapsed >= INTRO_DURATION ||
		GET_KEYDOWN(Key::LBUTTON) ||
		GET_KEYDOWN(Key::RBUTTON) ||
		GET_KEYDOWN(Key::MBUTTON))
	{
		m_transitionRequested = true;

		GET_SINGLE(SceneManager)->TransitionTo(L"StageScene");
	}
}

void TitleIntroScene::OnRenderBackground(HDC hdc)
{
	RECT area = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
	HBRUSH backgroundBrush =
		GET_SINGLE(ResourceManager)->GetBrush(BrushType::TitleBackground);
	::FillRect(hdc, &area, backgroundBrush);

	if (m_jack != nullptr)
	{
		const float groundY = m_jack->GetPos().y + GROUND_Y_OFFSET;
		RECT groundArea = {
			0,
			static_cast<LONG>(std::lround(groundY)),
			WINDOW_WIDTH,
			WINDOW_HEIGHT
		};

		GDISelector groundBrush(hdc, BrushType::Ground);
		GDISelector outlinePen(hdc, PenType::GroundOutline);
		::Rectangle(hdc, groundArea.left, groundArea.top,
			groundArea.right, groundArea.bottom);
	}
}

void TitleIntroScene::OnRender(HDC hdc)
{
	if (m_logoTex == nullptr)
		return;

	Utils::DrawTextureAlpha(hdc, m_logoTex,
		{ WINDOW_WIDTH / 2, WINDOW_HEIGHT / 3.f },
		{ m_logoTex->GetWidth(), m_logoTex->GetHeight() }, 255);

	RenderSpotlightMask(hdc);
}

void TitleIntroScene::OnRelease()
{
	// The scene owns the actors; ResourceManager owns textures.
	m_jack = nullptr;
	m_pack = nullptr;
	m_logoTex = nullptr;
	m_elapsed = 0.f;
	m_transitionRequested = false;
	m_firstMoveEnd = false;
}

void TitleIntroScene::RenderSpotlightMask(HDC hdc) const
{
	Vec2 center = { WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2.6f };

	HRGN bigCircleRgn = ::CreateEllipticRgn(
		static_cast<int>(std::floor(center.x - SPOTLIGHT_RADIUS)),
		static_cast<int>(std::floor(center.y - SPOTLIGHT_RADIUS)),
		static_cast<int>(std::floor(center.x + SPOTLIGHT_RADIUS)),
		static_cast<int>(std::floor(center.y + SPOTLIGHT_RADIUS))
	);

	if (bigCircleRgn == nullptr)
		return;

	if (!RenderSubSpotlight(bigCircleRgn))
	{
		::DeleteObject(bigCircleRgn);
		return;
	}

	HRGN darkRgn = CreateRectRgn(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

	if (darkRgn == nullptr)
	{
		::DeleteObject(bigCircleRgn);
		return;
	}

	int result = ::CombineRgn(darkRgn, darkRgn, bigCircleRgn, RGN_DIFF);

	if (result != ERROR)
	{
		HBRUSH blackBrush = GET_SINGLE(ResourceManager)->GetBrush(BrushType::Black);
		::FillRgn(hdc, darkRgn, blackBrush);
	}

	::DeleteObject(darkRgn);
	::DeleteObject(bigCircleRgn);
}

void TitleIntroScene::RenderSubSpotlightOne()
{
	const Vec2 mainCenter = {WINDOW_WIDTH * 0.5f,WINDOW_HEIGHT / 2.5f};

	// 왼쪽 바깥 → 큰 원의 왼쪽 아래.
	const Vec2 leftStart = {
		-SMALL_SPOTLIGHT_RADIUS,
		WINDOW_HEIGHT * 0.25f
	};

	const Vec2 leftDestination = mainCenter + Vec2{
		-SPOTLIGHT_TARGET_OFFSET_X,
		SPOTLIGHT_TARGET_OFFSET_Y
	};

	// 오른쪽 바깥 → 큰 원의 오른쪽 위.
	const Vec2 rightStart = {
		WINDOW_WIDTH + SMALL_SPOTLIGHT_RADIUS,
		WINDOW_HEIGHT * 0.75f
	};

	const Vec2 rightDestination = mainCenter + Vec2{
		SPOTLIGHT_TARGET_OFFSET_X,
		-SPOTLIGHT_TARGET_OFFSET_Y
	};

	m_leftSpotlightMove.Start(
		leftStart,
		leftDestination,
		SPOTLIGHT_MOVE_DURATION,
		Ease::InOutCubic);

	m_rightSpotlightMove.Start(
		rightStart,
		rightDestination,
		SPOTLIGHT_MOVE_DURATION,
		Ease::InOutCubic);
}

void TitleIntroScene::RenderSubSpotlightMoveTwo()
{
	const Vec2 leftStart = m_leftSpotlightMove.GetValue();
	const Vec2 rightStart = m_rightSpotlightMove.GetValue();

	// X는 유지하고, 첫 번째 이동을 마친 두 원의 Y만 서로 교환한다.
	const Vec2 leftDestination = { leftStart.x, rightStart.y };
	const Vec2 rightDestination = { rightStart.x, leftStart.y };

	m_leftSpotlightMove.Start(
		leftStart,
		leftDestination,
		SPOTLIGHT_MOVE_DURATION,
		Ease::InOutCubic);

	m_rightSpotlightMove.Start(
		rightStart,
		rightDestination,
		SPOTLIGHT_MOVE_DURATION,
		Ease::InOutCubic);
}

bool TitleIntroScene::RenderSubSpotlight(HRGN visibleRegion) const
{
	const Vec2 centers[] = {
		m_leftSpotlightMove.GetValue(),
		m_rightSpotlightMove.GetValue()
	};

	for (const Vec2& center : centers)
	{
		HRGN circleRegion = ::CreateEllipticRgn(
			static_cast<int>(std::floor(center.x - SMALL_SPOTLIGHT_RADIUS)),
			static_cast<int>(std::floor(center.y - SMALL_SPOTLIGHT_RADIUS)),
			static_cast<int>(std::ceil(center.x + SMALL_SPOTLIGHT_RADIUS)),
			static_cast<int>(std::ceil(center.y + SMALL_SPOTLIGHT_RADIUS)));

		if (circleRegion == nullptr)
			return false;

		int result = ::CombineRgn(
			visibleRegion,
			visibleRegion,
			circleRegion,
			RGN_OR);

		::DeleteObject(circleRegion);

		if (result == ERROR)
			return false;
	}

	return true;
}
