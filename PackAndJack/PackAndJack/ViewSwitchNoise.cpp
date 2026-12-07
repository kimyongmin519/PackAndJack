#include "pch.h"
#include "ViewSwitchNoise.h"

bool ViewSwitchNoise::Init(HDC refDc)
{
	Release();

	m_noiseDC = ::CreateCompatibleDC(refDc);

	if (m_noiseDC == nullptr)
		return false;

	BITMAPINFO info = {};
	info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	info.bmiHeader.biWidth = NOISE_WIDTH;
	info.bmiHeader.biHeight = -NOISE_HEIGHT;
	info.bmiHeader.biPlanes = 1;
	info.bmiHeader.biBitCount = 32;
	info.bmiHeader.biCompression = BI_RGB;

	void* pixelMemory = nullptr;

	m_noiseBitmap = ::CreateDIBSection(refDc,&info,
		DIB_RGB_COLORS,&pixelMemory,nullptr,0);

	if (m_noiseBitmap == nullptr || pixelMemory == nullptr)
	{
		Release();
		return false;
	}

	m_oldBitmap = static_cast<HBITMAP>(
		::SelectObject(m_noiseDC, m_noiseBitmap));

	if (m_oldBitmap == nullptr)
	{
		m_oldBitmap = nullptr;
		Release();
		return false;
	}

	m_pixels = static_cast<DWORD*>(pixelMemory);

	return true;
}

void ViewSwitchNoise::Update(float dt)
{
	if (m_remainingTime <= 0.f)
		return;

	dt = std::max(dt, 0.f);
	m_remainingTime = std::max(m_remainingTime - dt, 0.f);

	if (m_remainingTime <= 0.f)
		return;

	m_frameElapsed += dt;

	if (m_frameElapsed >= FRAME_INTERVAL)
	{
		m_frameElapsed =
			std::fmod(m_frameElapsed, FRAME_INTERVAL);

		GenerateNoise();
	}
}

void ViewSwitchNoise::Render(HDC hdc, const RECT& area) const
{
	if (m_remainingTime <= 0.f || m_noiseDC == nullptr)
		return;

	const int width = area.right - area.left;
	const int height = area.bottom - area.top;

	if (width <= 0 || height <= 0)
		return;

	const int oldMode =
		::SetStretchBltMode(hdc, COLORONCOLOR);

	::StretchBlt(
		hdc,
		area.left, area.top, width, height,
		m_noiseDC,
		0, 0, NOISE_WIDTH, NOISE_HEIGHT,
		SRCCOPY);

	if (oldMode != 0)
		::SetStretchBltMode(hdc, oldMode);
}

void ViewSwitchNoise::Release()
{
	::SelectObject(m_noiseDC, m_oldBitmap);
	::DeleteObject(m_noiseBitmap);
	::DeleteDC(m_noiseDC);

	m_noiseDC = nullptr;
	m_noiseBitmap = nullptr;
	m_oldBitmap = nullptr;
	m_pixels = nullptr;

	m_remainingTime = 0.f;
	m_frameElapsed = 0.f;
}

void ViewSwitchNoise::GenerateNoise()
{
	if (m_pixels == nullptr)
		return;

	const int pixelCount = NOISE_WIDTH * NOISE_HEIGHT;
	
	for (int i = 0; i < pixelCount; ++i)
	{
		const DWORD gray =
			static_cast<DWORD>(std::rand() % 235);

		m_pixels[i] = (gray << 16) |(gray << 8) | gray;
	}
}

void ViewSwitchNoise::Play()
{
	if (m_noiseDC == nullptr || m_pixels == nullptr)
		return;

	GenerateNoise();

	m_remainingTime = DURATION;
	m_frameElapsed = 0.f;
}

ViewSwitchNoise::~ViewSwitchNoise()
{
	Release();
}