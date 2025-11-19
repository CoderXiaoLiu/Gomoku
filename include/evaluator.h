/**
 * @file evaluator.h
 * @brief 五子棋AI对战系统 - 局面评估器接口
 * @version 1.0.0
 * @date 2025-11-19
 *
 * 定义五元组算法的评估器接口
 */

#ifndef GOMOKU_EVALUATOR_H
#define GOMOKU_EVALUATOR_H

#include "types.h"
#include "board.h"
#include <map>
#include <vector>

namespace gomoku {

/**
 * @brief 五元组评估器
 *
 * 实现基于五元组的局面评估算法
 * 评估每个位置周围四个方向的五元组模式，计算总分
 */
class Evaluator {
public:
    // ========================================================================
    // 构造函数
    // ========================================================================

    /**
     * @brief 构造函数 - 初始化棋型评分表
     */
    Evaluator();

    // ========================================================================
    // 评估接口
    // ========================================================================

    /**
     * @brief 评估整个局面的得分（某方视角）
     * @param board 当前棋盘
     * @param player 评估视角的玩家颜色
     * @return 评分（正数表示player优势，负数表示劣势）
     *
     * 计算方法: player总分 - opponent总分
     */
    int evaluate(const Board& board, StoneColor player) const;

    /**
     * @brief 评估单个位置的得分（落子后的价值）
     * @param board 当前棋盘
     * @param pos 评估位置
     * @param player 落子方
     * @return 该位置的评分
     *
     * 计算该位置四个方向的五元组评分之和
     */
    int evaluatePosition(const Board& board, const Position& pos,
                         StoneColor player) const;

    /**
     * @brief 评估某条线上的五元组得分
     * @param board 当前棋盘
     * @param pos 中心位置
     * @param dir 方向（横/竖/两对角）
     * @param player 评估方
     * @return 该方向上的评分
     */
    int evaluateLine(const Board& board, const Position& pos,
                     Direction dir, StoneColor player) const;

    // ========================================================================
    // 棋型识别
    // ========================================================================

    /**
     * @brief 识别五元组序列的棋型
     * @param sequence 5个位置的棋子序列
     * @param player 评估视角的玩家
     * @return 识别出的棋型
     *
     * 示例:
     * - [●●●●●] -> FIVE (成五)
     * - [_●●●●_] -> OPEN_FOUR (活四)
     * - [○●●●●_] -> FOUR (冲四)
     */
    Pattern detectPattern(const std::vector<StoneColor>& sequence,
                          StoneColor player) const;

    /**
     * @brief 获取棋型对应的评分
     * @param pattern 棋型
     * @return 评分值
     */
    int getPatternScore(Pattern pattern) const;

    // ========================================================================
    // 配置
    // ========================================================================

    /**
     * @brief 自定义棋型评分（高级功能，用于调优）
     * @param pattern 棋型
     * @param score 新的评分值
     */
    void setPatternScore(Pattern pattern, int score);

private:
    // ========================================================================
    // 私有辅助方法
    // ========================================================================

    /**
     * @brief 初始化棋型评分表
     *
     * 默认评分:
     * - FIVE: 100000 (已获胜)
     * - OPEN_FOUR: 10000 (下一步必胜)
     * - FOUR: 1000 (冲四)
     * - OPEN_THREE: 1000 (活三)
     * - THREE: 100 (眠三)
     * - OPEN_TWO: 100 (活二)
     * - TWO: 10 (眠二)
     * - ONE: 1 (单子)
     */
    void initializePatternScores();

    /**
     * @brief 从棋盘提取指定方向的五元组序列
     * @param board 棋盘
     * @param pos 中心位置
     * @param dir 方向
     * @param length 提取长度（通常为5）
     * @return 棋子颜色序列
     */
    std::vector<StoneColor> extractSequence(const Board& board,
                                             const Position& pos,
                                             Direction dir,
                                             int length) const;

    /**
     * @brief 计算某方所有位置的总评分
     * @param board 棋盘
     * @param player 玩家
     * @return 总评分
     */
    int evaluatePlayer(const Board& board, StoneColor player) const;

    // ========================================================================
    // 成员变量
    // ========================================================================

    std::map<Pattern, int> patternScores_;  ///< 棋型评分映射表
};

} // namespace gomoku

#endif // GOMOKU_EVALUATOR_H
