#include "pch.h"
#include "TitleScene.h"
#include "TitleIntroScene.h"
#include "TitleRunner.h"
#include "Time.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "SoundManager.h"
#include "Core.h"
#include "Vec2.h"

constexpr float STARTTEX_BLINK_INTERVAL = 0.5f;
constexpr BYTE TITLE_BACKGROUND_DIM_ALPHA = 128;

void TitleScene::Init()
{
	//타이틀 텍스트 초기값 세팅
	m_blinkElapsed = 0.f;
	m_showPrompt = true;

	//텍스쳐 세팅
	m_logoTex = GET_SINGLE(ResourceManager)->GetTexture(L"Logo");

	InitRender();
	GET_SINGLE(SoundManager)->PlayBGM(L"Sound\\Title_Bgm.mp3");
}

void TitleScene::OnUpdate()
{
	m_blinkElapsed += Time::GetDT();
	while (m_blinkElapsed >= STARTTEX_BLINK_INTERVAL)
	{
		m_blinkElapsed -= STARTTEX_BLINK_INTERVAL;
		m_showPrompt = !m_showPrompt;
	}

	if (Input::GetAnyKeyDown() ||
		GET_KEYDOWN(Key::LBUTTON) ||
		GET_KEYDOWN(Key::RBUTTON) ||
		GET_KEYDOWN(Key::MBUTTON))
		GET_SINGLE(SceneManager)->LoadScene(L"TitleIntro");
}

void TitleScene::OnRender(HDC hdc)
{
	Utils::DrawTextureAlpha(hdc, m_logoTex, { WINDOW_WIDTH / 2, WINDOW_HEIGHT / 3.f }
		, { m_logoTex->GetWidth(), m_logoTex->GetHeight() }, 255); 


	if (m_showPrompt)
	{
		GDISelector fontSelector(hdc, FontType::Default);
		Utils::DrawTextColorBox(hdc, { WINDOW_WIDTH / 2, WINDOW_HEIGHT / 1.5f }, { WINDOW_WIDTH, WINDOW_HEIGHT },
			L"PRESS ANY KEY", RGB(255, 255, 255));

	}
}

TitleScene::~TitleScene()
{
	ReleaseRenderCache();
}

void TitleScene::InitRender()
{
	ReleaseRenderCache();

	HDC refDC = GET_SINGLE(Core)->GetMainDC();
	if (refDC == nullptr)
		return;

	m_hBackgroundCacheDC = ::CreateCompatibleDC(refDC);
	m_hBackgroundCacheBitmap = ::CreateCompatibleBitmap(
		refDC, WINDOW_WIDTH, WINDOW_HEIGHT);

	if (m_hBackgroundCacheBitmap == nullptr)
	{
		ReleaseRenderCache();
		return;
	}

	m_hOldBackgroundCacheBitmap = static_cast<HBITMAP>(
		::SelectObject(m_hBackgroundCacheDC, m_hBackgroundCacheBitmap));

	if (m_hOldBackgroundCacheBitmap == nullptr ||
		m_hOldBackgroundCacheBitmap == reinterpret_cast<HBITMAP>(HGDI_ERROR))
	{
		m_hOldBackgroundCacheBitmap = nullptr;
		ReleaseRenderCache();
		return;
	}

	RECT area = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
	HBRUSH backgroundBrush =
		GET_SINGLE(ResourceManager)->GetBrush(BrushType::BGBrush);
	::FillRect(m_hBackgroundCacheDC, &area, backgroundBrush);

	const Vec2 center = { WINDOW_WIDTH * 0.5f, WINDOW_HEIGHT * 0.5f };
	const Vec2 size = { WINDOW_WIDTH, WINDOW_HEIGHT };

	Utils::DrawTexture(m_hBackgroundCacheDC, m_titleTex, center, size);
	Utils::DrawAlpha(m_hBackgroundCacheDC, center, size,
		RGB(0, 0, 0), TITLE_BACKGROUND_DIM_ALPHA);

	const float groundY = WINDOW_HEIGHT * RUN_HEIGHT_RATIO + GROUND_Y_OFFSET;
	RECT groundArea = {
		0,
		static_cast<LONG>(std::lround(groundY)),
		WINDOW_WIDTH,
		WINDOW_HEIGHT
	};

	HPEN outlinePen = ::CreatePen(PS_SOLID, 5, RGB(0, 0, 0));
	if (outlinePen == nullptr)
		return;

	HBRUSH groundBrush = ::CreateSolidBrush(RGB(65, 30, 10));
	if (groundBrush == nullptr)
	{
		::DeleteObject(outlinePen);
		return;
	}
	HBRUSH oldBrush = static_cast<HBRUSH>(
		::SelectObject(m_hBackgroundCacheDC, groundBrush));
	HPEN oldPen = static_cast<HPEN>(
		::SelectObject(m_hBackgroundCacheDC, outlinePen));

	::Rectangle(m_hBackgroundCacheDC, groundArea.left, groundArea.top,
		groundArea.right, groundArea.bottom);

	::SelectObject(m_hBackgroundCacheDC, oldPen);
	::SelectObject(m_hBackgroundCacheDC, oldBrush);
	::DeleteObject(groundBrush);
	::DeleteObject(outlinePen);
}

void TitleScene::OnRenderBackground(HDC hdc)
{
	if (m_hBackgroundCacheDC == nullptr)
		return;

	::BitBlt(hdc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
		m_hBackgroundCacheDC, 0, 0, SRCCOPY);

	RECT rt = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
	Utils::DrawVignette(hdc, rt, 255);
}

void TitleScene::OnRelease()
{
	ReleaseRenderCache();
	m_logoTex = nullptr;
	m_titleTex = nullptr;
}

void TitleScene::ReleaseRenderCache()
{
	if (m_hBackgroundCacheDC != nullptr &&
		m_hOldBackgroundCacheBitmap != nullptr)
	{
		::SelectObject(m_hBackgroundCacheDC, m_hOldBackgroundCacheBitmap);
	}

	if (m_hBackgroundCacheBitmap != nullptr)
		::DeleteObject(m_hBackgroundCacheBitmap);

	if (m_hBackgroundCacheDC != nullptr)
		::DeleteDC(m_hBackgroundCacheDC);

	m_hBackgroundCacheDC = nullptr;
	m_hBackgroundCacheBitmap = nullptr;
	m_hOldBackgroundCacheBitmap = nullptr;
}
