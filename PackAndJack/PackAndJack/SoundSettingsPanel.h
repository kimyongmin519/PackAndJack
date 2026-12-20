#pragma once
#include "Object.h"
#include <array>
#include <memory>

class Texture;

class SoundSettingsPanel : public Object
{
public:
	void Init(HWND window);
	void Layout(int width, int height);
	void Update() override;
	void Render(HDC hdc) override;

private:
	void ChangeVolumeLevel(bool isBgm, int delta);

	static constexpr int MAX_VOLUME_LEVEL = 10;
	int m_bgmVolumeLevel = MAX_VOLUME_LEVEL / 2;
	int m_sfxVolumeLevel = MAX_VOLUME_LEVEL / 2;
	const Texture* m_arrowTex = nullptr;

	// BGM -, BGM +, SFX -, SFX +
	std::array<std::unique_ptr<Object>, 4> m_volumeButtonOwners;
};