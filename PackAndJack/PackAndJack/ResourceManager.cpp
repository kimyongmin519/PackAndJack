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
	RegisterFonts();
	return true;
}
void ResourceManager::RegisterBrushes()
{
	m_brushes[(int)BrushType::Pink] = ::CreateSolidBrush(RGB(255, 0, 255));

	LOGBRUSH hollowBrush = {};
	hollowBrush.lbStyle = BS_HOLLOW;
	m_brushes[(int)BrushType::Hollow] = ::CreateBrushIndirect(&hollowBrush);

	m_brushes[(int)BrushType::BGBrush] = ::CreateSolidBrush(RGB(30, 30, 40));
	m_brushes[(int)BrushType::Black] = ::CreateSolidBrush(RGB(0, 0, 0));
	m_brushes[(int)BrushType::TitleBackground] = ::CreateSolidBrush(RGB(245, 210, 0));
	m_brushes[(int)BrushType::Ground] = ::CreateSolidBrush(RGB(30, 30, 30));
}

void ResourceManager::RegisterPens()
{
	m_pens[(int)PenType::Green] = ::CreatePen(PS_SOLID, 1, RGB(0, 255, 0));
	m_pens[(int)PenType::Red] = ::CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
	m_pens[(int)PenType::Black] = ::CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
	m_pens[(int)PenType::White] = ::CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
	m_pens[(int)PenType::GroundOutline] = ::CreatePen(PS_SOLID, 5, RGB(0, 0, 0));
}

void ResourceManager::RegisterFonts()
{
	::AddFontResourceExW(L"Font\\hippy.ttf", FR_PRIVATE, nullptr);

	m_fonts[static_cast<size_t>(FontType::Default)] = ::CreateFontW(-32, 0, 0, 0,
		FW_BOLD, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"히피체");

	m_fonts[static_cast<size_t>(FontType::DefaultSmall)] = ::CreateFontW(-20, 0, 0, 0,
		FW_BOLD, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"히피체");

	m_fonts[static_cast<size_t>(FontType::Description)] = ::CreateFontW(-12, 0, 0, 0,
		FW_BOLD, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"히피체");
}

void ResourceManager::Release()
{
	for (int i = 0; i < (int)PenType::END; ++i)
	{
		::DeleteObject(m_pens[i]);
	}
	for (int i = 0; i < (int)BrushType::END; ++i)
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
	::RemoveFontResourceExW(L"Font\\hippy.ttf", FR_PRIVATE, nullptr);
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
	//타이틀
	LoadTexture(L"Logo", L"Texture\\Logo.bmp");
	LoadTexture(L"LogoBlackWhite", L"Texture\\Title_Only\\Logo_BlackWhite.bmp");
	LoadTexture(L"TitleJackRun", L"Texture\\Title_Only\\Jack_Run.bmp");
	LoadTexture(L"TitlePackRun", L"Texture\\Title_Only\\Pack_Run.bmp");

	//스테이지 씬
	LoadTexture(L"Board", L"Texture\\Board.bmp");
	LoadTexture(L"Jack_Visual", L"Texture\\UI\\Jack_Visual.bmp");
	LoadTexture(L"Pack_Visual", L"Texture\\UI\\Pack_Visual.bmp");
	LoadTexture(L"Post_Store", L"Texture\\UI\\Post_Store.bmp");
	LoadTexture(L"Post_Bank", L"Texture\\UI\\Post_Bank.bmp");

	//인게임 리소스들
	LoadTexture(L"Jack", L"Texture\\Jack_Player.bmp");
	LoadTexture(L"Jack_Collect", L"Texture\\Jack_Player_Collect_Sheet.bmp");
	LoadTexture(L"Flashlight", L"Texture\\Flashlight.bmp");
	LoadTexture(L"Money_Bag", L"Texture\\Money_Bag.bmp");
	LoadTexture(L"Guard", L"Texture\\Guard.bmp");


	//맵 리소스
	LoadTexture(L"Money_Item", L"Texture\\Money_item.bmp");
	LoadTexture(L"Money_Item_Outline", L"Texture\\Money_item_Outline.bmp");
	LoadTexture(L"Ramen_Item", L"Texture\\Ramen_Item.bmp");
	LoadTexture(L"Ramen_Item_Outline", L"Texture\\Ramen_Item_Outline.bmp");
	LoadTexture(L"Snack_Item", L"Texture\\Snack_Item.bmp");
	LoadTexture(L"Snack_Item_Outline", L"Texture\\Snack_Item_Outline.bmp");

	LoadTexture(L"Store_Tileset",L"Texture\\Map\\Store_Map\\Store_Map_Tileset.bmp");
	LoadTexture(L"Bank_Tileset",L"Texture\\Map\\Bank_Map\\Maze_Tileset.bmp");
	
	//UI
	LoadTexture(L"Jack_Icon", L"Texture\\UI\\Jack_Icon.bmp");
	LoadTexture(L"Pack_Icon", L"Texture\\UI\\Pack_Icon.bmp");
	LoadTexture(L"Flashlight_Icon", L"Texture\\UI\\Flashlight_Icon.bmp");
	LoadTexture(L"MoneyBag_Icon", L"Texture\\UI\\MoneyBag_Icon.bmp");
	LoadTexture(L"Rob_Start_Btn", L"Texture\\UI\\Rob_Start_Btn.bmp");
	LoadTexture(L"Retry_Btn", L"Texture\\UI\\Retry_Btn.bmp");
	LoadTexture(L"Stage_Select_Btn", L"Texture\\UI\\Stage_Select_Btn.bmp");
	LoadTexture(L"Arrow", L"Texture\\UI\\Arrow.bmp");
	LoadTexture(L"Settings", L"Texture\\UI\\Settings.bmp");

	//LoadTexture(L"Post_Store_Lock", L"Texture\\UI\\Post_Store_Lock.bmp");

	LoadTexture(L"Star_Fill", L"Texture\\UI\\Star_Fill.bmp");
	LoadTexture(L"Star_Empty", L"Texture\\UI\\Star_Empty.bmp");

	//컷씬
	LoadTexture(L"GameOverCut_1", L"Texture\\CutScene\\GameOverCut_1.bmp");
	LoadTexture(L"GameOverCut_2", L"Texture\\CutScene\\GameOverCut_2.bmp");
	LoadTexture(L"GameOverCut_3", L"Texture\\CutScene\\GameOverCut_3.bmp");

	LoadTexture(L"GameClearCut", L"Texture\\CutScene\\GameClearCut.bmp");

}

void ResourceManager::LoadTexture(const wstring& key, const wstring& path)
{
	fs::path filePath = m_resPath / path;
	auto tex = std::make_unique<Texture>();
	tex->Load(filePath.wstring());
	m_textures[key] = std::move(tex);
}



