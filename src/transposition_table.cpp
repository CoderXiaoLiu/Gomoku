/**
 * @file transposition_table.cpp
 * @brief 五子棋AI对战系统 - 置换表实现
 */

#include "transposition_table.h"
#include <algorithm>

namespace gomoku {

// ============================================================================
// 构造与配置
// ============================================================================

TranspositionTable::TranspositionTable(size_t sizeMB)
    : probes_(0), hits_(0) {
    // 计算条目数：sizeMB * 1024 * 1024 / sizeof(TTEntry)
    size_t bytes = sizeMB * 1024 * 1024;
    size_ = bytes / sizeof(TTEntry);

    // 确保size_至少为1
    if (size_ == 0) {
        size_ = 1;
    }

    // 分配内存
    table_.resize(size_);

    // 初始化分段锁（使用unique_ptr）
    locks_.reserve(NUM_LOCKS);
    for (size_t i = 0; i < NUM_LOCKS; ++i) {
        locks_.push_back(std::make_unique<std::mutex>());
    }
}

void TranspositionTable::clear() {
    // 清空所有条目（重置为默认值）
    std::fill(table_.begin(), table_.end(), TTEntry());

    // 重置统计信息
    probes_ = 0;
    hits_ = 0;
}

// ============================================================================
// 查询与存储
// ============================================================================

bool TranspositionTable::probe(uint64_t hash, int depth, int alpha, int beta, int& score) {
    // 增加查询计数
    ++probes_;

    // 计算索引
    size_t index = indexFor(hash);

    // 获取条目（读取无锁，接受偶尔读到过时数据）
    const TTEntry& entry = table_[index];

    // 验证哈希值匹配（避免碰撞）
    if (entry.hash != hash) {
        return false;  // 未命中
    }

    // 验证深度足够
    if (entry.depth < depth) {
        return false;  // 深度不足
    }

    // 根据节点类型判断是否可用
    switch (entry.flag) {
        case NodeType::EXACT:
            // 精确值，直接使用
            score = entry.score;
            ++hits_;
            return true;

        case NodeType::LOWER_BOUND:
            // 下界：实际值 >= entry.score
            // 如果 entry.score >= beta，可以剪枝
            if (entry.score >= beta) {
                score = entry.score;
                ++hits_;
                return true;
            }
            break;

        case NodeType::UPPER_BOUND:
            // 上界：实际值 <= entry.score
            // 如果 entry.score <= alpha，可以剪枝
            if (entry.score <= alpha) {
                score = entry.score;
                ++hits_;
                return true;
            }
            break;
    }

    // 不满足使用条件
    return false;
}

void TranspositionTable::store(uint64_t hash, int depth, int score, NodeType flag) {
    // 计算索引
    size_t index = indexFor(hash);

    // 计算锁索引（分段锁）
    size_t lockIndex = index % NUM_LOCKS;

    // 加锁保护写入
    std::lock_guard<std::mutex> lock(*locks_[lockIndex]);

    // 存储条目（始终替换策略）
    table_[index] = TTEntry(hash, depth, score, flag);
}

// ============================================================================
// 统计信息
// ============================================================================

uint64_t TranspositionTable::getProbes() const {
    return probes_;
}

uint64_t TranspositionTable::getHits() const {
    return hits_;
}

double TranspositionTable::getHitRate() const {
    if (probes_ == 0) {
        return 0.0;
    }
    return static_cast<double>(hits_) / static_cast<double>(probes_);
}

size_t TranspositionTable::size() const {
    return size_;
}

// ============================================================================
// 私有辅助方法
// ============================================================================

size_t TranspositionTable::indexFor(uint64_t hash) const {
    // 简单取模（size_应为2的幂次方以优化性能）
    return hash % size_;
}

} // namespace gomoku
