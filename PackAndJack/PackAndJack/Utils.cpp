#include "pch.h"
#include "Texture.h"
#include "Core.h"
namespace
{
	class VignetteMask
	{
	public:
		static constexpr int SIZE = 256;

		explicit VignetteMask(HDC referenceDC)
		{
			m_dc = ::CreateCompatibleDC(referenceDC);
			if (m_dc == nullptr)
				return;

			BITMAPINFO info = {};
			info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
			info.bmiHeader.biWidth = SIZE;
			info.bmiHeader.biHeight = -SIZE;
			info.bmiHeader.biPlanes = 1;
			info.bmiHeader.biBitCount = 32;
			info.bmiHeader.biCompression = BI_RGB;

			void* pixelMemory = nullptr;
			m_bitmap = ::CreateDIBSection(referenceDC, &info,
				DIB_RGB_COLORS, &pixelMemory, nullptr, 0);
			if (m_bitmap == nullptr || pixelMemory == nullptr)
				return;

			m_oldBitmap = static_cast<HBITMAP>(::SelectObject(m_dc, m_bitmap));
			if (m_oldBitmap == nullptr)
				return;

			constexpr float innerRadius = 0.45f;
			constexpr float outerRadius = 1.35f;
			auto* pixels = static_cast<DWORD*>(pixelMemory);

			for (int y = 0; y < SIZE; ++y)
			{
				const float dy = (2.f * y + 1.f) / SIZE - 1.f;
				for (int x = 0; x < SIZE; ++x)
				{
					const float dx = (2.f * x + 1.f) / SIZE - 1.f;
					const float distance = std::sqrt(dx * dx + dy * dy);
					const float t = std::clamp(
						(distance - innerRadius) / (outerRadius - innerRadius), 0.f, 1.f);
					const float opacity = t * t * (3.f - 2.f * t);
					const DWORD alpha = static_cast<DWORD>(std::lround(opacity * 255.f));

					// Black RGB with per-pixel alpha in the high byte.
					pixels[y * SIZE + x] = alpha << 24;
				}
			}
		}

		~VignetteMask()
		{
			if (m_oldBitmap != nullptr)
				::SelectObject(m_dc, m_oldBitmap);
			if (m_bitmap != nullptr)
				::DeleteObject(m_bitmap);
			if (m_dc != nullptr)
				::DeleteDC(m_dc);
		}

		VignetteMask(const VignetteMask&) = delete;
		VignetteMask& operator=(const VignetteMask&) = delete;

		HDC GetDC() const { return m_oldBitmap != nullptr ? m_dc : nullptr; }

	private:
		HDC m_dc = nullptr;
		HBITMAP m_bitmap = nullptr;
		HBITMAP m_oldBitmap = nullptr;
	};
}

