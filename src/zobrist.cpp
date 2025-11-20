/**
 * @file zobrist.cpp
 * @brief 五子棋AI对战系统 - Zobrist哈希实现
 */

#include "zobrist.h"
#include <random>

namespace gomoku {

// ============================================================================
// 静态成员初始化
// ============================================================================

uint64_t ZobristHash::table_[BOARD_SIZE][BOARD_SIZE][3] = {{{0}}};
bool ZobristHash::initialized_ = false;

// ============================================================================
// 公共方法
// ============================================================================

void ZobristHash::initialize() {
    if (initialized_) {
        return;
    }

    // 使用固定种子确保每次运行生成相同的哈希表（可复现性）
    // 如果需要随机性，可以使用 std::random_device
    std::mt19937_64 gen(20251120ULL); // 固定种子：今天的日期

    // 为每个位置和颜色生成随机64位数
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            // 索引0 (EMPTY) 保持为0，不需要哈希
            table_[row][col][0] = 0;

            // 索引1 (BLACK)
            table_[row][col][1] = randomUint64(gen);

            // 索引2 (WHITE)
            table_[row][col][2] = randomUint64(gen);
        }
    }

    initialized_ = true;
}

uint64_t ZobristHash::get(int row, int col, StoneColor color) {
    // 确保已初始化
    if (!initialized_) {
        initialize();
    }

    // 验证坐标有效性
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return 0;
    }

    // 转换颜色枚举为索引
    int colorIndex = static_cast<int>(color);

    // 验证颜色索引有效性
    if (colorIndex < 0 || colorIndex > 2) {
        return 0;
    }

    return table_[row][col][colorIndex];
}

uint64_t ZobristHash::computeHash(const StoneColor board[BOARD_SIZE][BOARD_SIZE]) {
    // 确保已初始化
    if (!initialized_) {
        initialize();
    }

    uint64_t hash = 0;

    // 遍历整个棋盘
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            StoneColor color = board[row][col];

            // 只对非空位置进行哈希
            if (color != StoneColor::EMPTY) {
                hash ^= get(row, col, color);
            }
        }
    }

    return hash;
}

// ============================================================================
// 私有方法
// ============================================================================

uint64_t ZobristHash::randomUint64(std::mt19937_64& gen) {
    return gen();
}

} // namespace gomoku
