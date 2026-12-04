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
	m_hDefaultPen = (HPEN)::SelectObject(hdc, hColorPen);
}

GDISelector::GDISelector(HDC hdc, BrushType brush)
	: m_hDC(hdc)
	, m_hDefaultBrush(nullptr)
	, m_hDefaultPen(nullptr)
	, m_hDefaultFont(nullptr)
{
	HBRUSH hColorBrush = GET_SINGLE(ResourceManager)->GetBrush(brush);
	m_hDefaultBrush = (HBRUSH)::SelectObject(hdc, hColorBrush);
}

GDISelector::GDISelector(HDC hdc, FontType font)
	: m_hDC(hdc)
	, m_hDefaultBrush(nullptr)
	, m_hDefaultPen(nullptr)
	, m_hDefaultFont(nullptr)
{
	HFONT hfont = GET_SINGLE(ResourceManager)->GetFont(font);
	m_hDefaultFont = (HFONT)::SelectObject(hdc, hfont);
	::SetBkMode(hdc, TRANSPARENT);
}

GDISelector::~GDISelector()
{
	::SelectObject(m_hDC, m_hDefaultPen);
	::SelectObject(m_hDC, m_hDefaultBrush);
	::SelectObject(m_hDC, m_hDefaultFont);
}

