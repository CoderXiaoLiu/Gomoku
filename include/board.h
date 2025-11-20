/**
 * @file board.h
 * @brief 五子棋AI对战系统 - 棋盘类接口定义
 * @version 1.0.0
 * @date 2025-11-19
 *
 * 定义棋盘的数据结构和操作接口
 */

#ifndef GOMOKU_BOARD_H
#define GOMOKU_BOARD_H

#include "types.h"
#include "move.h"
#include "zobrist.h"
#include <vector>
#include <optional>
#include <string>
#include <cstdint>

namespace gomoku {

/**
 * @brief 五子棋棋盘
 *
 * 表示15×15的五子棋棋盘，管理棋子状态和落子历史
 */
class Board {
public:
    // ========================================================================
    // 构造与初始化
    // ========================================================================

    /**
     * @brief 构造函数 - 初始化为空棋盘
     */
    Board();

    /**
     * @brief 重置棋盘到初始状态
     */
    void reset();

    // ========================================================================
    // 落子操作
    // ========================================================================

    /**
     * @brief 在指定位置放置棋子
     * @param row 行坐标 [0, 14]
     * @param col 列坐标 [0, 14]
     * @param color 棋子颜色（BLACK或WHITE）
     * @return true如果落子成功，false如果位置无效或已占据
     */
    bool placeStone(int row, int col, StoneColor color);

    /**
     * @brief 检查位置是否可以落子
     * @param row 行坐标
     * @param col 列坐标
     * @return true如果位置在棋盘内且为空
     */
    bool isValidMove(int row, int col) const;

    // ========================================================================
    // 状态查询
    // ========================================================================

    /**
     * @brief 获取指定位置的棋子颜色
     * @param row 行坐标 [0, 14]
     * @param col 列坐标 [0, 14]
     * @return 该位置的棋子颜色
     */
    StoneColor get(int row, int col) const;

    /**
     * @brief 获取所有空位（用于AI搜索）
     * @return 所有EMPTY位置的坐标列表
     */
    std::vector<Position> getEmptyPositions() const;

    /**
     * @brief 获取当前已落子数
     * @return 已落子数量
     */
    int getMoveCount() const;

    /**
     * @brief 判断棋盘是否已满
     * @return true如果所有位置都被占据
     */
    bool isFull() const;

    // ========================================================================
    // 获胜检测
    // ========================================================================

    /**
     * @brief 检测是否存在获胜方
     * @return WinResult结构，包含获胜信息和获胜线
     *
     * 检测所有方向（横、竖、两对角线）的五连
     */
    WinResult checkWin() const;

    // ========================================================================
    // 历史管理
    // ========================================================================

    /**
     * @brief 获取落子历史
     * @return 落子历史的常量引用
     */
    const std::vector<Move>& getHistory() const;

    /**
     * @brief 获取最后一步落子位置（用于UI高亮）
     * @return 最后一步的位置，如果无历史则返回nullopt
     */
    std::optional<Position> getLastMove() const;

    /**
     * @brief 撤销最后一步
     * @return true如果撤销成功，false如果无历史可撤销
     */
    bool undo();

    // ========================================================================
    // 辅助功能
    // ========================================================================

    /**
     * @brief 复制棋盘状态（用于AI搜索时的状态模拟）
     * @return 当前棋盘的深拷贝
     */
    Board clone() const;

    /**
     * @brief 导出历史为字符串（调试用）
     * @return 历史记录的可读字符串
     */
    std::string exportHistory() const;

    /**
     * @brief 获取当前棋局的Zobrist哈希值
     * @return 64位哈希值
     *
     * 用于置换表的键值，支持快速查询
     */
    uint64_t getHash() const;

private:
    // ========================================================================
    // 私有辅助方法
    // ========================================================================

    /**
     * @brief 检测指定位置和方向上是否存在五连
     * @param startRow 起始行
     * @param startCol 起始列
     * @param dir 检测方向
     * @param color 检测的棋子颜色
     * @return 如果存在五连，返回五个位置；否则返回空vector
     */
    std::vector<Position> checkDirection(int startRow, int startCol,
                                          Direction dir, StoneColor color) const;

    /**
     * @brief 获取方向的偏移量
     * @param dir 方向
     * @return (rowDelta, colDelta)
     */
    std::pair<int, int> getDirectionOffset(Direction dir) const;

    // ========================================================================
    // 成员变量
    // ========================================================================

    StoneColor grid_[BOARD_SIZE][BOARD_SIZE];  ///< 棋盘网格
    std::vector<Move> moveHistory_;            ///< 落子历史
    std::optional<Position> lastMove_;         ///< 最后一步位置
    uint64_t zobristHash_;                     ///< Zobrist哈希值（增量维护）
};

} // namespace gomoku

#endif // GOMOKU_BOARD_H
