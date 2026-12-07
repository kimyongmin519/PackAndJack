#include "pch.h"
#include "GDISelector.h"
#include "ResourceManager.h"
GDISelector::GDISelector(HDC hdc, PenType pen)
	: m_hDC(hdc)
	, m_hDefaultBrush(nullptr)
	, m_hDefaultPen(nullptr)
	, m_hDefaultFont(nullptr)
{
	HPEN hColorPen = GET_SINGLE(ResourceManager)->GetPen(pen);
	m_hDefaultPen = static_cast<HPEN>(::SelectObject(hdc, hColorPen));
}

GDISelector::GDISelector(HDC hdc, BrushType brush)
	: m_hDC(hdc)
	, m_hDefaultBrush(nullptr)
	, m_hDefaultPen(nullptr)
	, m_hDefaultFont(nullptr)
{
	HBRUSH hColorBrush = GET_SINGLE(ResourceManager)->GetBrush(brush);
	m_hDefaultBrush = static_cast<HBRUSH>(::SelectObject(hdc, hColorBrush));
}

GDISelector::GDISelector(HDC hdc, FontType font)
	: m_hDC(hdc), m_hDefaultBrush(nullptr)
	, m_hDefaultPen(nullptr)
	, m_hDefaultFont(nullptr)
{
	HFONT hfont = GET_SINGLE(ResourceManager)->GetFont(font);
	m_hDefaultFont = static_cast<HFONT>(::SelectObject(hdc, hfont));
	::SetBkMode(hdc, TRANSPARENT);
}

GDISelector::~GDISelector()
{
	if (m_hDefaultPen != nullptr)
		::SelectObject(m_hDC, m_hDefaultPen);
	if (m_hDefaultBrush != nullptr)
		::SelectObject(m_hDC, m_hDefaultBrush);
	if (m_hDefaultFont != nullptr)
		::SelectObject(m_hDC, m_hDefaultFont);
}

