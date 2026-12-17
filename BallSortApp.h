#pragma once

// BallSortApp.h：声明桌面应用主类，列出窗口状态、事件处理函数与绘制函数。

#include "BallSort.h"
#include "UiDraw.h"

// namespace（命名空间）：集中放窗口与动画的编译期常量（constexpr）。
namespace BallSortAppConfig {
constexpr int kWindowW = 1200;
constexpr int kWindowH = 760;
constexpr UINT_PTR kAnimTimer = 1;
constexpr int kAppIconId = 1; // 与 app.rc 中的 IDI_APP 一致
} // namespace BallSortAppConfig

// class + public/private：封装；外部只能通过构造函数和 Run() 使用。
class BallSortApp {
public:
    // explicit：禁止构造函数被隐式类型转换调用。
    explicit BallSortApp(HINSTANCE instance);
    int Run(int showCommand);

private:
// static：Win32 回调必须是普通函数指针，不能带 this；
// 因此通过 GWLP_USERDATA 把 hwnd 映射回当前对象。
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    // ===== 事件处理：窗口收到消息后调用 =====
    void OnSize(int width, int height);
    void OnPaint();
    void OnLButtonDown(int x, int y);
    void OnMouseMove(int x, int y);
    void OnLButtonUp(int x, int y);
    void OnKeyDown(WPARAM key);
    void OnTimer(WPARAM timerId);

    // ===== 布局与命中检测 =====
    void ComputeLayout();
    void RebuildButtons();
    // const 成员函数：只读地做命中检测，不修改状态。
    int HitTestButton(int x, int y) const;
    int HitTestTube(int x, int y) const;
    Gdiplus::PointF BallCenter(int tubeIndex, int level) const;

    // ===== 游戏动作 =====
    void NewGame(BallSort::Difficulty difficulty);
    void Restart();
    void Undo();
    void Hint();
    void TryMove(int from, int to);
    void HandleButton(int id);

    // ===== 绘制：实现放在 BallSortRender.cpp =====
    void Draw(Gdiplus::Graphics& g);
    void DrawBackground(Gdiplus::Graphics& g);
    void DrawHeader(Gdiplus::Graphics& g);
    // const 引用参数：避免复制按钮对象。
    void DrawButton(Gdiplus::Graphics& g, const UiDraw::Button& button);
    void DrawButtons(Gdiplus::Graphics& g);
    void DrawTubes(Gdiplus::Graphics& g);
    void DrawTube(Gdiplus::Graphics& g, int index, bool selected, bool validTarget,
                  bool hovered, bool hintSource, bool hintTarget);
    void DrawDragAndAnimation(Gdiplus::Graphics& g);
    void DrawFooter(Gdiplus::Graphics& g);
    void DrawWinOverlay(Gdiplus::Graphics& g);

    // ===== 数据成员 =====
    HINSTANCE m_instance = nullptr;
    HWND m_hwnd = nullptr;
    int m_clientW = BallSortAppConfig::kWindowW;
    int m_clientH = BallSortAppConfig::kWindowH;

    BallSort::Difficulty m_difficulty = BallSort::Difficulty::Simple;
    BallSort::Board m_board;                       // 当前棋盘（规则在 BallSort.cpp）
    BallSort::Board::Tubes m_initialBoard;         // 本局初始局面，用于“重开”
    // deque（双端队列）：当作撤销栈，保存每一步之前的棋盘快照。
    std::deque<BallSort::Board::Tubes> m_undoStack; // 撤销栈
    // mt19937：C++ 标准库随机数引擎，为生成局面提供随机性。
    std::mt19937 m_rng;                            // 随机数引擎

    int m_moves = 0;
    bool m_won = false;
    // std::wstring：宽字符字符串，能存中文提示文字。
    std::wstring m_status; // 底部状态栏文字

    int m_selected = -1;      // 当前选中的试管
    int m_hoverTube = -1;     // 鼠标悬停的试管
    int m_hoverButton = -1;   // 鼠标悬停的按钮
    int m_pressedButton = -1; // 被按下但还没松开的按钮

    // 拖动状态：起点编号、是否正在拖、按下时的坐标、当前鼠标坐标。
    int m_dragSource = -1;
    bool m_dragging = false;
    POINT m_dragStart{0, 0};
    Gdiplus::PointF m_mousePos{0, 0};

    // 一对 int 表示一步提示的起点和终点，-1 表示没有提示。
    int m_hintFrom = -1;
    int m_hintTo = -1;
    ULONGLONG m_hintUntil = 0; // 提示高亮到期时间
    // 完整通关路径：每两个数表示一步 (from, to)；玩家走对一步就消耗一步。
    std::vector<int> m_hintPlan;

    float m_ballD = 48.0f;
    float m_tubeH = 230.0f;
    // vector：动态数组，元素个数会随难度改变。
    std::vector<Gdiplus::RectF> m_tubeRects; // 每根试管的位置和大小
    std::vector<UiDraw::Button> m_buttons;   // 所有按钮
    // 组合（composition）：把另一个结构体当作成员使用。
    UiDraw::Animation m_animation;           // 当前飞行动画
};
