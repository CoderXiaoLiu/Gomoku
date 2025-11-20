/**
 * @file zobrist.h
 * @brief 五子棋AI对战系统 - Zobrist哈希算法
 * @version 2.0.0
 * @date 2025-11-20
 *
 * 实现Zobrist哈希算法，为棋局状态生成唯一哈希值
 * 用于置换表的键值，支持O(1)增量更新
 */

#ifndef GOMOKU_ZOBRIST_H
#define GOMOKU_ZOBRIST_H

#include "types.h"
#include <cstdint>
#include <random>

namespace gomoku {

/**
 * @brief Zobrist哈希生成器
 *
 * 使用Zobrist哈希算法为棋局状态生成64位哈希值
 * 特点：
 * - 静态随机数表初始化一次
 * - 支持增量更新（XOR操作）
 * - 碰撞概率极低（2^-64）
 */
class ZobristHash {
public:
    // ========================================================================
    // 初始化
    // ========================================================================

    /**
     * @brief 初始化Zobrist随机数表（单例模式）
     *
     * 在第一次调用时自动初始化，生成随机数表
     * 线程安全（使用static初始化）
     */
    static void initialize();

    /**
     * @brief 获取指定位置和颜色的Zobrist值
     * @param row 行坐标 [0, 14]
     * @param col 列坐标 [0, 14]
     * @param color 棋子颜色（BLACK或WHITE）
     * @return 64位哈希值
     *
     * 注意：EMPTY颜色返回0（不影响哈希）
     */
    static uint64_t get(int row, int col, StoneColor color);

    /**
     * @brief 计算完整棋盘的哈希值（用于验证）
     * @param board 棋盘状态二维数组
     * @return 完整棋盘的哈希值
     *
     * 仅用于测试和验证，实际使用中应使用增量更新
     */
    static uint64_t computeHash(const StoneColor board[BOARD_SIZE][BOARD_SIZE]);

private:
    // ========================================================================
    // 随机数表
    // ========================================================================

    /// Zobrist随机数表: [row][col][color]
    /// color: 0=EMPTY(unused), 1=BLACK, 2=WHITE
    static uint64_t table_[BOARD_SIZE][BOARD_SIZE][3];

    /// 初始化标志
    static bool initialized_;

    /**
     * @brief 生成随机64位数
     * @param gen 随机数生成器
     * @return 64位随机数
     */
    static uint64_t randomUint64(std::mt19937_64& gen);
};

} // namespace gomoku

#endif // GOMOKU_ZOBRIST_H
