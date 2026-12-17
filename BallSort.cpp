#include "BallSort.h"

// BallSort.cpp：实现移动合法性、胜利判定、保证有解的关卡生成和一步提示。

#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace BallSort {
// 匿名 namespace：里面的辅助函数只在当前 .cpp 内可见，不污染全局。
namespace {

// 乱序时的一步逆向移动：从 from 管取 count 颗球放到 to 管。
// struct 把三个相关数据打包成一个小对象。
struct ReverseMove {
    int from = -1;
    int to = -1;
    int count = 0;
};

// 功能：执行一步逆向移动；vector 的 back/pop_back/push_back 就是栈操作。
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
        std::vector<ReverseMove> candidates; // 动态数组收集本轮所有合法走法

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

// 功能：执行一次合法移动；vector 的 back/pop_back/push_back 是栈操作。
bool Board::Move(int from, int to, MoveInfo& performed) {
    if (!CanMove(from, to)) return false;

    // 一次只移动最上面的一颗球。
    const int color = tubes_[from].back();
    tubes_[from].pop_back();
    tubes_[to].push_back(color);

    performed = {from, to, 1};
    return true;
}

// 功能：判断是否通关。算法：非空管必须装满且每颗都和第一颗同色。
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

// 功能：检查有没有只剩 1 颗球的管；范围 for 只读遍历 vector，不复制元素。
bool HasSingleBallTube(const Board& board) {
    for (const auto& tube : board.Data()) {
        if (tube.size() == 1) return true;
    }
    return false;
}

// 功能：统计混合管数量；std::any_of 判断容器里是否存在异色球。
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

// 功能：按难度返回配置；聚合初始化 {5,1,260} 依次填三个成员。
LevelConfig GetLevelConfig(Difficulty difficulty) {
    // 三档都保留 1 根空管，颜色越多越难。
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
    // 按钮上显示难度名称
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

// 功能：生成保证有解的开局；算法：从有序局面执行逆向合法移动。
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

namespace {

// 功能：直接遍历 vector 判断棋盘是否整理完成。
bool IsSolvedTubes(const Board::Tubes& tubes) {
    for (const auto& tube : tubes) {
        if (tube.empty()) continue;
        if (static_cast<int>(tube.size()) != kBallCapacity) return false;
        for (int color : tube) {
            if (color != tube.front()) return false;
        }
    }
    return true;
}

// 功能：把棋盘归一化成可比较的字符串，便于状态去重。
std::string MakeSearchKey(const Board::Tubes& tubes) {
    std::vector<std::string> parts;
    parts.reserve(tubes.size());
    for (const auto& tube : tubes) {
        std::string part;
        part.reserve(tube.size());
        for (int color : tube) {
            part.push_back(static_cast<char>('0' + color));
        }
        parts.push_back(part);
    }
    std::sort(parts.begin(), parts.end()); // 排序后，试管顺序不同的相同局面得到同一个键

    std::string key;
    for (const auto& part : parts) {
        key += part;
        key.push_back('|');
    }
    return key;
}

// 功能：估算剩余步数下界，作为 A* 的启发值。
int Heuristic(const Board::Tubes& tubes) {
    int total = 0;
    for (const auto& tube : tubes) {
        if (tube.empty()) continue;
        int counts[8] = {}; // 颜色编号 0~7 直接当数组下标统计频次
        for (int color : tube) ++counts[color];
        int biggest = 0;
        for (int count : counts) biggest = std::max(biggest, count);
        total += static_cast<int>(tube.size()) - biggest;
    }
    return total;
}

// A* 搜索中的一个节点：一个完整局面、已走步数 g、估算总分 f、唯一编号 id。
struct SearchNode {
    Board::Tubes tubes;
    int g = 0;
    int f = 0;
    std::size_t id = 0;
};

// 小根堆：f 小的节点优先出队；f 相同时编号小的节点优先，保证结果稳定。
struct NodeCompare {
    bool operator()(const SearchNode& a, const SearchNode& b) const {
        if (a.f != b.f) return a.f > b.f;
        return a.id > b.id;
    }
};

// 记录父节点编号和走法，用节点编号还原路径，保证试管编号不混淆。
struct ParentInfo {
    bool hasParent = false;
    std::size_t parentId = 0;
    int from = -1;
    int to = -1;
};

// 功能：把每个局面看作图节点、每步走法看作边，用加权 A* 搜索短通关路径。
std::vector<int> SearchBestPath(const Board::Tubes& start, std::size_t maxStates) {
    if (IsSolvedTubes(start)) return {};

    constexpr int kWeight = 3; // f = g + 3 * h，放大启发值让搜索更聚焦
    const std::string startKey = MakeSearchKey(start);

    // 数据结构：优先队列（二叉堆）按 f 取最小节点；哈希表存父节点和已访问状态。
    std::priority_queue<SearchNode, std::vector<SearchNode>, NodeCompare> queue;
    std::unordered_map<std::size_t, ParentInfo> parents;
    std::unordered_set<std::string> visited;

    queue.push({start, 0, kWeight * Heuristic(start), 0});
    visited.insert(startKey);
    parents.emplace(0, ParentInfo{});

    std::size_t explored = 0;
    std::size_t nextId = 0;

    while (!queue.empty() && explored < maxStates) {
        const SearchNode node = queue.top();
        queue.pop();
        ++explored;

        if (IsSolvedTubes(node.tubes)) {
            // 用节点编号往回找父节点，得到起点到终点的完整走法。
            std::vector<std::pair<int, int>> steps;
            std::size_t current = node.id;
            while (parents[current].hasParent) {
                const ParentInfo info = parents[current];
                steps.push_back({info.from, info.to});
                current = info.parentId;
            }

            std::reverse(steps.begin(), steps.end()); // 按“步”反转，保持每步 from/to 不变

            std::vector<int> path;
            for (const auto& step : steps) {
                path.push_back(step.first);
                path.push_back(step.second);
            }
            return path;
        }

        for (int from = 0; from < static_cast<int>(node.tubes.size()); ++from) {
            if (node.tubes[from].empty()) continue;
            const int color = node.tubes[from].back();

            for (int to = 0; to < static_cast<int>(node.tubes.size()); ++to) {
                // 目标管必须没满，否则这一步根本不合法。
                if (to == from || node.tubes[to].size() >= kBallCapacity) continue;

                Board::Tubes next = node.tubes;
                next[from].pop_back();
                next[to].push_back(color);

                const std::string key = MakeSearchKey(next);
                if (visited.find(key) != visited.end()) continue;
                visited.insert(key);

                const int g = node.g + 1;
                const int h = Heuristic(next); // std::move 会搬走内容，所以先算启发值
                const std::size_t id = ++nextId;
                parents.emplace(id, ParentInfo{true, node.id, from, to});
                queue.push({std::move(next), g, g + kWeight * h, id});
            }
        }
    }
    return {};
}

} // namespace

// 功能：返回完整通关路径；搜索只修改棋盘副本。
std::vector<int> FindSolutionPath(const Board& board, std::size_t maxStates) {
    std::vector<int> path = SearchBestPath(board.Data(), maxStates);

    // 只接受合法的第一步。
    if (path.size() >= 2 && !board.CanMove(path[0], path[1])) return {};
    return path;
}

// 功能：返回通关路径的第一步。
std::vector<int> FindHintMove(const Board& board) {
    const std::vector<int> path = FindSolutionPath(board);
    if (path.size() < 2) return {};
    return {path[0], path[1]};
}

} // namespace BallSort
