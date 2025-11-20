/**
 * @file transposition_table.h
 * @brief 五子棋AI对战系统 - 置换表
 * @version 2.0.0
 * @date 2025-11-20
 *
 * 实现置换表（Transposition Table），缓存已搜索的棋局状态
 * 减少博弈树搜索中的重复计算，提升AI搜索效率
 */

#ifndef GOMOKU_TRANSPOSITION_TABLE_H
#define GOMOKU_TRANSPOSITION_TABLE_H

#include <cstdint>
#include <vector>
#include <mutex>
#include <memory>

namespace gomoku {

/**
 * @brief 节点类型枚举
 *
 * 用于区分置换表中存储的评分类型
 */
enum class NodeType : uint8_t {
    EXACT,       ///< 精确值（PV节点）
    LOWER_BOUND, ///< 下界（beta剪枝，实际值 >= score）
    UPPER_BOUND  ///< 上界（alpha剪枝，实际值 <= score）
};

/**
 * @brief 置换表条目
 *
 * 存储单个棋局状态的搜索结果
 */
struct TTEntry {
    uint64_t hash;      ///< 完整的64位Zobrist哈希（用于验证碰撞）
    int depth;          ///< 搜索深度
    int score;          ///< 评分
    NodeType flag;      ///< 节点类型（EXACT/LOWER/UPPER）

    /// 默认构造函数
    TTEntry() : hash(0), depth(0), score(0), flag(NodeType::EXACT) {}

    /// 构造函数
    TTEntry(uint64_t h, int d, int s, NodeType f)
        : hash(h), depth(d), score(s), flag(f) {}
};

/**
 * @brief 置换表（Transposition Table）
 *
 * 使用固定大小的哈希表缓存已搜索的棋局状态
 * 特点：
 * - 固定大小，内存可预测
 * - 始终替换策略（简单高效）
 * - 线程安全（分段锁）
 * - 支持统计信息（命中率）
 */
class TranspositionTable {
public:
    // ========================================================================
    // 构造与配置
    // ========================================================================

    /**
     * @brief 构造函数
     * @param sizeMB 表大小（MB），默认128MB
     *
     * 实际条目数 = sizeMB * 1024 * 1024 / sizeof(TTEntry)
     * sizeMB应为2的幂次方（64/128/256）以获得最佳性能
     */
    explicit TranspositionTable(size_t sizeMB = 128);

    /**
     * @brief 清空置换表
     *
     * 清除所有缓存条目，重置统计信息
     * 通常在开始新游戏时调用
     */
    void clear();

    // ========================================================================
    // 查询与存储
    // ========================================================================

    /**
     * @brief 查询置换表
     * @param hash 棋局的Zobrist哈希值
     * @param depth 需要的搜索深度
     * @param alpha Alpha值（搜索窗口下界）
     * @param beta Beta值（搜索窗口上界）
     * @param score [输出] 如果命中，返回缓存的评分
     * @return true如果命中且可用，false如果未命中
     *
     * 命中条件：
     * 1. 哈希值完全匹配（避免碰撞）
     * 2. 缓存深度 >= 需要深度
     * 3. 节点类型与alpha-beta窗口兼容
     */
    bool probe(uint64_t hash, int depth, int alpha, int beta, int& score);

    /**
     * @brief 存储搜索结果到置换表
     * @param hash 棋局的Zobrist哈希值
     * @param depth 搜索深度
     * @param score 评分
     * @param flag 节点类型（EXACT/LOWER/UPPER）
     *
     * 替换策略：始终替换（简单策略）
     */
    void store(uint64_t hash, int depth, int score, NodeType flag);

    // ========================================================================
    // 统计信息
    // ========================================================================

    /**
     * @brief 获取总查询次数
     * @return 自上次clear()以来的probe调用次数
     */
    uint64_t getProbes() const;

    /**
     * @brief 获取命中次数
     * @return 自上次clear()以来probe返回true的次数
     */
    uint64_t getHits() const;

    /**
     * @brief 获取命中率
     * @return 命中率（0.0 - 1.0）
     *
     * 计算公式：hits / probes
     * 如果probes为0，返回0.0
     */
    double getHitRate() const;

    /**
     * @brief 获取表大小（条目数）
     * @return 置换表中的条目总数
     */
    size_t size() const;

private:
    // ========================================================================
    // 私有辅助方法
    // ========================================================================

    /**
     * @brief 计算哈希值对应的索引
     * @param hash Zobrist哈希值
     * @return 表中的索引 [0, size_-1]
     */
    size_t indexFor(uint64_t hash) const;

    // ========================================================================
    // 成员变量
    // ========================================================================

    std::vector<TTEntry> table_;   ///< 置换表存储
    size_t size_;                  ///< 表大小（条目数）

    // 统计信息
    mutable uint64_t probes_;      ///< 总查询次数
    mutable uint64_t hits_;        ///< 命中次数

    // 线程安全（分段锁）
    static constexpr size_t NUM_LOCKS = 256;  ///< 锁的数量
    std::vector<std::unique_ptr<std::mutex>> locks_;   ///< 分段锁数组（使用unique_ptr避免拷贝）
};

} // namespace gomoku

#endif // GOMOKU_TRANSPOSITION_TABLE_H
