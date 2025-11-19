/**
 * @file game.h
 * @brief 五子棋AI对战系统 - 游戏控制器接口
 * @version 1.0.0
 * @date 2025-11-19
 *
 * 定义游戏顶层控制逻辑
 */

#ifndef GOMOKU_GAME_H
#define GOMOKU_GAME_H

#include "types.h"
#include "board.h"
#include "ai_player.h"
#include "move.h"
#include <memory>
#include <functional>

namespace gomoku {

/**
 * @brief 游戏控制器
 *
 * 管理游戏状态、回合流程、玩家交互和AI调度
 */
class Game {
public:
    // ========================================================================
    // 回调类型定义
    // ========================================================================

    /// 落子事件回调（用于UI更新）
    using MoveCallback = std::function<void(const Move&)>;

    /// 状态变化回调（用于UI更新）
    using StatusCallback = std::function<void(GameStatus)>;

    // ========================================================================
    // 构造函数
    // ========================================================================

    /**
     * @brief 默认构造函数
     */
    Game();

    // ========================================================================
    // 游戏生命周期
    // ========================================================================

    /**
     * @brief 开始新游戏
     * @param config 游戏配置（玩家颜色、AI难度等）
     *
     * 如果玩家选择WHITE，AI自动先落子
     */
    void startNewGame(const GameConfig& config);

    /**
     * @brief 结束当前游戏
     */
    void endGame();

    // ========================================================================
    // 玩家操作
    // ========================================================================

    /**
     * @brief 玩家落子
     * @param row 行坐标 [0, 14]
     * @param col 列坐标 [0, 14]
     * @return true如果落子成功，false如果非法
     *
     * 落子失败的情况:
     * - 游戏未开始或已结束
     * - 不是玩家回合（AI回合时）
     * - 位置无效或已被占据
     */
    bool playerMove(int row, int col);

    /**
     * @brief 获取AI的落子（自动计算）
     * @return AI的落子Move对象
     *
     * 此方法会调用AIPlayer.calculateMove()
     */
    Move getAIMove();

    // ========================================================================
    // 状态查询
    // ========================================================================

    /**
     * @brief 获取当前游戏状态
     * @return 游戏状态枚举值
     */
    GameStatus getStatus() const;

    /**
     * @brief 获取当前回合玩家
     * @return 当前玩家颜色
     */
    StoneColor getCurrentPlayer() const;

    /**
     * @brief 获取棋盘引用（只读）
     * @return 棋盘常量引用
     */
    const Board& getBoard() const;

    /**
     * @brief 获取游戏配置
     * @return 配置引用
     */
    const GameConfig& getConfig() const;

    /**
     * @brief 判断是否是玩家回合
     * @return true如果当前是玩家回合
     */
    bool isPlayerTurn() const;

    /**
     * @brief 判断是否是AI回合
     * @return true如果当前是AI回合
     */
    bool isAITurn() const;

    // ========================================================================
    // 悔棋功能
    // ========================================================================

    /**
     * @brief 判断是否可以悔棋
     * @return true如果有历史可撤销
     *
     * 悔棋会同时撤销玩家和AI的步骤
     */
    bool canUndo() const;

    /**
     * @brief 悔棋（撤销玩家和AI各一步）
     * @return true如果悔棋成功
     */
    bool undo();

    // ========================================================================
    // 回调注册
    // ========================================================================

    /**
     * @brief 注册落子回调
     * @param callback 回调函数
     */
    void setMoveCallback(MoveCallback callback);

    /**
     * @brief 注册状态变化回调
     * @param callback 回调函数
     */
    void setStatusCallback(StatusCallback callback);

private:
    // ========================================================================
    // 私有辅助方法
    // ========================================================================

    /**
     * @brief 执行一步落子（内部方法）
     * @param row 行
     * @param col 列
     * @param player 玩家
     * @return true如果成功
     */
    bool makeMove(int row, int col, StoneColor player);

    /**
     * @brief 更新游戏状态（检测胜负）
     */
    void updateStatus();

    /**
     * @brief 切换当前玩家
     */
    void switchPlayer();

    /**
     * @brief 触发落子回调
     * @param move 落子
     */
    void notifyMove(const Move& move);

    /**
     * @brief 触发状态变化回调
     */
    void notifyStatusChange();

    // ========================================================================
    // 成员变量
    // ========================================================================

    Board board_;                        ///< 棋盘实例
    GameStatus status_;                  ///< 当前游戏状态
    StoneColor currentPlayer_;           ///< 当前回合玩家
    GameConfig config_;                  ///< 游戏配置
    std::unique_ptr<AIPlayer> aiPlayer_; ///< AI实例

    // 回调
    MoveCallback moveCallback_;          ///< 落子回调
    StatusCallback statusCallback_;      ///< 状态回调
};

} // namespace gomoku

#endif // GOMOKU_GAME_H
