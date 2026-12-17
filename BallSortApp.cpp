#include "BallSortApp.h"

// BallSortApp.cpp：实现窗口创建、消息循环、鼠标键盘交互与游戏动作。

#include <windowsx.h> // GET_X_LPARAM / GET_Y_LPARAM

#include <algorithm>
#include <ctime>
#include <random>
#include <string>
#include <utility>

// using namespace：本文件可直接用 Graphics、RectF 以及配置常量。
using namespace Gdiplus;
using namespace BallSortAppConfig;

// constexpr：两处都要用同一组窗口样式位标志，提取成常量避免重复书写。
constexpr DWORD kWindowStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

// 构造函数初始化列表：对象创建时就初始化成员，比在函数体内赋值更早。
BallSortApp::BallSortApp(HINSTANCE instance)
    : m_instance(instance),
      // 用当前时间 ^ 硬件随机种子初始化随机数引擎，保证每局不同。
      m_rng(static_cast<unsigned>(std::time(nullptr)) ^ std::random_device{}()) {
    m_clientW = kWindowW;
    m_clientH = kWindowH;
    // 默认进入“简单”难度：5 色 + 1 空管，共 6 根试管。
    NewGame(BallSort::Difficulty::Simple);
}

int BallSortApp::Run(int showCommand) {
    // 高 DPI 下让窗口按物理像素绘制，避免彩球和文字发虚。
    SetProcessDPIAware();

    // = {}：值初始化，把结构体所有字段清零。
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    // 函数指针：把静态回调函数交给 Win32。
    wc.lpfnWndProc = &BallSortApp::WndProc; // 注册消息回调
    wc.hInstance = m_instance;
    wc.hIcon = LoadIconW(m_instance, MAKEINTRESOURCEW(kAppIconId));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = L"BallSortDesktopApp";

    if (!RegisterClassExW(&wc)) {
        MessageBoxW(nullptr, L"窗口类注册失败，程序无法启动。", L"彩球排序", MB_ICONERROR);
        return 0;
    }

    const DWORD style = kWindowStyle;
    RECT windowRect{0, 0, kWindowW, kWindowH};
    AdjustWindowRectEx(&windowRect, style, FALSE, 0);

    // CreateWindowEx 的最后一个参数 this 会在 WM_NCCREATE 中取回。
    m_hwnd = CreateWindowExW(0, wc.lpszClassName, L"彩球排序 - Sort Ball", style,
                             CW_USEDEFAULT, CW_USEDEFAULT,
                             windowRect.right - windowRect.left,
                             windowRect.bottom - windowRect.top,
                             nullptr, nullptr, m_instance, this);
    if (!m_hwnd) {
        MessageBoxW(nullptr, L"窗口创建失败，程序无法启动。", L"彩球排序", MB_ICONERROR);
        return 0;
    }

    ShowWindow(m_hwnd, showCommand);
    UpdateWindow(m_hwnd);

    // 标准 Win32 消息循环：取消息 -> 翻译键盘消息 -> 分发给 WndProc。
    // 局部对象：离开作用域自动释放（RAII 思想）。
    MSG message = {};
    while (GetMessageW(&message, nullptr, 0, 0)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}

// static 回调 + GWLP_USERDATA：把 hwnd 映射回对应的 C++ 对象。
LRESULT CALLBACK BallSortApp::WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    BallSortApp* app = nullptr;

    if (message == WM_NCCREATE) {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        app = static_cast<BallSortApp*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
        if (app) app->m_hwnd = hwnd;
    } else {
        app = reinterpret_cast<BallSortApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (app) return app->HandleMessage(hwnd, message, wParam, lParam);
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

// switch：按 WM_* 消息类型分发到对应处理函数。
LRESULT BallSortApp::HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_ERASEBKGND:
        return 1; // 全部在 WM_PAINT 中双缓冲绘制，避免闪烁。

    case WM_GETMINMAXINFO: {
        auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
        RECT minimum{0, 0, 900, 620};
        AdjustWindowRectEx(&minimum, kWindowStyle, FALSE, 0);
        info->ptMinTrackSize.x = minimum.right - minimum.left;
        info->ptMinTrackSize.y = minimum.bottom - minimum.top;
        return 0;
    }

    case WM_SIZE: // 窗口尺寸变化：重算试管和按钮的位置
        OnSize(LOWORD(lParam), HIWORD(lParam));
        return 0;

    case WM_PAINT: // 系统要求重绘：使用双缓冲绘制整个界面
        OnPaint();
        return 0;

    case WM_LBUTTONDOWN: // 左键按下：选球或触发按钮
        OnLButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case WM_MOUSEMOVE: // 鼠标移动：更新悬停高亮和拖动位置
        OnMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case WM_LBUTTONUP: // 左键松开：完成按钮点击或拖动放置
        OnLButtonUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case WM_KEYDOWN: // 键盘按下：处理快捷键
        OnKeyDown(wParam);
        return 0;

    case WM_TIMER: // 定时器：推进飞行动画
        OnTimer(wParam);
        return 0;

    case WM_DESTROY: // 窗口关闭：停止定时器并退出消息循环
        KillTimer(hwnd, kAnimTimer);
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

// 功能：窗口尺寸变化时保存客户区大小、重算布局，并标记需要重绘。
void BallSortApp::OnSize(int width, int height) {
    if (width <= 0 || height <= 0) return;
    m_clientW = width;
    m_clientH = height;
    ComputeLayout();
    InvalidateRect(m_hwnd, nullptr, FALSE); // 标记需要重画
}

// 功能：按窗口宽度给每根试管计算矩形位置。
// 算法：先均匀分配间距；间距不足 12 像素时缩窄试管，最后整体居中。
// 数据结构：vector<RectF> 保存所有试管的矩形，元素个数由当前难度决定。
void BallSortApp::ComputeLayout() {
    const int count = std::max(1, m_board.TubeCount());
    const float margin = 46.0f;
    float tubeWidth = 64.0f;
    float gap = (m_clientW - 2 * margin - count * tubeWidth) / static_cast<float>(std::max(1, count - 1));

    if (gap < 12.0f) {
        gap = 12.0f;
        tubeWidth = (m_clientW - 2 * margin - (count - 1) * gap) / count;
    }

    m_ballD = std::min(48.0f, tubeWidth - 16.0f);
    m_ballD = std::max(30.0f, m_ballD);
    m_tubeH = BallSort::kBallCapacity * (m_ballD + 2.0f) + 36.0f;

    const float areaY = 256.0f;
    const float areaH = std::max(220.0f, std::min(306.0f, m_clientH - areaY - 150.0f));
    const float tubeY = areaY + (areaH - m_tubeH) / 2.0f;
    const float totalWidth = count * tubeWidth + (count - 1) * gap;
    const float startX = (m_clientW - totalWidth) / 2.0f;

    // emplace_back 直接在 vector 末尾构造对象，比 push_back 临时对象更高效。
    m_tubeRects.clear();
    for (int i = 0; i < count; ++i) {
        m_tubeRects.emplace_back(startX + i * (tubeWidth + gap), tubeY, tubeWidth, m_tubeH);
    }

    RebuildButtons();
}

// 功能：重建按钮列表。数据结构：vector<Button> 保存所有按钮，id 用于事件分发。
void BallSortApp::RebuildButtons() {
    const float y = 178.0f;
    const float h = 44.0f;

    m_buttons.clear();
    m_buttons.push_back({1, RectF(54, y, 122, h), L"新游戏", false, false});
    m_buttons.push_back({2, RectF(186, y, 112, h), L"撤销", false, false});
    m_buttons.push_back({3, RectF(308, y, 112, h), L"提示", false, false});
    m_buttons.push_back({4, RectF(430, y, 142, h), L"重开本局", false, false});
    m_buttons.push_back({5, RectF(m_clientW - 250, y, 196, h),
                         L"难度：" + BallSort::DifficultyName(m_difficulty), true, false});
    m_buttons.push_back({6, RectF(m_clientW / 2.0f - 96, m_clientH / 2.0f + 74, 192.0f, 48.0f),
                         L"再来一局", true, true});
}

int BallSortApp::HitTestButton(int x, int y) const {
    // 倒序命中：胜利弹窗上的按钮应该盖住底部按钮。
    for (auto it = m_buttons.rbegin(); it != m_buttons.rend(); ++it) {
        if (it->overlayOnly && !m_won) continue;
        const RectF& r = it->rect;
        if (x >= r.X && x <= r.GetRight() && y >= r.Y && y <= r.GetBottom()) return it->id;
    }
    return -1;
}

// 功能：判断鼠标落在哪根试管上。算法：线性扫描 vector<RectF>，命中范围比试管四周略放宽。
int BallSortApp::HitTestTube(int x, int y) const {
    for (int i = 0; i < static_cast<int>(m_tubeRects.size()); ++i) {
        const RectF& r = m_tubeRects[i];
        if (x >= r.X - 4 && x <= r.GetRight() + 4 && y >= r.Y - 4 && y <= r.GetBottom() + 6) return i;
    }
    return -1;
}

Gdiplus::PointF BallSortApp::BallCenter(int tubeIndex, int level) const {
    // level=0 表示最底层球，level 越大越靠近管口。
    const RectF& r = m_tubeRects[tubeIndex];
    return PointF(r.X + r.Width / 2.0f,
                  r.Y + r.Height - 18.0f - m_ballD / 2.0f - level * (m_ballD + 2.0f));
}

void BallSortApp::NewGame(BallSort::Difficulty difficulty) {
    m_difficulty = difficulty;
    // 核心规则层负责生成一个“保证有解”的新局面。
    m_board = BallSort::CreateSolvableBoard(difficulty, m_rng);
    m_initialBoard = m_board.Data();
    m_undoStack.clear();
    m_hintPlan.clear();

    m_moves = 0;
    m_won = false;
    m_selected = -1;
    m_hoverTube = -1;
    m_hintFrom = m_hintTo = -1;
    m_hintUntil = 0;
    m_animation.balls.clear();
    m_dragSource = -1;
    m_dragging = false;

    m_status = L"新局面已生成：" + BallSort::DifficultyName(difficulty) +
               L"模式。点击试管选球，再点击目标试管倒入。";

    ComputeLayout();
    if (m_hwnd) InvalidateRect(m_hwnd, nullptr, FALSE);
}

// 功能：把棋盘恢复到本局开局快照 m_initialBoard，清空撤销栈与提示状态。
void BallSortApp::Restart() {
    m_board.Reset(m_initialBoard);
    m_undoStack.clear();
    m_hintPlan.clear();
    m_moves = 0;
    m_won = false;
    m_selected = -1;
    m_hintFrom = m_hintTo = -1;
    m_animation.balls.clear();
    m_status = L"已重开本局，球的位置恢复到最初状态。";
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void BallSortApp::Undo() {
    if (m_undoStack.empty()) {
        m_status = L"还没有可以撤销的步骤。";
    } else {
        // deque 的 back() 取出最后压入的快照，pop_back() 弹出。这就是栈的“后进先出”。
        m_board.Reset(m_undoStack.back());
        m_undoStack.pop_back();
        --m_moves;
        m_won = false;
        m_status = L"已撤销上一步。";
    }

    m_selected = -1;
    m_hintFrom = m_hintTo = -1;
    m_hintPlan.clear();
    m_animation.balls.clear();
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

// 功能：搜索一条完整通关路径，逐步给出下一步提示并高亮约 3.2 秒。
void BallSortApp::Hint() {
    if (m_won) return;

    // 路径为空说明局面变过，需要重新搜索；已有路径则继续沿这条路径走。
    if (m_hintPlan.size() < 2) {
        m_hintPlan = BallSort::FindSolutionPath(m_board);
    }

    if (m_hintPlan.size() < 2) {
        m_hintFrom = m_hintTo = -1;
        m_status = L"当前局面找不到通关路径，试试撤销几步。";
    } else {
        m_hintFrom = m_hintPlan[0];
        m_hintTo = m_hintPlan[1];
        m_hintUntil = GetTickCount64() + 3200;
        m_selected = m_hintFrom;

        const int color = m_board.Data()[m_hintFrom].back();
        m_status = L"一步提示：第 " + std::to_wstring(m_hintFrom + 1) +
                   L" 管顶部" + UiDraw::ColorName(color) + L"球 → 第 " +
                   std::to_wstring(m_hintTo + 1) + L" 管。";
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

// 功能：执行一次移动。算法：先在撤销栈（deque 当栈用）保存快照，再改棋盘、计步并触发飞行动画。
void BallSortApp::TryMove(int from, int to) {
    if (m_won || !m_board.CanMove(from, to)) {
        m_status = L"不能移动：起点必须非空，目标管只要没满就可以放。";
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }

    // 记录移动前后的球位置，用于绘制飞行动画（每次只有 1 颗球）。
    const int sourceSize = m_board.Count(from);
    const int targetSize = m_board.Count(to);
    const int color = m_board.Data()[from].back();

    std::vector<UiDraw::FlyingBall> flying;
    flying.push_back({color,
                      BallCenter(from, sourceSize - 1),
                      BallCenter(to, targetSize),
                      0});

    // 移动前先保存快照，撤销时直接恢复它。
    m_undoStack.push_back(m_board.Data());
    BallSort::MoveInfo performed;
    m_board.Move(from, to, performed);
    ++m_moves;
    m_status = L"已移动 " + std::to_wstring(performed.count) + L" 颗球。";

    // 玩家走对提示路径上的一步就消耗它；走别的步则路径失效，下次重新搜索。
    if (m_hintPlan.size() >= 2 && m_hintPlan[0] == from && m_hintPlan[1] == to) {
        m_hintPlan.erase(m_hintPlan.begin(), m_hintPlan.begin() + 2);
    } else {
        m_hintPlan.clear();
    }

    // std::move：转移 vector 内容而不是复制（移动语义）。
    m_animation.balls = std::move(flying);
    m_animation.start = GetTickCount64();
    // Win32 定时器：周期性产生 WM_TIMER，用来刷新动画。
    SetTimer(m_hwnd, kAnimTimer, 16, nullptr);

    m_hintFrom = m_hintTo = -1;
    m_hintUntil = 0;

    if (m_board.IsSolved()) {
        m_won = true;
        m_selected = -1;
        m_status = L"挑战成功！所有彩球都已按颜色归位。";
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void BallSortApp::HandleButton(int id) {
    // 用 switch 根据按钮 id 分发动作；id 在 RebuildButtons() 中定义。
    switch (id) {
    case 1: NewGame(m_difficulty); break;
    case 2: Undo(); break;
    case 3: Hint(); break;
    case 4: Restart(); break;
    case 5: {
        const int next = (static_cast<int>(m_difficulty) + 1) % 3; // 简单 -> 中等 -> 困难 -> 简单
        NewGame(static_cast<BallSort::Difficulty>(next));
        break;
    }
    case 6: NewGame(m_difficulty); break;
    default: break;
    }
}

void BallSortApp::OnLButtonDown(int x, int y) {
    const int button = HitTestButton(x, y);
    if (button >= 0) {
        m_pressedButton = button;
        SetCapture(m_hwnd);
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }

    if (m_won) return;

    const int tube = HitTestTube(x, y);
    if (tube < 0) {
        m_selected = -1;
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }

    // 已选中起点时，再点另一根试管 = 执行移动。
    if (m_selected >= 0 && m_selected != tube) {
        TryMove(m_selected, tube);
        m_selected = -1;
        m_dragSource = -1;
        return;
    }

    if (m_selected == tube) {
        m_selected = -1; // 再次点击取消选择
        m_dragSource = -1;
    } else if (m_board.IsEmpty(tube)) {
        m_selected = -1;
        m_status = L"空试管不能作为起点，请先选择有球的试管。";
    } else {
        m_selected = tube;
        m_dragSource = tube;
        m_dragStart = {x, y};
        m_mousePos = PointF(static_cast<REAL>(x), static_cast<REAL>(y));
        m_dragging = false;
        SetCapture(m_hwnd);
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void BallSortApp::OnMouseMove(int x, int y) {
    const int oldButton = m_hoverButton;
    const int oldTube = m_hoverTube;
    m_hoverButton = HitTestButton(x, y);
    m_hoverTube = m_hoverButton >= 0 ? -1 : HitTestTube(x, y);

    if (m_dragSource >= 0) {
        const double dx = x - m_dragStart.x;
        const double dy = y - m_dragStart.y;
        if (dx * dx + dy * dy > 64.0) m_dragging = true; // 移动超过 8 像素才算拖动
        m_mousePos = PointF(static_cast<REAL>(x), static_cast<REAL>(y));
    }

    if (oldButton != m_hoverButton || oldTube != m_hoverTube || m_dragging) {
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void BallSortApp::OnLButtonUp(int x, int y) {
    if (m_pressedButton >= 0) {
        const int pressed = m_pressedButton;
        m_pressedButton = -1;
        if (HitTestButton(x, y) == pressed) HandleButton(pressed);
        ReleaseCapture();
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return;
    }

    if (m_dragSource >= 0) {
        if (m_dragging) {
            const int target = HitTestTube(x, y);
            if (target >= 0 && target != m_dragSource) {
                TryMove(m_dragSource, target);
                m_selected = -1;
            }
        }
        m_dragSource = -1;
        m_dragging = false;
        ReleaseCapture();
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

// 功能：快捷键处理。Ctrl+Z 撤销 / Ctrl+N 新局 / R 重开 / H 提示 / Esc 取消选择。
void BallSortApp::OnKeyDown(WPARAM key) {
    const bool control = (GetKeyState(VK_CONTROL) & 0x8000) != 0;

    if (control) {
        if (key == 'Z') Undo();
        if (key == 'N') NewGame(m_difficulty);
        return;
    }

    if (key == 'R' || key == 'r') Restart();
    if (key == 'H' || key == 'h') Hint();
    if (key == VK_ESCAPE) {
        m_selected = -1;
        m_dragSource = -1;
        m_hintFrom = m_hintTo = -1;
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

// 功能：动画播完后清空 vector<FlyingBall> 并停止定时器。
// 算法：总时长 = 最大延迟 + 动画时长 + 缓冲，超过就认为动画结束。
void BallSortApp::OnTimer(WPARAM timerId) {
    if (timerId != kAnimTimer) return;

    if (!m_animation.balls.empty()) {
        int maxDelay = 0;
        for (const auto& ball : m_animation.balls) maxDelay = std::max(maxDelay, ball.delay);
        const ULONGLONG total = static_cast<ULONGLONG>(maxDelay + m_animation.duration + 80);
        if (GetTickCount64() - m_animation.start > total) {
            m_animation.balls.clear();
            KillTimer(m_hwnd, kAnimTimer);
        }
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void BallSortApp::OnPaint() {
    PAINTSTRUCT paint = {};
    HDC hdc = BeginPaint(m_hwnd, &paint);

    // 双缓冲：先在内存位图上画完，再一次性拷到窗口，避免闪烁。
    HDC memoryDc = CreateCompatibleDC(hdc);
    HBITMAP bitmap = CreateCompatibleBitmap(hdc, m_clientW, m_clientH);
    HBITMAP oldBitmap = reinterpret_cast<HBITMAP>(SelectObject(memoryDc, bitmap));

    {
        // 大括号限定作用域：graphics 在此自动析构（RAII），早于后面恢复 GDI 对象。
        Graphics graphics(memoryDc);
        graphics.SetSmoothingMode(SmoothingModeHighQuality);
        graphics.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
        Draw(graphics);
    }

    BitBlt(hdc, 0, 0, m_clientW, m_clientH, memoryDc, 0, 0, SRCCOPY);
    SelectObject(memoryDc, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(memoryDc);

    EndPaint(m_hwnd, &paint);
}
