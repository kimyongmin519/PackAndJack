#pragma once
#define SAFE_DELETE(ptr) if(ptr !=nullptr) {delete ptr; ptr= nullptr;}
#define GET_SINGLE(className) className::GetInst()
#define DECLARE_SINGLE(className)					\
private:											\
	className()=default;							\
public:												\
	className(const className&) = delete;			\
	className& operator=(const className&) = delete;\
public:												\
	static className* GetInst()						\
	{												\
		static className inst;						\
		return &inst;								\
	}

#define fDT Time::GetDT()
#define GET_KEY(key) Input::GetKey(key)
#define GET_KEYDOWN(key) Input::GetKeyDown(key)
#define GET_KEYUP(key) Input::GetKeyUp(key)

inline const wchar_t* TITLE_NAME = L"PackAndJack!";
constexpr int SUB_WIDTH = 300;
constexpr int SUB_GAP = 100;
constexpr int MAIN_OFFSET = SUB_WIDTH + SUB_GAP;

//constexpr int WINDOW_WIDTH = 1280;
//constexpr int WINDOW_HEIGHT = 720;

constexpr int TILE = 32;
constexpr int WINDOW_WIDTH = TILE * 40;
constexpr int WINDOW_HEIGHT = WINDOW_WIDTH * 9 / 16;
constexpr int SCALE = 1;
constexpr float FIXED_DT = 1.f / 60.f;

//보조창
constexpr int LEFT_SUBWINDOW_WIDTH = TILE * 5;
constexpr int LEFT_SUBWINDOW_HEIGHT = TILE * 5;
constexpr int RIGHT_SUBWINDOW_WIDTH = TILE * 5;
constexpr int RIGHT_SUBWINDOW_HEIGHT = TILE * 5;
constexpr int SIDE_SUBWINDOW_GAP = 10;

constexpr int CCTV_WIDTH = 480;
constexpr int CCTV_HEIGHT = 300;
constexpr int CCTV_BATTERY_HEIGHT = 25;

//스테이지들 세팅값들
constexpr float MAP_WIDTH = 1344.f;
constexpr float MAP_HEIGHT = 832.f;