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
     * - OPEN_FOUR: 50000 (下一步必胜)
     * - FOUR: 5000 (冲四)
     * - OPEN_THREE: 2000 (活三)
     * - THREE: 200 (眠三)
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
    // 新算法：基于线段的评估（核心方法）
    // ========================================================================

    /**
     * @brief 评估整个棋盘（新算法：基于线段扫描）
     * @param board 棋盘
     * @param player 评估方
     * @return 总评分（无重复计数）
     */
    int evaluateBoard(const Board& board, StoneColor player) const;

    /**
     * @brief 扫描棋盘上所有线段
     * @return 所有线段列表（横15+纵15+对角线）
     */
    std::vector<Line> scanAllLines() const;

    /**
     * @brief 评估一条完整线段
     * @param board 棋盘
     * @param line 线段
     * @param player 评估方
     * @return 该线段的总评分
     */
    int evaluateFullLine(const Board& board, const Line& line,
                          StoneColor player) const;

    /**
     * @brief 提取9格双向窗口
     * @param board 棋盘
     * @param center 中心位置
     * @param dir 方向
     * @return 9格序列（center-4 到 center+4）
     */
    std::vector<StoneColor> extractWindow(const Board& board,
                                           const Position& center,
                                           Direction dir) const;

    /**
     * @brief 将窗口序列转换为匹配字符串
     * @param window 窗口序列
     * @param player 评估方
     * @return 字符串（X=己方, O=对手, _=空, ?=边界）
     */
    std::string convertToString(const std::vector<StoneColor>& window,
                                  StoneColor player) const;

    /**
     * @brief 模式匹配（在窗口字符串中查找最高价值模式）
     * @param windowStr 窗口字符串
     * @return 识别出的棋型
     */
    Pattern matchPattern(const std::string& windowStr) const;

    /**
     * @brief 判断窗口是否匹配模式
     * @param window 窗口字符串
     * @param pattern 模式字符串（支持?通配符）
     * @return true如果匹配
     */
    bool patternMatches(const std::string& window,
                         const std::string& pattern) const;

    // ========================================================================
    // 成员变量
    // ========================================================================

    std::map<Pattern, int> patternScores_;  ///< 棋型评分映射表
};

} // namespace gomoku

#endif // GOMOKU_EVALUATOR_H
