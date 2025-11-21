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
#include "timer.h"
#include <memory>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>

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

    /**
     * @brief 析构函数
     *
     * 确保预计算线程正确结束
     */
    ~Game();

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
     * @brief 玩家落子（仅落子，不触发AI）
     * @param row 行坐标 [0, 14]
     * @param col 列坐标 [0, 14]
     * @return true如果落子成功，false如果非法
     *
     * 用于UI层面需要在玩家落子和AI落子之间插入操作的场景
     */
    bool playerMoveOnly(int row, int col);

    /**
     * @brief 如果轮到AI，让AI落子
     * @return true如果AI落子成功
     */
    bool makeAIMoveIfNeeded();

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

    // ========================================================================
    // AI预计算（优化超时响应）
    // ========================================================================

    /**
     * @brief 开始为玩家预计算最佳落子
     *
     * 在玩家思考期间，AI在后台为玩家预先计算最佳落子位置，
     * 如果玩家超时，可以立即使用预计算的结果，避免额外等待
     */
    void startPrecomputeForPlayer();

    /**
     * @brief 取消预计算
     *
     * 当玩家正常落子时调用，丢弃预计算结果
     */
    void cancelPrecompute();

    /**
     * @brief 检查是否有有效的预计算结果
     * @return true如果预计算完成且有效
     */
    bool hasPrecomputedMove() const;

    /**
     * @brief 获取预计算的落子
     * @return 预计算的Move对象
     */
    Move getPrecomputedMove();

    // ========================================================================
    // 计时器管理
    // ========================================================================

    /**
     * @brief 检查是否启用了计时器
     * @return true如果启用了计时器
     */
    bool hasTimerEnabled() const;

    /**
     * @brief 获取玩家计时器（只读）
     * @return 玩家计时器引用
     */
    const Timer& getPlayerTimer() const;

    /**
     * @brief 获取AI计时器（只读）
     * @return AI计时器引用
     */
    const Timer& getAITimer() const;

    /**
     * @brief 检查当前回合是否超时
     *
     * 如果超时，自动设置游戏状态为TIMEOUT_BLACK或TIMEOUT_WHITE
     */
    void checkTimeout();

    /**
     * @brief 检查最后一步是否是超时自动落子
     * @return true如果最后一步是超时自动落子
     */
    bool wasLastMoveAutoTimeout() const;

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

    /**
     * @brief 切换计时器
     *
     * 暂停当前玩家的计时器，启动对手的计时器
     */
    void switchTimer();

    /**
     * @brief 处理超时
     * @param player 超时的玩家
     */
    void handleTimeout(StoneColor player);

    // ========================================================================
    // 成员变量
    // ========================================================================

    Board board_;                        ///< 棋盘实例
    GameStatus status_;                  ///< 当前游戏状态
    StoneColor currentPlayer_;           ///< 当前回合玩家
    GameConfig config_;                  ///< 游戏配置
    std::unique_ptr<AIPlayer> aiPlayer_; ///< AI实例

    // 计时器
    std::unique_ptr<Timer> playerTimer_; ///< 玩家计时器
    std::unique_ptr<Timer> aiTimer_;     ///< AI计时器

    // 回调
    MoveCallback moveCallback_;          ///< 落子回调
    StatusCallback statusCallback_;      ///< 状态回调

    // 标志
    bool lastMoveWasAutoTimeout_;        ///< 最后一步是否是超时自动落子

    // AI预计算
    std::atomic<bool> precomputeValid_;  ///< 预计算结果是否有效
    std::atomic<bool> cancelPrecompute_; ///< 是否取消预计算
    Move precomputedMove_;               ///< 预计算的落子
    std::mutex precomputeMutex_;         ///< 保护预计算操作
    std::thread precomputeThread_;       ///< 预计算线程
};

} // namespace gomoku

#endif // GOMOKU_GAME_H
