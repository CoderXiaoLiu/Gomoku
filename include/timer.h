/**
 * @file timer.h
 * @brief 五子棋AI对战系统 - 计时器组件
 * @version 1.0.0
 * @date 2025-11-21
 *
 * 提供高精度倒计时功能，用于读秒制时间控制
 */

#ifndef GOMOKU_TIMER_H
#define GOMOKU_TIMER_H

#include <chrono>

namespace gomoku {

/**
 * @brief 计时器类
 *
 * 基于std::chrono::steady_clock实现高精度倒计时
 * 支持启动、暂停、恢复、重置和超时检测
 */
class Timer {
public:
    // ========================================================================
    // 构造函数
    // ========================================================================

    /**
     * @brief 构造函数
     * @param timeLimitSeconds 时间限制（秒）
     */
    explicit Timer(int timeLimitSeconds);

    // ========================================================================
    // 计时控制
    // ========================================================================

    /**
     * @brief 启动计时器
     *
     * 从时间限制开始倒计时
     */
    void start();

    /**
     * @brief 暂停计时器
     *
     * 暂停倒计时，保存当前剩余时间
     */
    void pause();

    /**
     * @brief 恢复计时器
     *
     * 从暂停点继续倒计时
     */
    void resume();

    /**
     * @brief 重置计时器
     *
     * 停止计时并恢复到初始时间限制
     */
    void reset();

    // ========================================================================
    // 状态查询
    // ========================================================================

    /**
     * @brief 获取剩余时间
     * @return 剩余秒数（向上取整）
     *
     * 如果计时器未启动或已暂停，返回暂停时的剩余时间
     */
    int getRemainingTime() const;

    /**
     * @brief 检查是否超时
     * @return true如果剩余时间 <= 0
     */
    bool isTimeout() const;

    /**
     * @brief 检查计时器是否正在运行
     * @return true如果计时器正在运行（未暂停）
     */
    bool isRunning() const;

    /**
     * @brief 获取时间限制
     * @return 初始设定的时间限制（秒）
     */
    int getTimeLimit() const;

private:
    using Clock = std::chrono::steady_clock;
    using TimePoint = std::chrono::time_point<Clock>;

    int timeLimit_;              ///< 时间限制（秒）
    TimePoint startTime_;        ///< 启动时刻
    int pausedRemaining_;        ///< 暂停时的剩余时间（秒）
    bool isRunning_;             ///< 是否正在运行
};

} // namespace gomoku

#endif // GOMOKU_TIMER_H
