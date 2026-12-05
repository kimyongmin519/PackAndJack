#include "pch.h"
#include "ResourceManager.h"

bool ResourceManager::Init()
{
	wchar_t pathBuf[MAX_PATH] = {};
	GetModuleFileName(nullptr, pathBuf, MAX_PATH);
	fs::path parentPath = fs::path(pathBuf).parent_path();
	m_resPath = parentPath.parent_path() / L"build" / L"Resource";
	if (!fs::exists(m_resPath))
			return false;
	RegisterTextures();
	RegisterBrushes();
	RegisterPens();
	return true;
}
void ResourceManager::RegisterBrushes()
{
	m_brushes[(int)BrushType::Pink] = ::CreateSolidBrush(RGB(255, 0, 255));
	m_brushes[(int)BrushType::Hollow] = (HBRUSH)::GetStockObject(HOLLOW_BRUSH);
	m_brushes[(int)BrushType::BGBrush] = ::CreateSolidBrush(RGB(30, 30, 40));
}

void ResourceManager::RegisterPens()
{
	m_pens[(int)PenType::Green] = ::CreatePen(PS_SOLID, 1, RGB(0, 255, 0));
	m_pens[(int)PenType::Red] = ::CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
	m_pens[(int)PenType::Black] = ::CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
	m_pens[(int)PenType::White] = ::CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
}

void ResourceManager::RegisterFonts()
{
	//쓸 폰트들 여기서 정의
}

void ResourceManager::Release()
{
	for (int i = 0; i < (int)PenType::END; ++i)
	{
		::DeleteObject(m_pens[i]);
	}
	for (int i = 1; i < (int)BrushType::END; ++i)
	{
		::DeleteObject(m_brushes[i]);
	}
	for (HFONT& font : m_fonts)
	{
		if (font != nullptr)
		{
			::DeleteObject(font);
			font = nullptr;
		}
	}

	m_textures.clear();
}

Texture* ResourceManager::GetTexture(const wstring& key) const
{
	auto iter = m_textures.find(key);
	if (iter == m_textures.end())
		return nullptr;
	return iter->second.get();
}

void ResourceManager::RegisterTextures()
{
	//여기다가 불러올 리소스 넣기
	LoadTexture(L"Logo", L"Texture\\Logo.bmp");

	//에이전트 리소스들
	LoadTexture(L"Jack", L"Texture\\Jack_Player.bmp");
	LoadTexture(L"Test_Map", L"Texture\\Test_Map.bmp");

	//맵 리소스
	LoadTexture(L"TutorialTileset",L"Texture\\Map\\Tutorial_Map\\Tutorial_Map_Tileset.bmp");
}

void ResourceManager::LoadTexture(const wstring& key, const wstring& path)
{
	fs::path filePath = m_resPath / path;
	auto tex = std::make_unique<Texture>();
	tex->Load(filePath.wstring());
	m_textures[key] = std::move(tex);
}



