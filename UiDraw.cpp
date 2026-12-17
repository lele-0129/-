#include "UiDraw.h"

// UiDraw.cpp：实现颜色表、圆角矩形、文字与彩球的具体绘制效果。

#include <algorithm>
#include <memory>

// using namespace：让本文件可以直接写 Color、RectF 等短名字。
using namespace Gdiplus;

namespace UiDraw {

// 返回 const 引用：不复制颜色表，也不允许外部修改。
const std::vector<COLORREF>& Palette() {
    // RGB 宏生成 COLORREF（Windows 表示颜色的 32 位整数）。
    // static 局部变量：只构造一次，之后每次调用都复用同一张表。
    static const std::vector<COLORREF> colors = {
        RGB(235, 45, 48),   // 0 红
        RGB(255, 204, 0),   // 1 黄
        RGB(30, 120, 255),  // 2 蓝
        RGB(40, 190, 80),   // 3 绿
        RGB(165, 80, 220),  // 4 紫
        RGB(40, 40, 46),    // 5 黑
        RGB(255, 140, 30),  // 6 橙（困难难度使用）
        RGB(0, 205, 200)    // 7 青（困难难度使用）
    };
    return colors;
}

// 功能：把颜色编号转成中文名，供提示文字使用。
// const wchar_t*：指向宽字符串常量的指针；返回值不需要被修改。
const wchar_t* ColorName(int colorIndex) {
    static const wchar_t* names[] = { // 静态数组存中文名，颜色编号当数组下标
        L"红", L"黄", L"蓝", L"绿", L"紫", L"黑", L"橙", L"青"
    };
    const int count = static_cast<int>(Palette().size());
    return names[colorIndex % count]; // 取模防止越界
}

// Lighten：把颜色三个分量各提亮 amount，用于球的渐变和高光。
Color Lighten(COLORREF color, int amount) {
    // GetRValue/GetGValue/GetBValue 从 COLORREF 中拆出三个颜色分量。
    // std::min 保证加上高光后不超过 255。
    return Color(255,
                 static_cast<BYTE>(std::min(255, GetRValue(color) + amount)),
                 static_cast<BYTE>(std::min(255, GetGValue(color) + amount)),
                 static_cast<BYTE>(std::min(255, GetBValue(color) + amount)));
}

// 算法：把颜色三个分量各乘以系数，再转成 BYTE（0~255），得到变暗的颜色。
Color Darken(COLORREF color, double factor) {
    return Color(255,
                 static_cast<BYTE>(GetRValue(color) * factor),
                 static_cast<BYTE>(GetGValue(color) * factor),
                 static_cast<BYTE>(GetBValue(color) * factor));
}

// 引用输出参数 path：就地填充路径对象，避免拷贝。
void BuildRoundedPath(GraphicsPath& path, const RectF& rect, REAL radius) {
    path.Reset();

    // 当前 Windows SDK 的 RectF 没有 Right/Bottom 字段，只有 GetRight()/GetBottom()。
    const REAL right = rect.GetRight();
    const REAL bottom = rect.GetBottom();

    // 圆角半径不能超过矩形宽高的一半，否则画出来会变形。
    radius = std::min(radius, rect.Width / 2.0f);
    radius = std::min(radius, rect.Height / 2.0f);

    // 依次画：上边 -> 右上弧 -> 右边 -> 右下弧 -> 下边 -> 左下弧 -> 左边 -> 左上弧。
    path.AddLine(rect.X + radius, rect.Y, right - radius, rect.Y);
    path.AddArc(right - 2 * radius, rect.Y, 2 * radius, 2 * radius, 270, 90);
    path.AddLine(right, rect.Y + radius, right, bottom - radius);
    path.AddArc(right - 2 * radius, bottom - 2 * radius, 2 * radius, 2 * radius, 0, 90);
    path.AddLine(right - radius, bottom, rect.X + radius, bottom);
    path.AddArc(rect.X, bottom - 2 * radius, 2 * radius, 2 * radius, 90, 90);
    path.AddLine(rect.X, bottom - radius, rect.X, rect.Y + radius);
    path.AddArc(rect.X, rect.Y, 2 * radius, 2 * radius, 180, 90);
    path.CloseFigure();
}

// 值传递的 RectF/Color 都是小对象，复制代价很低。
void FillRounded(Graphics& g, RectF rect, REAL radius, Color top, Color bottom, Color border) {
    GraphicsPath path;
    BuildRoundedPath(path, rect, radius);

    // LinearGradientBrush：线性渐变画刷，让面板有从上到下的明暗变化。
    LinearGradientBrush brush(rect, top, bottom, LinearGradientModeVertical);
    g.FillPath(&brush, &path);

    if (border.GetA() > 0) {
        Pen pen(border, 1.0f);
        g.DrawPath(&pen, &path);
    }
}

void DrawLabel(Graphics& g, const std::wstring& text, RectF rect, REAL size, Color color,
               bool bold, StringAlignment hAlign, StringAlignment vAlign) {
    // unique_ptr 智能指针：函数结束时自动 delete FontFamily，无需手动释放（RAII）。
    std::unique_ptr<FontFamily> family(new FontFamily(L"Microsoft YaHei"));
    if (!family->IsAvailable()) family.reset(new FontFamily(L"SimHei"));
    if (!family->IsAvailable()) family.reset(new FontFamily(L"Arial"));

    Font font(family.get(), size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
    StringFormat format;
    format.SetAlignment(hAlign);       // 水平对齐
    format.SetLineAlignment(vAlign);   // 垂直对齐

    SolidBrush brush(color);
    // static_cast<INT>(text.size()) 是宽字符个数，GDI+ 需要显式长度。
    g.DrawString(text.c_str(), static_cast<INT>(text.size()), &font, rect, &format, &brush);
}

// 组合多个 GDI+ 对象：路径、渐变画刷、画笔都靠作用域自动析构。
void DrawBall(Graphics& g, REAL cx, REAL cy, REAL diameter, int colorIndex) {
    const auto& palette = Palette();
    const COLORREF base = palette[colorIndex % static_cast<int>(palette.size())];
    const REAL r = diameter / 2.0f;

    GraphicsPath path;
    path.AddEllipse(cx - r, cy - r, diameter, diameter);

    // PathGradientBrush：路径渐变，从中心亮色过渡到边缘暗色，产生球体质感。
    PathGradientBrush brush(&path);
    brush.SetCenterPoint(PointF(cx - r * 0.18f, cy - r * 0.22f));
    brush.SetCenterColor(Lighten(base, 70));
    Color surround = Darken(base, 0.62);
    INT count = 1;
    brush.SetSurroundColors(&surround, &count);
    g.FillPath(&brush, &path);

    Pen edge(Color(130, 255, 255, 255), 1.0f);
    g.DrawPath(&edge, &path);

    // 两个半透明白色椭圆模拟玻璃高光。
    SolidBrush highlight(Color(150, 255, 255, 255));
    g.FillEllipse(&highlight, RectF(cx - r * 0.50f, cy - r * 0.60f, r * 0.60f, r * 0.30f));
    SolidBrush sparkle(Color(220, 255, 255, 255));
    g.FillEllipse(&sparkle, RectF(cx - r * 0.20f, cy - r * 0.64f, r * 0.14f, r * 0.14f));
}

} // namespace UiDraw
