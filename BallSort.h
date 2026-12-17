#pragma once

// BallSort.h：声明棋盘数据、移动规则、难度与关卡生成接口，不依赖任何界面代码。

#include <cstddef>
#include <deque>
#include <random>
#include <string>
#include <vector>

// namespace（命名空间）：把规则相关类型集中在一起，避免与其他文件重名。
namespace BallSort {

// constexpr：编译期常量，所有文件共享“每管最多 4 颗球”这条规则。
constexpr int kBallCapacity = 4;

// 一共 3 个难度；颜色越多、空管越少，难度越大。
// 最低 5 色 6 管，最高 8 色；按钮只显示难度名称，不显示总管数。
// enum class（强类型枚举）：难度值不能和整数随意混用。
enum class Difficulty {
    Simple = 0, // 5 色 + 1 空管 = 6 管（默认）
    Medium = 1, // 6 色 + 1 空管 = 7 管
    Hard = 2    // 8 色 + 1 空管 = 9 管
};

// 一次实际发生的移动：from/to/count 打包成 struct，当前 count 恒为 1。
// 名字不能叫 Move，否则会和 Board::Move 冲突。
struct MoveInfo {
    int from = -1;
    int to = -1;
    int count = 0;
};

// Board 用 vector<vector<int>> 存棋盘，只负责数据和规则，不负责绘制。
// class 用 private 封装数据，外部只能通过 public 函数操作。
class Board {
public:
    using Tubes = std::vector<std::vector<int>>; // 外层是试管编号，内层从管底到管口存颜色编号

    Board() = default;
    explicit Board(Tubes tubes) : tubes_(std::move(tubes)) {}

    void Reset(const Tubes& tubes) { tubes_ = tubes; }

    // 返回引用而不是副本：外部可以直接读写棋盘；const 版本只供只读访问。
    Tubes& Data() { return tubes_; }
    const Tubes& Data() const { return tubes_; }

    int TubeCount() const { return static_cast<int>(tubes_.size()); }
    int Count(int index) const;
    bool IsEmpty(int index) const { return Count(index) == 0; }

    // 管口连续同色球的数量，供规则扩展使用。
    // static 成员函数：属于类本身，不用创建对象就能调用。
    static int TopGroupSize(const std::vector<int>& tube);

    // 本项目规则：每次只取 1 颗球；目标管不必为空、不必同色，只要没满即可。
    // 末尾 const：这个函数只读棋盘，不会修改数据。
    bool CanMove(int from, int to) const;

    // 执行移动（只移动最上面 1 颗球），并把细节写入 performed。
    bool Move(int from, int to, MoveInfo& performed);

    // 胜利条件：每根试管要么为空，要么装满且颜色一致。
    bool IsSolved() const;

// private：下面的成员只能在类内部访问（封装）。
private:
    Tubes tubes_;
};

// struct：把一档难度的三个参数打包在一起。
struct LevelConfig {
    int colors = 0;
    int emptyTubes = 0;
    int scrambleSteps = 0;
};

LevelConfig GetLevelConfig(Difficulty difficulty);
std::wstring DifficultyName(Difficulty difficulty);

// 功能：生成保证有解的开局；倒放逆向移动即可复原有序状态。
Board CreateSolvableBoard(Difficulty difficulty, std::mt19937& rng);

// 功能：用加权 A* 搜索完整通关路径；每两个 int 表示一步，找不到返回空 vector。
// maxStates 限制节点数；const Board& 是只读引用。
std::vector<int> FindSolutionPath(const Board& board, std::size_t maxStates = 20000);

// 返回完整通关路径的第一步 {from, to}；找不到返回空 vector。
std::vector<int> FindHintMove(const Board& board);

} // namespace BallSort
