/**
 * @file move.h
 * @brief 五子棋AI对战系统 - 落子类定义
 * @version 1.0.0
 * @date 2025-11-19
 */

#ifndef GOMOKU_MOVE_H
#define GOMOKU_MOVE_H

#include "types.h"
#include <ctime>

namespace gomoku {

/**
 * @brief 落子动作
 *
 * 表示游戏中的一次落子，包含位置、玩家、序号和时间戳
 */
class Move {
public:
    // ========================================================================
    // 构造函数
    // ========================================================================

    /**
     * @brief 默认构造函数
     */
    Move();

    /**
     * @brief 构造函数
     * @param pos 落子位置
     * @param player 落子方颜色
     * @param seq 落子序号（从1开始）
     */
    Move(Position pos, StoneColor player, int seq);

    // ========================================================================
    // 访问器
    // ========================================================================

    /**
     * @brief 获取落子位置
     * @return 位置坐标
     */
    Position getPosition() const;

    /**
     * @brief 获取落子方
     * @return 棋子颜色
     */
    StoneColor getPlayer() const;

    /**
     * @brief 获取序号
     * @return 落子序号
     */
    int getSequenceNumber() const;

    /**
     * @brief 获取时间戳
     * @return UNIX时间戳
     */
    std::time_t getTimestamp() const;

    // ========================================================================
    // 验证
    // ========================================================================

    /**
     * @brief 验证落子是否有效
     * @return true如果位置有效且玩家不为EMPTY
     */
    bool isValid() const;

    // ========================================================================
    // 比较运算符
    // ========================================================================

    bool operator==(const Move& other) const;
    bool operator!=(const Move& other) const;

private:
    Position position_;         ///< 落子位置
    StoneColor player_;         ///< 落子方
    int sequenceNumber_;        ///< 落子序号
    std::time_t timestamp_;     ///< 时间戳
};

} // namespace gomoku

#endif // GOMOKU_MOVE_H
