#include "pch.h"
#include "TitleScene.h"
#include "Time.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "Vec2.h"

constexpr float STARTTEX_BLINK_INTERVAL = 0.5f;

void TitleScene::Init()
{
	//타이틀 텍스트 초기값 세팅
	m_blinkElapsed = 0.f;
	m_showPrompt = true;

	//텍스쳐 세팅
	m_logoTex = GET_SINGLE(ResourceManager)->GetTexture(L"Logo");

	m_titleFont = ::CreateFontW(-32, 0, 0, 0,
		FW_BOLD, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"맑은 고딕");

}

void TitleScene::OnUpdate()
{
	m_blinkElapsed += Time::GetDT();
	while (m_blinkElapsed >= STARTTEX_BLINK_INTERVAL)
	{
		m_blinkElapsed -= STARTTEX_BLINK_INTERVAL;
		m_showPrompt = !m_showPrompt;
	}

	if (GET_KEYDOWN(Key::ENTER))
		GET_SINGLE(SceneManager)->LoadScene(L"MainGame");
}

void TitleScene::OnRender(HDC hdc)
{
	Utils::DrawTextureAlpha(hdc, m_logoTex, { WINDOW_WIDTH / 1.95, WINDOW_HEIGHT / 2.6f }
		, { m_logoTex->GetWidth(), m_logoTex->GetHeight() }, 255); 


	if (m_showPrompt)
	{
		HFONT oldFont = (HFONT)SelectObject(hdc, m_titleFont);
		Utils::DrawTextColorBox(hdc, { WINDOW_WIDTH / 2, WINDOW_HEIGHT / 1.35f }, { WINDOW_WIDTH, WINDOW_HEIGHT },
			L"PRESS ANY KEY", RGB(255, 255, 255));

		SelectObject(hdc, oldFont);
	}
}

void TitleScene::OnRelease()
{
	::DeleteObject(m_titleFont);
}
