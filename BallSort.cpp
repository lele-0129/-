#include "BallSort.h"

// BallSort.cpp：实现移动合法性、胜利判定、保证有解的关卡生成和一步提示。

#include <algorithm>
#include <utility>

namespace BallSort {
// 匿名 namespace：里面的辅助函数只在当前 .cpp 内可见，不污染全局。
namespace {

// struct：把一次移动的三个数据打包成一个小对象。
// 乱序时使用的“逆向移动”：从 from 管取出 count 颗球放到 to 管。
// 它必须满足：从新局面执行 to -> from 是一次合法的正向移动。
struct ReverseMove {
    int from = -1;
    int to = -1;
    int count = 0;
};

// tubes 是非 const 引用：直接修改传入的棋盘；move 是 const 引用：只读。
void ApplyReverseMove(Board::Tubes& tubes, const ReverseMove& move) {
    for (int i = 0; i < move.count; ++i) {
        const int color = tubes[move.from].back();
        tubes[move.from].pop_back();
        tubes[move.to].push_back(color);
    }
}

// 在有序局面中执行若干次逆向移动，得到“保证可解”的乱序局面。
// std::mt19937 随机数引擎：配合 uniform_int_distribution 随机挑一步。
void Scramble(Board::Tubes& tubes, int steps, std::mt19937& rng) {
    ReverseMove last{-1, -1, 0};

    for (int step = 0; step < steps; ++step) {
        std::vector<ReverseMove> candidates;

        // 正向规则：每次从 from 取 1 颗球放到任意未满的 to 管。
        // 逆向只需要：from 非空、to 未满，并避免立刻撤销上一步。
        for (int from = 0; from < static_cast<int>(tubes.size()); ++from) {
            if (tubes[from].empty()) continue;

            for (int to = 0; to < static_cast<int>(tubes.size()); ++to) {
                if (to == from) continue;
                if (tubes[to].size() >= kBallCapacity) continue;

                const int count = 1;
                if (from == last.to && to == last.from) continue;

                candidates.push_back({from, to, count});
            }
        }

        if (candidates.empty()) break;

        // 均匀分布：在 [0, 候选数-1] 之间等概率抽取下标。
        std::uniform_int_distribution<size_t> pick(0, candidates.size() - 1);
        const ReverseMove chosen = candidates[pick(rng)];
        ApplyReverseMove(tubes, chosen);
        last = chosen;
    }
}

} // namespace

// 功能：读取某根试管的球数。算法：先做索引边界检查，越界返回 0，防止数组越界。
int Board::Count(int index) const {
    if (index < 0 || index >= static_cast<int>(tubes_.size())) return 0;
    return static_cast<int>(tubes_[index].size());
}

// 反向迭代器 rbegin()/rend()：从管口往管底数连续同色球。
int Board::TopGroupSize(const std::vector<int>& tube) {
    if (tube.empty()) return 0;

    const int color = tube.back();
    int count = 0;
    for (auto it = tube.rbegin(); it != tube.rend() && *it == color; ++it) {
        ++count;
    }
    return count;
}

bool Board::CanMove(int from, int to) const {
    if (from < 0 || to < 0 || from == to) return false;
    if (from >= static_cast<int>(tubes_.size()) || to >= static_cast<int>(tubes_.size())) return false;
    if (tubes_[from].empty()) return false;

    // 按本项目规则：每次只取 1 颗球，目标管不需要为空，也不要求同色，只要没满即可。
    return tubes_[to].size() < kBallCapacity;
}

// vector 的 pop_back()/push_back()：像栈一样取出球、压入球。
bool Board::Move(int from, int to, MoveInfo& performed) {
    if (!CanMove(from, to)) return false;

    // 一次只移动最上面的一颗球。
    const int color = tubes_[from].back();
    tubes_[from].pop_back();
    tubes_[to].push_back(color);

    performed = {from, to, 1};
    return true;
}

// 功能：判断是否通关。数据结构：vector<vector<int>> 逐管遍历；
// 算法：空管跳过，非空管必须“装满且每颗都和第一颗同色”，否则失败。
bool Board::IsSolved() const {
    for (const auto& tube : tubes_) {
        if (tube.empty()) continue;
        if (static_cast<int>(tube.size()) != kBallCapacity) return false;

        for (int color : tube) {
            if (color != tube.front()) return false;
        }
    }
    return true;
}

namespace {

// 功能：检查有没有只剩 1 颗球的试管，用来过滤过于简单的局面。
// 数据结构：board.Data() 返回 vector<vector<int>>；范围 for（const auto&）只读遍历，不复制元素。
bool HasSingleBallTube(const Board& board) {
    for (const auto& tube : board.Data()) {
        if (tube.size() == 1) return true;
    }
    return false;
}

// 统计含有多种颜色的试管数量，用来保证局面足够混合。
// std::any_of：算法函数判断容器里是否存在异色球，代替手写循环。
int CountMixedTubes(const Board& board) {
    int mixed = 0;
    for (const auto& tube : board.Data()) {
        if (tube.empty()) continue;
        if (std::any_of(tube.begin(), tube.end(),
                        [&tube](int color) { return color != tube.front(); })) {
            ++mixed;
        }
    }
    return mixed;
}

} // namespace

// switch + 聚合初始化 {5, 1, 260}：依次对应 colors、emptyTubes、scrambleSteps。
LevelConfig GetLevelConfig(Difficulty difficulty) {
    // 三档都保留 1 根空管；颜色越多，可用缓冲相对越紧张，难度越大。
    // 简单：5 色 + 1 空管 = 6 管；中等：6 色 + 1 空管 = 7 管；困难：8 色 + 1 空管 = 9 管。
    switch (difficulty) {
    case Difficulty::Simple:
        return {5, 1, 260};
    case Difficulty::Medium:
        return {6, 1, 340};
    case Difficulty::Hard:
    default:
        return {8, 1, 460};
    }
}

// std::wstring：宽字符字符串，可以存放中文难度名。
std::wstring DifficultyName(Difficulty difficulty) {
    // 按钮上只显示难度名称，不显示试管总数。
    switch (difficulty) {
    case Difficulty::Simple:
        return L"简单";
    case Difficulty::Medium:
        return L"中等";
    case Difficulty::Hard:
    default:
        return L"困难";
    }
}

// 生成思路：从有序局面做“逆向合法移动”，倒放这些操作就一定能通关。
Board CreateSolvableBoard(Difficulty difficulty, std::mt19937& rng) {
    const LevelConfig config = GetLevelConfig(difficulty);

    // 先构造有序局面：每种颜色独占一根满管，再追加指定数量的空管。
    Board::Tubes ordered;
    for (int color = 0; color < config.colors; ++color) {
        ordered.push_back(std::vector<int>(kBallCapacity, color));
    }
    for (int i = 0; i < config.emptyTubes; ++i) {
        ordered.emplace_back();
    }

    // 期望至少这么多的试管是“多色混合”的，避免开局一眼就能看出解法。
    const int minMixed = std::max(2, config.colors - 1);

    // 保存第一个“有解且无单球管”的候选，作为 60 次尝试都失败时的兜底。
    Board fallback;
    bool hasFallback = false;

    // 多次生成并筛选：有解 + 无单球管 + 混合管足够多。
    for (int attempt = 0; attempt < 60; ++attempt) {
        // 每次尝试都从“有序模板”复制一份再打乱，保证模板不被破坏。
        Board candidate(ordered);
        Scramble(candidate.Data(), config.scrambleSteps, rng);

        if (candidate.IsSolved() || HasSingleBallTube(candidate)) continue;

        if (!hasFallback) {
            fallback = candidate;
            hasFallback = true;
        }
        if (CountMixedTubes(candidate) >= minMixed) return candidate;
    }

    // 兜底：从已有可解局面继续做逆向移动，继续打乱直到没有单球管。
    Board board = hasFallback ? fallback : Board(ordered);
    for (int extra = 0;
         extra < 80 && (board.IsSolved() || HasSingleBallTube(board));
         ++extra) {
        Scramble(board.Data(), 80, rng);
    }
    return board;
}

// 功能：给出一步提示。算法：穷举所有 (起点,终点) 组合，按启发式评分选最高分。
// 返回值用 vector<int> 存放 {from, to}；空 vector 表示当前没有可用走法。
std::vector<int> FindHintMove(const Board& board) {
    // 局部 struct：临时记录一个候选走法的起点、终点和分数。
    struct Candidate {
        int from = -1;
        int to = -1;
        int score = -100000;
    };

    Candidate best;

    for (int from = 0; from < board.TubeCount(); ++from) {
        if (board.IsEmpty(from)) continue;

        const auto& source = board.Data()[from];
        const int color = source.back();

        for (int to = 0; to < board.TubeCount(); ++to) {
            if (!board.CanMove(from, to)) continue;

            const auto& target = board.Data()[to];
            const bool sameColor = !target.empty() && target.back() == color;

            // 每次只移动 1 颗球；不同色也能放，但提示优先选同色合并。
            // 条件表达式 ?:：sameColor 为真加 30 分，否则扣 6 分。
            int score = 2 + (sameColor ? 30 : -6);

            if (source.size() == 1) {
                score += 25; // 搬走最后一颗，能空出一根管
            }

            if (target.size() + 1 == kBallCapacity) {
                const bool completesSameColor = sameColor &&
                    std::all_of(target.begin(), target.end(),
                                [color](int value) { return value == color; });
                score += completesSameColor ? 90 : (sameColor ? 35 : 0);
            }

            // 把单独一颗球搬到空管基本没有进展，尽量避免。
            if (source.size() == 1 && target.empty()) {
                score -= 50;
            }

            if (score > best.score) {
                best = {from, to, score};
            }
        }
    }

    if (best.from < 0) return {};
    return {best.from, best.to};
}

} // namespace BallSort
