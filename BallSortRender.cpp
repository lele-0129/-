#include "BallSortApp.h"

// BallSortRender.cpp：根据 BallSortApp 的状态绘制背景、按钮、试管、动画与弹窗。

#include <cmath>
#include <string>

using namespace Gdiplus;

// Class::Func：成员函数在类外定义（声明在 BallSortApp.h 中）。
void BallSortApp::Draw(Graphics& g) {
    // 绘制顺序：背景 -> 标题 -> 按钮 -> 试管 -> 底部文字 -> 胜利弹窗。
    DrawBackground(g);
    DrawHeader(g);
    DrawButtons(g);
    DrawTubes(g);
    DrawFooter(g);
    if (m_won) DrawWinOverlay(g);
}

void BallSortApp::DrawBackground(Graphics& g) {
    RectF whole(0, 0, static_cast<REAL>(m_clientW), static_cast<REAL>(m_clientH));

    // LinearGradientBrush：从左上到右下的深色渐变背景。
    LinearGradientBrush background(whole,
                                   Color(255, 13, 19, 38),
                                   Color(255, 5, 9, 19),
                                   LinearGradientModeForwardDiagonal);
    g.FillRectangle(&background, whole);

    // 两团柔和光晕，让背景不至于太死板。
    SolidBrush glow1(Color(24, 0, 150, 199));
    g.FillEllipse(&glow1, -90, 120, 430, 430);
    SolidBrush glow2(Color(20, 175, 82, 222));
    g.FillEllipse(&glow2, m_clientW - 330, -120, 480, 420);

    // 顶部装饰球呼应参考图里的“彩球边框”。
    const auto& palette = UiDraw::Palette();
    const int decorCount = 18;
    for (int i = 0; i < decorCount; ++i) {
        const REAL x = (i + 0.5f) * m_clientW / decorCount;
        UiDraw::DrawBall(g, x, 27.0f, 18.0f, i % static_cast<int>(palette.size()));
    }
}

// 功能：绘制标题、步数卡片和目标文字；用 RectF 指定每块文字区域。
void BallSortApp::DrawHeader(Graphics& g) {
    UiDraw::DrawLabel(g, L"彩球排序", RectF(54, 56, 420, 64), 40,
                      Color(255, 244, 248, 255), true);
    UiDraw::DrawLabel(g, L"SORT BALL  ·  CLASSIC", RectF(58, 122, 420, 28), 15,
                      Color(185, 170, 190, 220));

    const RectF card(m_clientW - 506, 56, 452, 80);
    UiDraw::FillRounded(g, card, 16,
                        Color(255, 29, 40, 65), Color(255, 17, 24, 43),
                        Color(90, 112, 140, 190));

    UiDraw::DrawLabel(g, L"步数", RectF(card.X + 20, card.Y + 10, 70, 24), 15,
                      Color(190, 180, 200, 230));
    UiDraw::DrawLabel(g, std::to_wstring(m_moves), RectF(card.X + 18, card.Y + 34, 96, 40), 30,
                      Color(255, 255, 214, 92), true);
    UiDraw::DrawLabel(g, L"目标：把同色球整理到同一根试管",
                      RectF(card.X + 124, card.Y + 16, card.Width - 146, 48), 15,
                      Color(220, 220, 232, 245));
}

