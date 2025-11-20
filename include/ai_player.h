/**
 * @file ai_player.h
 * @brief 五子棋AI对战系统 - AI玩家接口
 * @version 1.0.0
 * @date 2025-11-19
 *
 * 定义AI对手的决策引擎接口
 */

#ifndef GOMOKU_AI_PLAYER_H
#define GOMOKU_AI_PLAYER_H

#include "types.h"
#include "board.h"
#include "move.h"
#include "evaluator.h"
#include "transposition_table.h"
#include <memory>
#include <chrono>
#include <thread>
#include <future>
#include <vector>
#include <atomic>

namespace gomoku {

/**
 * @brief AI玩家/决策引擎
 *
 * 使用五元组评估 + Minimax搜索 + Alpha-Beta剪枝
 * 根据难度级别调整搜索深度和策略
 */
class AIPlayer {
public:
    // ========================================================================
    // 构造函数
    // ========================================================================

    /**
     * @brief 构造函数
     * @param difficulty 难度级别（BEGINNER/INTERMEDIATE/ADVANCED）
     * @param color AI执棋颜色
     * @param maxTimeMs 单步最大思考时间（毫秒）
     */
    AIPlayer(Difficulty difficulty, StoneColor color, int maxTimeMs = DEFAULT_MAX_TIME_MS);

    // ========================================================================
    // 落子决策
    // ========================================================================

    /**
     * @brief 计算最佳落子
     * @param board 当前棋盘状态
     * @return 最佳落子的Move对象
     *
     * 性能要求: 95%情况下5秒内完成
     */
    Move calculateMove(const Board& board);

    /**
     * @brief 评估某个位置的落子价值
     * @param board 当前棋盘
     * @param pos 候选位置
     * @return 该位置的评分
     */
    int evaluatePosition(const Board& board, const Position& pos) const;

    // ========================================================================
    // 配置与状态
    // ========================================================================

    /**
     * @brief 获取当前难度级别
     * @return 难度枚举值
     */
    Difficulty getDifficulty() const;

    /**
     * @brief 获取AI颜色
     * @return 棋子颜色
     */
    StoneColor getColor() const;

    /**
     * @brief 设置最大思考时间
     * @param maxTimeMs 毫秒
     */
    void setMaxTime(int maxTimeMs);

    /**
     * @brief 获取上一步的思考时间
     * @return 毫秒数
     */
    int getLastThinkingTime() const;

    /**
     * @brief 启用/禁用置换表
     * @param enable true启用，false禁用
     *
     * 默认启用。禁用后回退到原始算法（用于对比测试）
     */
    void setEnableTT(bool enable);

    /**
     * @brief 获取置换表统计信息
     * @param hitRate [输出] 命中率
     * @param probes [输出] 总查询次数
     * @param hits [输出] 命中次数
     */
    void getTTStats(double& hitRate, uint64_t& probes, uint64_t& hits) const;

    /**
     * @brief 启用/禁用多线程并行搜索
     * @param enable true启用，false禁用
     *
     * 默认启用。禁用后使用单线程搜索
     */
    void setEnableParallel(bool enable);

    /**
     * @brief 设置线程数量
     * @param numThreads 线程数，0表示自动检测（使用CPU核心数）
     *
     * 默认为0（自动检测）
     */
    void setNumThreads(int numThreads);

    /**
     * @brief 获取实际使用的线程数
     * @return 线程数量
     */
    int getNumThreads() const;

private:
    // ========================================================================
    // 搜索算法
    // ========================================================================

    /**
     * @brief Minimax搜索（带Alpha-Beta剪枝）
     * @param board 当前棋盘
     * @param depth 剩余搜索深度
     * @param alpha Alpha值（MAX玩家的下界）
     * @param beta Beta值（MIN玩家的上界）
     * @param isMaximizing 是否是MAX玩家回合
     * @return 局面评分
     */
    int minimax(Board& board, int depth, int alpha, int beta, bool isMaximizing);

    /**
     * @brief 迭代加深搜索（高级难度）
     * @param board 棋盘
     * @param maxDepth 最大深度
     * @return 最佳落子位置
     */
    Position iterativeDeepening(Board& board, int maxDepth);

    /**
     * @brief 多线程并行搜索（根节点并行化）
     * @param board 棋盘
     * @return 最佳落子
     *
     * 在顶层候选移动中分配多个线程并行搜索
     */
    Move calculateMoveParallel(const Board& board);

    /**
     * @brief 贪心搜索（初级难度）
     * @param board 棋盘
     * @return 评分最高的位置
     */
    Position greedySearch(const Board& board) const;

    // ========================================================================
    // 候选移动生成与排序
    // ========================================================================

    /**
     * @brief 生成候选移动列表
     * @param board 棋盘
     * @return 候选位置列表（优先搜索高价值位置）
     */
    std::vector<Position> generateMoves(const Board& board) const;

    /**
     * @brief 对候选移动按评分排序（提高剪枝效率）
     * @param board 棋盘
     * @param moves 候选位置列表
     * @param player 当前玩家
     */
    void sortMoves(const Board& board, std::vector<Position>& moves,
                   StoneColor player) const;

    /**
     * @brief 检查时间是否超限
     * @return true如果超过maxTimeMs_
     */
    bool isTimeOut() const;

    // ========================================================================
    // 难度配置
    // ========================================================================

    /**
     * @brief 根据难度级别获取搜索深度
     * @return 搜索深度
     */
    int getSearchDepth() const;

    /**
     * @brief 判断是否使用迭代加深
     * @return true如果难度为ADVANCED
     */
    bool useIterativeDeepening() const;

    /**
     * @brief 判断是否使用移动排序
     * @return true如果难度为INTERMEDIATE或ADVANCED
     */
    bool useMoveOrdering() const;

    // ========================================================================
    // 成员变量
    // ========================================================================

    Difficulty difficulty_;                ///< 难度级别
    StoneColor color_;                     ///< AI颜色
    int maxTimeMs_;                        ///< 最大思考时间（毫秒）
    int lastThinkingTime_;                 ///< 上一步实际思考时间
    std::unique_ptr<Evaluator> evaluator_; ///< 评估器实例
    std::unique_ptr<TranspositionTable> tt_; ///< 置换表
    bool enableTT_;                        ///< 是否启用置换表（默认true）
    bool enableParallel_;                  ///< 是否启用多线程并行搜索（默认true）
    int numThreads_;                       ///< 线程数量（0=自动检测）

    // 时间控制
    std::chrono::time_point<std::chrono::steady_clock> startTime_;
};

} // namespace gomoku

#endif // GOMOKU_AI_PLAYER_H
