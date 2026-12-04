#pragma once
#include "Texture.h"
class ResourceManager
{
	DECLARE_SINGLE(ResourceManager);
public:
	bool Init();
	void Release();
public:
	const fs::path& GetResPath() const { return m_resPath; }
	Texture* GetTexture(const wstring& key) const;
	HBRUSH GetBrush(BrushType type) const { return m_brushes[(int)type]; }
	HPEN GetPen(PenType type) const { return m_pens[(int)type]; }
public:
public:
	HFONT GetFont(FontType type) const
	{
		return m_fonts[static_cast<size_t>(type)];
	}
private:
	void RegisterTextures();
	void LoadTexture(const wstring& key, const wstring& path);
	void RegisterBrushes();
	void RegisterPens();
	void RegisterFonts();

private:
	HPEN m_pens[(int)PenType::END] = {};
	HBRUSH m_brushes[(int)BrushType::END] = {};
	HFONT m_fonts[static_cast<size_t>(FontType::END)] = {};
	fs::path m_resPath;
	std::unordered_map<wstring, std::unique_ptr<Texture>> m_textures;
};

