#include "pch.h"
#include "Window.h"
#include<memory>
#include<assert.h>
int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    //std::unique_ptr<int> ptr(new int(3));
    //std::unique_ptr<int> ptr2 = std::make_unique<int>();
    //std::unique_ptr<int> ptr3 = std::move(ptr2);
    //int* testptr = ptr3.get();
    //delete testptr;
    //vector<int> v;
    //int a = 0;
    //v.push_back(1);
    //v.push_back(a);
#ifdef _DEBUG
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif 
    //int* ptr = nullptr;
    //assert(ptr);
    Window game;
    game.Run(hInstance, nCmdShow);
    //int* ptr = new int;
    //delete ptr;
    // 깜빡하면 누수가 남
    // 더블 프리
    // 스마트 포인터: 알아서 지워준다.
    // unique_ptr: 한명만 가능한
    // shared_ptr: 여러명
    // weak_ptr  


}
