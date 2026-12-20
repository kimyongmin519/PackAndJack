#include "pch.h"
#include "GameOverScene.h"
#include "ResourceManager.h"
#include "Texture.h"
#include "SceneManager.h"
#include "Core.h"
#include "SoundManager.h"
#include "Button.h"

void GameOverScene::Init()
{
	m_cut1Tex = GET_SINGLE(ResourceManager)->GetTexture(L"GameOverCut_1");
	m_cut2Tex = GET_SINGLE(ResourceManager)->GetTexture(L"GameOverCut_2");
	m_cut3Tex = GET_SINGLE(ResourceManager)->GetTexture(L"GameOverCut_3");
	m_retryButtonTex = GET_SINGLE(ResourceManager)->GetTexture(L"Retry_Btn");
	m_stageSelectButtonTex = GET_SINGLE(ResourceManager)->GetTexture(L"Stage_Select_Btn");

	m_curCutTex = m_cut1Tex;

	m_retryButtonOwner = AddObject<Object>(Layer::Default);
	m_retryButtonOwner->SetPos({ WINDOW_WIDTH * 0.4f, WINDOW_HEIGHT * 0.82f });
	m_retryButtonOwner->SetSize({ 250.f, 82.f });
	m_retryButton = m_retryButtonOwner->AddComponent<Button>();
	m_retryButton->SetInputWindow(GET_SINGLE(Core)->GetHwnd());
	m_retryButton->SetInteractable(false);
	m_retryButton->SetClickCallback([]()
		{
			GET_SINGLE(SceneManager)->TransitionTo(
				GET_SINGLE(SceneManager)->GetRetryScene());
		});

	m_stageSelectButtonOwner = AddObject<Object>(Layer::Default);
	m_stageSelectButtonOwner->SetPos({ WINDOW_WIDTH * 0.6f, WINDOW_HEIGHT * 0.82f });
	m_stageSelectButtonOwner->SetSize({ 250.f, 82.f });
	m_stageSelectButton = m_stageSelectButtonOwner->AddComponent<Button>();
	m_stageSelectButton->SetInputWindow(GET_SINGLE(Core)->GetHwnd());
	m_stageSelectButton->SetInteractable(false);
	m_stageSelectButton->SetClickCallback([]()
		{
			GET_SINGLE(SceneManager)->TransitionTo(L"StageScene");
		});

	m_retryButton->SetInteractable(true);
	m_stageSelectButton->SetInteractable(true);
}

void GameOverScene::OnUpdate()
{
	if (m_end) return;

	constexpr int MAX_CHAGNE_NUMBER = 9;
	constexpr float CUT_CHANGE_INTERVAL = 0.05f;

	m_elapsed += fDT;

	if (m_elapsed >= CUT_CHANGE_INTERVAL && m_curChangeNumber < MAX_CHAGNE_NUMBER)
	{
		m_elapsed = 0;
		m_curChangeNumber++;
		m_curCutTex = m_isHitCut ? m_cut1Tex : m_cut2Tex;
		m_isHitCut = !m_isHitCut;

		if (m_curChangeNumber % 2 == 1)
		{
			GET_SINGLE(SoundManager)->Play("Pan_Hit");
			GET_SINGLE(Core)->PlayWindowShake(GET_SINGLE(Core)->GetHwnd(), 0.1f, 25);
		}
	}
	else if (m_curChangeNumber >=  MAX_CHAGNE_NUMBER)
	{
		m_end = true;
		m_curCutTex = m_cut3Tex;

		GET_SINGLE(SoundManager)->Play("Pan_Hit");
		GET_SINGLE(Core)->PlayWindowShake(GET_SINGLE(Core)->GetHwnd(), 0.25f, 50);
	}
}

void GameOverScene::OnRender(HDC hdc)
{
	Utils::DrawTexture(hdc,
		m_curCutTex,
		{ WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2 }, { WINDOW_WIDTH, WINDOW_HEIGHT });

	if (m_end)
	{
		const Vec2 retryPos = m_retryButtonOwner->GetPos();
		const Vec2 retrySize = m_retryButtonOwner->GetSize() * m_retryButton->GetVisualScale();
		const Vec2 stagePos = m_stageSelectButtonOwner->GetPos();
		const Vec2 stageSize = m_stageSelectButtonOwner->GetSize() * m_stageSelectButton->GetVisualScale();

		Utils::DrawTexture(hdc, m_retryButtonTex, retryPos, retrySize);
		Utils::DrawTexture(hdc, m_stageSelectButtonTex, stagePos, stageSize);
	}
}

void GameOverScene::OnRelease()
{
	m_curChangeNumber = 0;
	m_elapsed = 0;
	m_isHitCut = false;
	m_end = false;
}