// const UiDraw::Button&：只读引用，避免复制按钮对象。
void BallSortApp::DrawButton(Graphics& g, const UiDraw::Button& button) {
    RectF rect = button.rect;
    if (m_pressedButton == button.id) rect.Y += 2; // 按下时按钮下沉 2 像素

    const bool hovered = m_hoverButton == button.id;
    Color top;
    Color bottom;
    Color border;
    Color textColor = Color(255, 245, 248, 255);

    if (button.primary) {
        // 条件表达式 ?: 根据鼠标是否悬停选择不同颜色。
        top = hovered ? Color(255, 255, 193, 89) : Color(255, 246, 181, 61);
        bottom = hovered ? Color(255, 232, 141, 35) : Color(255, 216, 118, 26);
        border = Color(255, 255, 224, 150);
        textColor = Color(255, 40, 30, 20);
    } else {
        top = hovered ? Color(255, 55, 72, 103) : Color(255, 41, 54, 80);
        bottom = Color(255, 27, 36, 58);
        border = Color(150, 130, 155, 195);
    }

    UiDraw::FillRounded(g, rect, 12, top, bottom, border);
    UiDraw::DrawLabel(g, button.text, rect, 16, textColor, true,
                      StringAlignmentCenter, StringAlignmentCenter);
}

void BallSortApp::DrawButtons(Graphics& g) {
    // 范围 for：遍历容器；const auto& 表示只读且不复制元素。
    for (const auto& button : m_buttons) {
        if (button.overlayOnly) continue; // 胜利按钮由弹窗自行绘制
        DrawButton(g, button);
    }
}

// 功能：绘制单根试管和管内彩球。数据结构：vector<int> 从管底到管口存放颜色编号。
void BallSortApp::DrawTube(Graphics& g, int index, bool selected, bool validTarget,
                           bool hovered, bool hintSource, bool hintTarget) {
    const RectF& rect = m_tubeRects[index];
    const auto& tube = m_board.Data()[index];

    // 外发光：金色=选中/提示起点，绿色=可倒入/提示目标。
    if (selected || validTarget || hintSource || hintTarget) {
        Color glow = (validTarget || hintTarget) ? Color(190, 80, 235, 140)
                                                 : Color(200, 255, 205, 85);
        Pen pen(glow, 7.0f);
        GraphicsPath glowPath;
        UiDraw::BuildRoundedPath(glowPath,
                                 RectF(rect.X - 3, rect.Y - 3, rect.Width + 6, rect.Height + 6), 16);
        g.DrawPath(&pen, &glowPath);
    }

    // 试管内部：先画深色底，再画球，最后画玻璃边缘。
    UiDraw::FillRounded(g, RectF(rect.X + 5, rect.Y + 10, rect.Width - 10, rect.Height - 16), 13,
                        Color(255, 31, 43, 68), Color(255, 13, 21, 38), Color(0, 0, 0, 0));

    for (int level = 0; level < static_cast<int>(tube.size()); ++level) {
        const PointF center = BallCenter(index, level);
        UiDraw::DrawBall(g, center.X, center.Y, m_ballD, tube[level]);
    }

    GraphicsPath outline;
    UiDraw::BuildRoundedPath(outline, rect, 14);
    Pen glass(hovered ? Color(255, 235, 245, 255) : Color(220, 205, 225, 250), 3.0f);
    g.DrawPath(&glass, &outline);

    // 两小段横线模拟“开口试管”的管沿。
    Pen lip(Color(245, 235, 245, 255), 4.0f);
    g.DrawLine(&lip, rect.X, rect.Y + 9, rect.X + 13, rect.Y + 9);
    g.DrawLine(&lip, rect.GetRight() - 13, rect.Y + 9, rect.GetRight(), rect.Y + 9);

    // 左侧玻璃反光。
    Pen reflection(Color(70, 255, 255, 255), 2.0f);
    g.DrawLine(&reflection, rect.X + 11, rect.Y + 34, rect.X + 11, rect.GetBottom() - 28);

    if (selected) {
        UiDraw::DrawLabel(g, L"▲", RectF(rect.X, rect.Y - 28, rect.Width, 22), 16,
                          Color(255, 255, 210, 90), false,
                          StringAlignmentCenter, StringAlignmentCenter);
    }
}

