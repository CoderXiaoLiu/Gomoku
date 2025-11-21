/**
 * @file timer.cpp
 * @brief 五子棋AI对战系统 - 计时器组件实现
 */

#include "timer.h"
#include <algorithm>

namespace gomoku {

// ============================================================================
// 构造函数
// ============================================================================

Timer::Timer(int timeLimitSeconds)
    : timeLimit_(timeLimitSeconds),
      startTime_(),
      pausedRemaining_(timeLimitSeconds),
      isRunning_(false) {
}

// ============================================================================
// 计时控制
// ============================================================================

void Timer::start() {
    startTime_ = Clock::now();
    pausedRemaining_ = timeLimit_;
    isRunning_ = true;
}

void Timer::pause() {
    if (isRunning_) {
        pausedRemaining_ = getRemainingTime();
        isRunning_ = false;
    }
}

void Timer::resume() {
    if (!isRunning_) {
        // 从当前剩余时间重新开始
        startTime_ = Clock::now();
        // 调整startTime_，使得从现在开始倒计时pausedRemaining_秒
        isRunning_ = true;
    }
}

void Timer::reset() {
    isRunning_ = false;
    pausedRemaining_ = timeLimit_;
}

// ============================================================================
// 状态查询
// ============================================================================

int Timer::getRemainingTime() const {
    if (!isRunning_) {
        // 暂停或未启动，返回暂停时的剩余时间
        return pausedRemaining_;
    }

    // 正在运行，计算实际剩余时间
    auto now = Clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - startTime_);
    int remaining = pausedRemaining_ - static_cast<int>(elapsed.count());

    return std::max(0, remaining);
}

bool Timer::isTimeout() const {
    return getRemainingTime() <= 0;
}

bool Timer::isRunning() const {
    return isRunning_;
}

int Timer::getTimeLimit() const {
    return timeLimit_;
}

} // namespace gomoku
