#pragma once

// UiDraw.h：声明可复用的 GDI+ 绘图工具函数，以及按钮、飞行动画等界面数据结构。

#ifndef NOMINMAX
#define NOMINMAX // 预处理宏：阻止 windows.h 定义 min/max 宏，避免和 std::min 冲突
#endif

#include <windows.h>  // 必须先包含，gdiplus.h 依赖其中的 Windows 类型
#include <gdiplus.h>

#include <string>
#include <vector>

// namespace（命名空间）：把绘图函数和游戏主逻辑隔开，避免重名。
namespace UiDraw {

// struct（结构体）：只是简单的数据集合；= 0 / = false 是成员默认初值。
// 一个界面按钮。id 用来区分按钮功能，rect 是它在窗口中的位置。
struct Button {
    int id = 0;
    Gdiplus::RectF rect;
    std::wstring text;
    bool primary = false;     // 主按钮用金黄色，普通按钮用深蓝色
    bool overlayOnly = false; // true 表示只在胜利弹窗里显示
};

// struct：描述一颗正在飞行的球，记录颜色、起点、终点和延迟。
struct FlyingBall {
    int color = 0;
    Gdiplus::PointF from;
    Gdiplus::PointF to;
    int delay = 0; // 多颗球依次飞出时的时间差（当前规则下只有 1 颗）
};

// 一次飞行动画的数据。
// std::vector<FlyingBall>：动态数组，球的个数在运行时决定。
struct Animation {
    std::vector<FlyingBall> balls;
    ULONGLONG start = 0; // 动画开始时间，来自 GetTickCount64()
    int duration = 280;  // 动画持续时间（毫秒）
};

// 最多 8 种颜色：红、黄、蓝、绿、紫、黑、橙、青。
// 简单/中等只使用前 5/6 种，困难使用全部 8 种。
// const 引用返回值：把内部颜色表借出去，不允许调用者修改。
const std::vector<COLORREF>& Palette();

// 颜色编号 -> 中文名称，用于提示文案。
const wchar_t* ColorName(int colorIndex);

// 把颜色变亮/变暗，用来画球的渐变和高光。
Gdiplus::Color Lighten(COLORREF color, int amount = 55);
Gdiplus::Color Darken(COLORREF color, double factor = 0.58);

// 构造一个圆角矩形路径；GraphicsPath& 是输出参数（拷贝构造受保护，不能按值返回），
// const RectF& 是只读引用，避免复制矩形。
void BuildRoundedPath(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& rect,
                      Gdiplus::REAL radius);

// 填充一个圆角矩形，并画边框。
void FillRounded(Gdiplus::Graphics& g, Gdiplus::RectF rect, Gdiplus::REAL radius,
                 Gdiplus::Color top, Gdiplus::Color bottom, Gdiplus::Color border);

// 统一的文字绘制函数。命名为 DrawLabel 是为了避开 windows.h 里的 DrawText 宏。
// 默认参数（= false 等）：调用时可以省略后面几个参数。
void DrawLabel(Gdiplus::Graphics& g, const std::wstring& text, Gdiplus::RectF rect,
               Gdiplus::REAL size, Gdiplus::Color color, bool bold = false,
               Gdiplus::StringAlignment hAlign = Gdiplus::StringAlignmentNear,
               Gdiplus::StringAlignment vAlign = Gdiplus::StringAlignmentCenter);

// 画一颗有立体感的彩球：径向渐变 + 描边 + 高光。
// REAL 是 GDI+ 对 float 的别名，用来表示像素坐标。
void DrawBall(Gdiplus::Graphics& g, Gdiplus::REAL cx, Gdiplus::REAL cy,
              Gdiplus::REAL diameter, int colorIndex);

} // namespace UiDraw