// 功能：绘制试管面板与一步提示箭头。
// 算法：遍历 vector<RectF> 逐管绘制，再用三次贝塞尔曲线连接提示起点和终点。
void BallSortApp::DrawTubes(Graphics& g) {
    UiDraw::FillRounded(g, RectF(30.0f, 246.0f, m_clientW - 60.0f, 306.0f), 20.0f,
                        Color(235, 24, 34, 55), Color(245, 11, 17, 31), Color(90, 55, 72, 105));

    const bool hintAlive = GetTickCount64() < m_hintUntil;

    for (int i = 0; i < static_cast<int>(m_tubeRects.size()); ++i) {
        const bool selected = i == m_selected;
        const bool hovered = i == m_hoverTube;
        // 提示时只让提示目标管显示绿色；普通选球时才高亮所有合法目标。
        const bool validTarget = hintAlive
            ? (i == m_hintTo)
            : (m_selected >= 0 && i != m_selected && m_board.CanMove(m_selected, i));
        const bool hintSource = hintAlive && i == m_hintFrom;
        const bool hintTarget = hintAlive && i == m_hintTo;
        DrawTube(g, i, selected, validTarget, hovered, hintSource, hintTarget);
    }

    // 画一条从提示起点到提示目标的弧线箭头，只对应当前这一步。
    if (hintAlive && m_hintFrom >= 0 && m_hintTo >= 0 &&
        m_hintFrom < static_cast<int>(m_tubeRects.size()) &&
        m_hintTo < static_cast<int>(m_tubeRects.size())) {
        const RectF& from = m_tubeRects[m_hintFrom];
        const RectF& to = m_tubeRects[m_hintTo];
        const PointF start(from.X + from.Width / 2.0f, from.Y + 6.0f);
        const PointF end(to.X + to.Width / 2.0f, to.Y + 6.0f);
        const PointF control1(start.X, start.Y - 70.0f);
        const PointF control2(end.X, end.Y - 70.0f);

        GraphicsPath arrowPath;
        arrowPath.AddBezier(start, control1, control2, end); // 三次贝塞尔曲线
        // 醒目的红色粗箭头，方便一眼看清这一步的起点和终点。
        Pen arrowPen(Color(255, 255, 60, 60), 4.0f);
        g.DrawPath(&arrowPen, &arrowPath);

        // <cmath> 的 atan2：由方向向量算出箭头角度，再画实心三角箭头。
        const double angle = std::atan2(end.Y - control2.Y, end.X - control2.X);
        const float head = 20.0f;
        const PointF left(end.X - head * static_cast<float>(std::cos(angle - 0.45)),
                          end.Y - head * static_cast<float>(std::sin(angle - 0.45)));
        const PointF right(end.X - head * static_cast<float>(std::cos(angle + 0.45)),
                           end.Y - head * static_cast<float>(std::sin(angle + 0.45)));
        const PointF triangle[] = {end, left, right};
        SolidBrush headBrush(Color(255, 255, 60, 60));
        g.FillPolygon(&headBrush, triangle, 3);
    }

    DrawDragAndAnimation(g);
}

// 功能：绘制拖动时跟随鼠标的球，以及移动成功后的抛物线动画。
// 算法：用进度 t 做线性插值，pow 实现缓出，sin 生成弧线高度。
void BallSortApp::DrawDragAndAnimation(Graphics& g) {
    // 拖动时画一条虚线和跟随鼠标的那一颗球。
    if (m_dragging && m_dragSource >= 0) {
        const RectF& source = m_tubeRects[m_dragSource];
        const PointF start(source.X + source.Width / 2.0f, source.Y + 8.0f);

        Pen dashed(Color(180, 255, 215, 90), 2.0f);
        dashed.SetDashStyle(DashStyleDash);
        g.DrawLine(&dashed, start, m_mousePos);

        const auto& tube = m_board.Data()[m_dragSource];
        if (!tube.empty()) {
            UiDraw::DrawBall(g, m_mousePos.X, m_mousePos.Y, m_ballD * 0.82f, tube.back());
        }
    }

    // 成功移动后的抛物线动画：t 是 0~1 的进度，easeOut 让速度逐渐变慢。
    if (m_animation.balls.empty()) return;

    const ULONGLONG elapsed = GetTickCount64() - m_animation.start;
    for (const auto& ball : m_animation.balls) {
        const double t = (static_cast<double>(elapsed) - ball.delay) / m_animation.duration;
        if (t <= 0.0 || t > 1.0) continue;

        // std::pow：三次缓出曲线，让球先快后慢。
        const double eased = 1.0 - std::pow(1.0 - t, 3.0);
        const REAL x = ball.from.X + (ball.to.X - ball.from.X) * static_cast<REAL>(eased);
        const REAL linearY = ball.from.Y + (ball.to.Y - ball.from.Y) * static_cast<REAL>(eased);
        const REAL arc = static_cast<REAL>(70.0 * std::sin(3.1415926 * t));
        UiDraw::DrawBall(g, x, linearY - arc, m_ballD, ball.color);
    }
}

