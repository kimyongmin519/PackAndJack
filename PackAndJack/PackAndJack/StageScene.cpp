#include "pch.h"
#include "Button.h"
#include "StageScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "RhythmObj.h"
#include "Core.h"
#include "SubWindowManager.h"
#include "SoundManager.h"

void StageScene::Init()
{
	//��ư
	Object* btnObj = AddObject<Object>(Layer::Default);
	btnObj->SetPos({WINDOW_WIDTH * 0.5f,WINDOW_HEIGHT * 0.8f});
	btnObj->SetSize({ 260.f, 90.f });

	m_startBtnTex = GET_SINGLE(ResourceManager)->GetTexture(L"Rob_Start_Btn");
	m_startBtn = btnObj->AddComponent<Button>();
	m_startBtn->SetClickCallback([this]()
		{
			const StageInfo& stage = m_stageSelection.GetSelectedStage();

			if (stage.sceneKey != nullptr)
			{
				GET_SINGLE(SceneManager)->SetRetryScene(stage.sceneKey);
				GET_SINGLE(SceneManager)->TransitionTo(stage.sceneKey);
			}
		});

	//��,��
	RhythmObj* jack = AddObject<RhythmObj>(Layer::Default);
	jack->SetAngle(10.f);
	jack->SetTexture(GET_SINGLE(ResourceManager)->GetTexture(L"Jack_Visual"));
	jack->SetPos({ 50, WINDOW_HEIGHT * 0.75f });
	jack->StartRhythm({ 525.f, 745.f });

	RhythmObj* pack = AddObject<RhythmObj>(Layer::Default);
	pack->SetAngle(-10.f);
	pack->SetTexture(GET_SINGLE(ResourceManager)->GetTexture(L"Pack_Visual"));
	pack->SetPos({ WINDOW_WIDTH - 85, WINDOW_HEIGHT * 0.785f });
	pack->StartRhythm({ 525.f, 745.f });

	//��ư
	m_arrowTex = GET_SINGLE(ResourceManager)->GetTexture(L"Arrow");
    m_filledStarTex = GET_SINGLE(ResourceManager)->GetTexture(L"Star_Fill");
    m_emptyStarTex = GET_SINGLE(ResourceManager)->GetTexture(L"Star_Empty");
	m_leftArrowBtn = CreateArrowButton(SubWindowType::LeftArrow);
	if (m_leftArrowBtn != nullptr)
	{
		m_leftArrowBtn->SetClickCallback([this]()
			{
				m_stageSelection.SelectPrevious();
			});
	}

	m_rightArrowBtn = CreateArrowButton(SubWindowType::RightArrow);
	if (m_rightArrowBtn != nullptr)
	{
		m_rightArrowBtn->SetClickCallback([this]()
			{
				m_stageSelection.SelectNext();
			});
	}

	InitRender();
	GET_SINGLE(SubWindowManager)
		->SetVisible(SubWindowType::LeftArrow, m_leftArrowBtn != nullptr);
	GET_SINGLE(SubWindowManager)
		->SetVisible(SubWindowType::RightArrow, m_rightArrowBtn != nullptr);
	
	GET_SINGLE(SoundManager)->PlayBGM(L"Sound\\StageSelect_Bgm.mp3");
}

void StageScene::OnRenderBackground(HDC hdc)
{
	if (m_hBackgroundCacheDC == nullptr)
		return;

	::BitBlt(hdc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
		m_hBackgroundCacheDC, 0, 0, SRCCOPY);

	RECT rt = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
	Utils::DrawVignette(hdc, rt, 100);
}

void StageScene::InitRender()
{
	HDC refDC = GET_SINGLE(Core)->GetMainDC();
	if (refDC == nullptr)
		return;

	HDC cacheDC = ::CreateCompatibleDC(refDC);
	if (cacheDC == nullptr)
		return;

	HBITMAP cacheBitmap = ::CreateCompatibleBitmap(
		refDC, WINDOW_WIDTH, WINDOW_HEIGHT);
	if (cacheBitmap == nullptr)
	{
		::DeleteDC(cacheDC);
		return;
	}

	HBITMAP oldBitmap = static_cast<HBITMAP>(
		::SelectObject(cacheDC, cacheBitmap));
	if (oldBitmap == nullptr)
	{
		::DeleteObject(cacheBitmap);
		::DeleteDC(cacheDC);
		return;
	}

	m_hBackgroundCacheDC = cacheDC;
	m_hBackgroundCacheBitmap = cacheBitmap;
	m_hOldBackgroundCacheBitmap = oldBitmap;

	Texture* boardTex = GET_SINGLE(ResourceManager)->GetTexture(L"Board");
	Vec2 center = { WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2 };
	Vec2 size = { WINDOW_WIDTH, WINDOW_HEIGHT };

	Utils::DrawTexture(m_hBackgroundCacheDC, boardTex, center, size);

}

