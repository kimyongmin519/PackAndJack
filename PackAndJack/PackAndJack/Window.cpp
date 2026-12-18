#include "pch.h"
#include "Window.h"
#include "Resource.h"
#include "Core.h"
#include "Defines.h"
#include "SubWindowManager.h"
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

Window::Window()
    : m_hInst(nullptr)
    , m_hWnd(nullptr)
{
}

Window::~Window()
{
}

int Window::Run(HINSTANCE hInstance, int nCmdShow)
{
    // window세팅

    m_hInst = hInstance;
    MyRegisterClass();
    Create();
    Show(nCmdShow);

    if (!GET_SINGLE(Core)->Init(m_hWnd,m_hCctvWnd))
    {
        ::MessageBoxW(
            m_hWnd, L"초기화 실패", L"ERROR", MB_OK);

        return -1;
    }

    if (!GET_SINGLE(SubWindowManager)->Init(m_hInst, m_hWnd, CLASS_NAME))
    {
        ::MessageBoxW(
            m_hWnd, L"서브창 초기화 실패", L"ERROR", MB_OK);

        GET_SINGLE(Core)->CleanUp();
        return -1;
    }

    // window(메시지 o), core(메시지 x)
    return MessageLoop();
}

ATOM Window::MyRegisterClass()
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = Window::WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = m_hInst;
    wcex.hIcon = LoadIcon(m_hInst, MAKEINTRESOURCE(IDC_PACKANDJACK));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = ::CreateSolidBrush(RGB(255, 255, 255));
    wcex.lpszMenuName = nullptr;
    wcex.lpszClassName = CLASS_NAME;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    ATOM result = ::RegisterClassExW(&wcex);
    if (result == 0)
        ::DeleteObject(wcex.hbrBackground);
    return result;
}

void Window::Create()
{
    // 중앙 띄우기
    // 창 조절
    DWORD style = WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX
        & ~WS_SIZEBOX & ~WS_THICKFRAME & ~WS_CAPTION;

    RECT windowRt = { 0,0, WINDOW_WIDTH * SCALE, WINDOW_HEIGHT * SCALE };
    ::AdjustWindowRect(&windowRt, style, false);
    int winW = windowRt.right - windowRt.left;
    int winH = windowRt.bottom - windowRt.top;

    int windowPosX = (::GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int windowPosY = (::GetSystemMetrics(SM_CYSCREEN) - winH) / 3;
    m_hWnd = ::CreateWindowW(CLASS_NAME, TITLE_NAME, style,
        windowPosX, windowPosY, winW, winH,
        nullptr, nullptr, m_hInst, nullptr);

    //CCTV
    m_hCctvWnd = ::CreateWindowExW(
        WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,CLASS_NAME, L"CCTV",
        WS_POPUP | WS_CAPTION,0, 0,CCTV_WIDTH, CCTV_HEIGHT,
        m_hWnd,nullptr,m_hInst,nullptr);
}

void Window::UpdateSideWindowPositions()
{
    if (!m_hFovWnd || !m_hRightWnd)
        return;

    RECT mainRect = {};
    ::GetWindowRect(m_hWnd, &mainRect);

    ::SetWindowPos(
        m_hFovWnd, nullptr,
        mainRect.left - LEFT_SUBWINDOW_WIDTH - SIDE_SUBWINDOW_GAP,
        mainRect.top,
        0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

    ::SetWindowPos(
        m_hRightWnd, nullptr,
        mainRect.right + SIDE_SUBWINDOW_GAP,
        mainRect.top,
        0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void Window::Show(int nCmdShow)
{
    ::ShowWindow(m_hWnd, nCmdShow);
}


int Window::MessageLoop()
{
    MSG msg = {};
    while (true)
    {
        // 메시지가 있으면
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (WM_QUIT == msg.message)
                break;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        // 메시지가 없으면
        else
        {
            // Core야 메시지가 없으면 너가 게임 돌려
            GET_SINGLE(Core)->GameLoop();
        }
    }
    GET_SINGLE(Core)->CleanUp();
    return (int)msg.wParam;
}

LRESULT Window::WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        //case WM_MOUSEHWHEEL:
        //    break;
    case WM_MOUSEWHEEL:
        m_wheelDelta += GET_WHEEL_DELTA_WPARAM(wParam);
        break;
    case WM_SYSCOMMAND:
        if (hWnd == GET_SINGLE(Core)->GetHwnd() && (wParam & 0xFFF0) == SC_MOVE)
            return 0;

        return ::DefWindowProc(hWnd, message, wParam, lParam);
    case WM_MOVE:
        //UpdateSideWindowPositions();
        break;
    case WM_CLOSE:
        if (hWnd == GET_SINGLE(SubWindowManager)->GetWindow(SubWindowType::SettingsPanel))
        {
            GET_SINGLE(SubWindowManager)->CloseSettingsPanel();
            return 0;
        }
        return ::DefWindowProc(hWnd, message, wParam, lParam);
    case WM_DESTROY:
        if (hWnd == GET_SINGLE(Core)->GetHwnd()) //메인 창일 때만 종료
            ::PostQuitMessage(0);
        break;
    default:
        return ::DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}
