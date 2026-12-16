// main.cpp：程序入口，初始化 GDI+ 后创建应用主窗口并进入消息循环。

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <gdiplus.h>

#include "BallSortApp.h"

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

// wWinMain：Windows GUI 程序的宽字符入口函数，不会弹出控制台。
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    GdiplusStartupInput startupInput;
    ULONG_PTR gdiplusToken = 0;

    // GDI+ 必须先初始化，后面才能使用 Graphics / Font / Brush 等绘图对象。
    if (GdiplusStartup(&gdiplusToken, &startupInput, nullptr) != Ok) {
        MessageBoxW(nullptr, L"GDI+ 初始化失败，程序无法启动。", L"彩球排序", MB_ICONERROR);
        return 0;
    }

    int result = 0;
    {
        // 栈上创建对象；大括号限制生命周期，离开作用域时自动析构，保证先析构再关闭 GDI+。
        BallSortApp app(instance);
        result = app.Run(showCommand);
    }

    // 与 GdiplusStartup 成对出现，释放 GDI+ 资源。
    GdiplusShutdown(gdiplusToken);
    return result;
}