namespace Utils
{
	void DrawTexture(HDC hdc, const Texture* tex, Vec2 pos, Vec2 size, bool flipX)
	{
		if (tex == nullptr)
			return;
		RECT rt = MakeRect(pos, size);
		::TransparentBlt(hdc, rt.left, rt.top, rt.right - rt.left, rt.bottom - rt.top,
			tex->GetTextureDC(flipX), 0, 0, tex->GetWidth(), tex->GetHeight(), RGB(255, 0, 255));
	}
	void DrawTextureRotated(HDC hdc, const Texture* tex, Vec2 pos, Vec2 size, float deg)
	{
		if (tex == nullptr)
			return;
		if (deg == 0.f)
		{
			DrawTexture(hdc, tex, pos, size);
			return;
		}
		float rad = DegToRad(deg);
		Vec2 halfSize = size / 2.f;
		Vec2 lt = pos + Vec2{ -halfSize.x, -halfSize.y }.Rotated(rad);
		Vec2 rt = pos + Vec2{ halfSize.x, -halfSize.y }.Rotated(rad);
		Vec2 lb = pos + Vec2{ -halfSize.x, halfSize.y }.Rotated(rad);

		POINT points[3] = { {(LONG)lt.x, (LONG)lt.y}, {(LONG)rt.x, (LONG)rt.y},{(LONG)lb.x, (LONG)lb.y} };

		//// 해결방법 1
		if (points[0].y == points[1].y && points[0].x == points[2].x)
			points[2].x += 1;
		::PlgBlt(hdc, points, tex->GetTextureDC(), 0, 0, tex->GetWidth(), tex->GetHeight(),
			tex->GetMask(), 0, 0);

		//// 해결방법 2
		//HDC temp = GET_SINGLE(Core)->GetTempDC();
		//RECT r = MakeRect(pos, size);                    
		//int w = r.right - r.left;
		//int h = r.bottom - r.top;
		//HBRUSH magenta = ::CreateSolidBrush(RGB(255, 0, 255));
		//HBRUSH oldBrush = (HBRUSH)::SelectObject(temp, magenta);
		//::PatBlt(temp, r.left, r.top, w, h, PATCOPY);

		//::PlgBlt(temp, points, tex->GetTextureDC(), 0, 0, tex->GetWidth(), tex->GetHeight(),
		//	nullptr, 0, 0);
		//::TransparentBlt(hdc, r.left, r.top, w, h,
		//	temp, r.left, r.top, w, h, RGB(255, 0, 255));
		//::DeleteObject(magenta);

	}
	void DrawAlpha(HDC hdc, Vec2 pos, Vec2 size, COLORREF color, BYTE alpha)
	{
		// alphablend: 원래 있던 색을 읽어서 섞는 방식
		HDC alphaDC = GET_SINGLE(Core)->GetAlphaDC();
		::SetPixel(alphaDC, 0, 0, color);
		RECT rt = MakeRect(pos, size);
		//AC_SRC_ALPHA
		BLENDFUNCTION bf = { AC_SRC_OVER, 0, alpha, 0 };
		::AlphaBlend(hdc, rt.left, rt.top, rt.right - rt.left, rt.bottom - rt.top,
			alphaDC, 0, 0, 1, 1, bf);
	}
	void DrawVignette(HDC hdc, const RECT& area, BYTE strength)
	{
		const int width = area.right - area.left;
		const int height = area.bottom - area.top;
		if (hdc == nullptr || width <= 0 || height <= 0 || strength == 0)
			return;

		static const VignetteMask mask(hdc);
		const HDC sourceDC = mask.GetDC();
		if (sourceDC == nullptr)
			return;

		const BLENDFUNCTION blend = { AC_SRC_OVER, 0, strength, AC_SRC_ALPHA };
		::AlphaBlend(hdc, area.left, area.top, width, height,
			sourceDC, 0, 0, VignetteMask::SIZE, VignetteMask::SIZE, blend);
	}

	void DrawTextureAlpha(HDC hdc, const Texture* tex, Vec2 pos, Vec2 size, BYTE alpha)
	{
		if (tex == nullptr)
			return;
		HDC tempDC = GET_SINGLE(Core)->GetTempDC();
		//::PatBlt(tempDC, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, WHITENESS);
		RECT rt = MakeRect(pos, size);
		int w = rt.right - rt.left;
		int h = rt.bottom - rt.top;

		::BitBlt(tempDC, 0, 0, w, h, hdc, rt.left, rt.top, SRCCOPY);

		// 색깔 뺄 수 있게 돼요.
		::TransparentBlt(tempDC, 0, 0, w, h,
			tex->GetTextureDC(), 0, 0, tex->GetWidth(), tex->GetHeight(),
			RGB(255, 0, 255));
		BLENDFUNCTION bf = { AC_SRC_OVER, 0, alpha, 0 };
		//// 알파값 조절
		::AlphaBlend(hdc, rt.left, rt.top, w, h,
			tempDC, 0, 0, w, h, bf);
	}
}
