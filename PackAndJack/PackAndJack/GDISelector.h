#pragma once
class GDISelector
{
public:
	GDISelector(HDC hdc, PenType pen);
	GDISelector(HDC hdc, BrushType brush);
	GDISelector(HDC hdc, FontType font);
	GDISelector(const GDISelector&) = delete;              // 복사하면 두 번 되돌린다
	GDISelector& operator=(const GDISelector&) = delete;
	~GDISelector();
private:
	HDC		m_hDC;
	HPEN	m_hDefaultPen;
	HBRUSH	m_hDefaultBrush;
	HFONT   m_hDefaultFont;
};