// 功能：绘制底部状态栏和操作规则说明。
void BallSortApp::DrawFooter(Graphics& g) {
    UiDraw::FillRounded(g, RectF(54.0f, m_clientH - 126.0f, m_clientW - 108.0f, 50.0f), 14.0f,
                        Color(255, 20, 29, 49), Color(255, 11, 17, 31), Color(90, 65, 82, 120));
    UiDraw::DrawLabel(g, m_status,
                      RectF(74.0f, m_clientH - 122.0f, m_clientW - 148.0f, 42.0f), 16.0f,
                      Color(255, 220, 230, 245), false,
                      StringAlignmentCenter, StringAlignmentCenter);

    UiDraw::DrawLabel(g,
                      L"规则：每次只移动 1 颗球，目标管未满即可。点击起点试管 → 点击目标试管，也可按住拖动。快捷键：Ctrl+Z 撤销 / R 重开 / H 提示",
                      RectF(54.0f, m_clientH - 66.0f, m_clientW - 108.0f, 34.0f), 14.0f,
                      Color(175, 160, 180, 210), false,
                      StringAlignmentCenter, StringAlignmentCenter);
}

// 功能：胜利时绘制半透明遮罩、装饰球、文案和“再来一局”按钮。
void BallSortApp::DrawWinOverlay(Graphics& g) {
    RectF whole(0, 0, static_cast<REAL>(m_clientW), static_cast<REAL>(m_clientH));
    SolidBrush shade(Color(165, 3, 6, 15));
    g.FillRectangle(&shade, whole);

    const RectF panel(m_clientW / 2.0f - 235.0f, m_clientH / 2.0f - 150.0f, 470.0f, 300.0f);
    UiDraw::FillRounded(g, panel, 24.0f,
                        Color(255, 34, 47, 76), Color(255, 15, 22, 41),
                        Color(180, 255, 214, 100));

    const auto& palette = UiDraw::Palette();
    for (int i = 0; i < 7; ++i) {
        UiDraw::DrawBall(g, panel.X + 70.0f + i * 55.0f, panel.Y + 40.0f, 22.0f,
                         i % static_cast<int>(palette.size()));
    }

    UiDraw::DrawLabel(g, L"挑战成功！",
                      RectF(panel.X, panel.Y + 66.0f, panel.Width, 62.0f), 36.0f,
                      Color(255, 255, 232, 150), true,
                      StringAlignmentCenter, StringAlignmentCenter);
    UiDraw::DrawLabel(g, L"共用了 " + std::to_wstring(m_moves) + L" 步，所有彩球都已归位。",
                      RectF(panel.X + 30.0f, panel.Y + 136.0f, panel.Width - 60.0f, 40.0f), 17.0f,
                      Color(235, 230, 240, 250), false,
                      StringAlignmentCenter, StringAlignmentCenter);

    for (const auto& button : m_buttons) {
        if (button.overlayOnly) DrawButton(g, button);
    }
}
