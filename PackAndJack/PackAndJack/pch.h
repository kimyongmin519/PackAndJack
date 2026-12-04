#pragma once
// 표준 헤더
#define NOMINMAX
#include "framework.h"
#include<vector>
#include<map>
#include<set>
#include<list>
#include<unordered_map>
#include<unordered_set>
#include<string>
#include<cmath>
#include<algorithm>
#include<ctime>
#include<type_traits>
#include<format>
#include<numbers>
#include<crtdbg.h>
#include<filesystem>
#include<functional>
namespace fs = std::filesystem;

#ifdef _DEBUG
#define new new(_NORMAL_BLOCK, __FILE__, __LINE__)
#endif // _DEBUG

// 디버깅용 콘솔창
#ifdef _DEBUG
#ifdef UNICODE
#pragma comment(linker, "/entry:wWinMainCRTStartup /subsystem:console")
#else
#pragma comment(linker, "/entry:WinMainCRTStartup /subsystem:console")
#endif
#endif
#include<iostream>
using std::cout;
using std::endl;

// 각종 using
using std::vector;
using std::list;
using std::map;
using std::wstring;

// 99. Headers(My Header)
#include "Defines.h"
#include "Vec2.h"
#include "Utils.h"
#include "Time.h"
#include "Input.h"
#include "Enums.h"
#include "GDISelector.h"

// 정적 라이브러리
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "Msimg32.lib")
