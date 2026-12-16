#pragma once

// BallSort.h：声明棋盘数据、移动规则、难度与关卡生成接口，不依赖任何界面代码。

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

// 一次实际发生的移动。当前规则下 count 恒为 1。
// 注意：不要命名为 Move，否则会和 Board::Move 同名，在部分编译器下发生名字解析冲突。
// struct：把一次移动的三个数据打包成一个小对象。
struct MoveInfo {
    int from = -1;
    int to = -1;
    int count = 0;
};

// Board 只负责“数据”和“规则”，不关心怎么画。
// 用 vector<vector<int>> 表示试管：外层是试管编号，内层从管底到管口存放颜色编号。
// class：用 private 把数据藏起来，外部只能通过 public 函数操作棋盘。
class Board {
public:
    // using 类型别名：给嵌套 vector 起短名字；外层是试管，内层从管底到管口存颜色编号。
    using Tubes = std::vector<std::vector<int>>;

    Board() = default;
    explicit Board(Tubes tubes) : tubes_(std::move(tubes)) {}

    void Reset(const Tubes& tubes) { tubes_ = tubes; }

    // 返回引用而不是副本：外部可以直接读写棋盘；const 版本只供只读访问。
    Tubes& Data() { return tubes_; }
    const Tubes& Data() const { return tubes_; }

    int TubeCount() const { return static_cast<int>(tubes_.size()); }
    int Count(int index) const;
    bool IsEmpty(int index) const { return Count(index) == 0; }

    // 管口连续同色球的数量。当前规则虽然不再按组移动，保留该工具便于扩展。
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

// 生成保证有解的局面。
// 思路：从“已经整理好”的局面出发，不断执行“合法正向移动的逆操作”。
// 因此把生成过程倒过来播放，就一定能复原到初始的有序状态。
// std::mt19937&：随机数引擎以引用传入，函数内部会推进它的状态。
Board CreateSolvableBoard(Difficulty difficulty, std::mt19937& rng);

// 启发式提示：返回 {from, to}；若没有合适移动则返回空 vector。
// 提示优先选择能合并同色球、清空试管或装满试管的一步。
// const Board&：只读引用，避免复制整个棋盘。
std::vector<int> FindHintMove(const Board& board);

} // namespace BallSort
