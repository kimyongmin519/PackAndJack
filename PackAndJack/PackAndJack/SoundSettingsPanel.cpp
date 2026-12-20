#include "pch.h"
#include "SoundSettingsPanel.h"
#include "Button.h"
#include "ResourceManager.h"
#include "SoundManager.h"
#include "Utils.h"

void SoundSettingsPanel::Init(HWND window)
{
	m_arrowTex = GET_SINGLE(ResourceManager)->GetTexture(L"Arrow");
	for (int i = 0; i < static_cast<int>(m_volumeButtonOwners.size()); ++i)
	{
		const bool isBgm = i < 2;
		const int delta = i % 2 == 0 ? -1 : 1;

		auto& owner = m_volumeButtonOwners[i];
		owner = std::make_unique<Object>();
		owner->SetSize({ 48.f, 40.f });

		Button* button = owner->AddComponent<Button>();
		button->SetInputWindow(window);
		button->SetClickCallback([this, isBgm, delta]()
			{
				ChangeVolumeLevel(isBgm, delta);
			});
	}
	
	//ù ���� ���� ����� �������� ������ ����
	ChangeVolumeLevel(true, 0);
	ChangeVolumeLevel(false, 0);
}

void SoundSettingsPanel::Layout(int width, int height)
{
	SetSize({ width, height });

	const float centerX = width * 0.5f + 40.f;
	const float bgmY = height * 0.40f;
	const float sfxY = height * 0.60f;
	constexpr float buttonOffset = 72.f;

	m_volumeButtonOwners[0]->SetPos({ centerX - buttonOffset, bgmY });
	m_volumeButtonOwners[1]->SetPos({ centerX + buttonOffset, bgmY });
	m_volumeButtonOwners[2]->SetPos({ centerX - buttonOffset, sfxY });
	m_volumeButtonOwners[3]->SetPos({ centerX + buttonOffset, sfxY });
}

void SoundSettingsPanel::Update()
{
	for (const auto& owner : m_volumeButtonOwners)
		owner->ComponentUpdate();
}

void SoundSettingsPanel::Render(HDC hdc)
{
	GDISelector font(hdc, FontType::DefaultSmall);
	constexpr COLORREF textColor = RGB(255, 255, 255);

	const wchar_t* rowLabels[] = { L"BGM", L"SFX" };
	const int levels[] = { m_bgmVolumeLevel, m_sfxVolumeLevel };

	for (int row = 0; row < 2; ++row)
	{
		const Vec2 minusPos = m_volumeButtonOwners[row * 2]->GetPos();
		const Vec2 plusPos = m_volumeButtonOwners[row * 2 + 1]->GetPos();
		const Vec2 valuePos = (minusPos + plusPos) / 2.f;
		const Vec2 labelPos = { minusPos.x - 76.f, minusPos.y };
		const int percent = levels[row] * 100 / MAX_VOLUME_LEVEL;

		Utils::DrawTextColorBox(hdc, labelPos, { 90.f, 40.f },
			rowLabels[row], textColor);
		Utils::DrawTextColorBox(hdc, valuePos, { 88.f, 40.f },
			std::to_wstring(percent) + L"%", textColor);
	}

	for (int i = 0; i < static_cast<int>(m_volumeButtonOwners.size()); ++i)
	{
		const auto& owner = m_volumeButtonOwners[i];
		const Button* button = owner->GetComponent<Button>();
		const Vec2 pos = owner->GetPos();
		const Vec2 size = owner->GetSize() * button->GetVisualScale();
		Utils::DrawTexture(hdc, m_arrowTex, pos, size, i % 2 == 0);
	}
}

void SoundSettingsPanel::ChangeVolumeLevel(bool isBgm, int delta)
{
	int& level = isBgm ? m_bgmVolumeLevel : m_sfxVolumeLevel;
	level = std::clamp(level + delta, 0, MAX_VOLUME_LEVEL);

	const float volume = static_cast<float>(level) / MAX_VOLUME_LEVEL;
	if (isBgm)
		GET_SINGLE(SoundManager)->SetBGMVolume(volume);
	else
		GET_SINGLE(SoundManager)->SetSFXVolume(volume);
}