void StageScene::OnRenderSubWindow(
	SubWindowType type, HDC hdc, const RECT&)
{
	if (type != SubWindowType::LeftArrow &&
		type != SubWindowType::RightArrow)
		return;

	const bool flipX = type == SubWindowType::LeftArrow;
	const Button* button = flipX ? m_leftArrowBtn : m_rightArrowBtn;
	if (button == nullptr)
		return;

	const Object* owner = button->GetOwner();
	const Vec2 size = owner->GetSize() * button->GetVisualScale();
	Utils::DrawTexture(hdc, m_arrowTex, owner->GetPos(), size, flipX);
}

Button* StageScene::CreateArrowButton(SubWindowType type)
{
	const HWND window = GET_SINGLE(SubWindowManager)->GetWindow(type);
	RECT area = {};
	if (window == nullptr || !::GetClientRect(window, &area))
		return nullptr;

	Object* owner = AddObject<Object>(Layer::Default);
	owner->SetPos({
		(area.left + area.right) * 0.5f,
		(area.top + area.bottom) * 0.5f
		});
	owner->SetSize({ 110.f, 110.f });

	Button* button = owner->AddComponent<Button>();
	button->SetInputWindow(window);
	return button;
}

void StageScene::OnRender(HDC hdc)
{
	const StageInfo& stage = m_stageSelection.GetSelectedStage();
	const Texture* preview =
		GET_SINGLE(ResourceManager)->GetTexture(stage.previewTextureKey);
	if (preview != nullptr && preview->GetWidth() > 0 && preview->GetHeight() > 0)
	{
		const Vec2 previewCenter = { WINDOW_WIDTH * 0.5f, WINDOW_HEIGHT * 0.375f };
		const Vec2 textureSize = { preview->GetWidth(), preview->GetHeight() };
		const float scale = std::min(660.f / textureSize.x, 440.f / textureSize.y);

		const Vec2 previewSize = textureSize * scale;
		Utils::DrawTexture(hdc, preview, previewCenter, previewSize);

		if (stage.sceneKey != nullptr)
		{
			const int bestStars = GET_SINGLE(SceneManager)->GetBestStageStars(stage.sceneKey);
			const Vec2 starSize = { 34.f, 34.f };
			constexpr float starSpacing = 38.f;
			const Vec2 firstStar = {
				previewCenter.x - previewSize.x * 0.5f + 38.f,
				previewCenter.y - previewSize.y * 0.5f + 38.f
			};

			for (int i = 0; i < 3; ++i)
			{
				const Texture* starTexture = i < bestStars
					? m_filledStarTex
					: m_emptyStarTex;
				const Vec2 starPos = { firstStar.x + i * starSpacing, firstStar.y };
				Utils::DrawTexture(hdc, starTexture, starPos, starSize);
			}
		}
	}

	if (m_startBtn == nullptr)
		return;

	const Object* owner = m_startBtn->GetOwner();
	const Vec2 pos = owner->GetPos();

	if (stage.sceneKey == nullptr)
	{
		GDISelector fontSelector(hdc, FontType::Default);
		Utils::DrawTextColorBox(
			hdc, pos, owner->GetSize(), L"잠김", RGB(255, 255, 255));
		return;
	}

	const Vec2 size = owner->GetSize() * m_startBtn->GetVisualScale();
	Utils::DrawTexture(hdc, m_startBtnTex, pos, size);
}
void StageScene::OnRelease()
{
	m_startBtn = nullptr;
	m_startBtnTex = nullptr;
	m_leftArrowBtn = nullptr;
	m_rightArrowBtn = nullptr;
	m_arrowTex = nullptr;
	m_filledStarTex = nullptr;
	m_emptyStarTex = nullptr;

	if (m_hBackgroundCacheDC != nullptr && m_hOldBackgroundCacheBitmap != nullptr)
	{
		::SelectObject(m_hBackgroundCacheDC, m_hOldBackgroundCacheBitmap);
	}
	::DeleteObject(m_hBackgroundCacheBitmap);
	::DeleteDC(m_hBackgroundCacheDC);
	m_hOldBackgroundCacheBitmap = nullptr;
	m_hBackgroundCacheBitmap = nullptr;
	m_hBackgroundCacheDC = nullptr;
}
