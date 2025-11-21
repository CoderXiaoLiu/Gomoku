/**
 * @file test_timer.cpp
 * @brief 五子棋AI对战系统 - Timer类单元测试
 */

#include <gtest/gtest.h>
#include "timer.h"
#include <thread>
#include <chrono>

using namespace gomoku;

// ============================================================================
// 基础功能测试
// ============================================================================

TEST(TimerTest, ConstructorSetsTimeLimit) {
    Timer timer(30);
    EXPECT_EQ(timer.getTimeLimit(), 30);
    EXPECT_FALSE(timer.isRunning());
}

TEST(TimerTest, StartInitializesTimer) {
    Timer timer(30);
    timer.start();

    EXPECT_TRUE(timer.isRunning());
    EXPECT_LE(timer.getRemainingTime(), 30);
    EXPECT_GE(timer.getRemainingTime(), 29);  // 允许一点误差
}

TEST(TimerTest, TimerCountsDown) {
    Timer timer(5);
    timer.start();

    std::this_thread::sleep_for(std::chrono::seconds(2));

    int remaining = timer.getRemainingTime();
    EXPECT_LE(remaining, 3);
    EXPECT_GE(remaining, 2);
}

// ============================================================================
// 暂停/恢复测试
// ============================================================================

TEST(TimerTest, PauseStopsCountdown) {
    Timer timer(10);
    timer.start();

    std::this_thread::sleep_for(std::chrono::seconds(2));
    timer.pause();

    int remainingAfterPause = timer.getRemainingTime();
    EXPECT_FALSE(timer.isRunning());

    std::this_thread::sleep_for(std::chrono::seconds(1));

    // 暂停期间时间不减少
    EXPECT_EQ(timer.getRemainingTime(), remainingAfterPause);
}

TEST(TimerTest, ResumeRestoresCountdown) {
    Timer timer(10);
    timer.start();

    std::this_thread::sleep_for(std::chrono::seconds(2));
    timer.pause();
    int remainingAfterPause = timer.getRemainingTime();

    std::this_thread::sleep_for(std::chrono::seconds(1));
    timer.resume();

    EXPECT_TRUE(timer.isRunning());

    std::this_thread::sleep_for(std::chrono::seconds(1));

    // 恢复后继续倒计时
    int newRemaining = timer.getRemainingTime();
    EXPECT_LT(newRemaining, remainingAfterPause);
}

// ============================================================================
// 重置测试
// ============================================================================

TEST(TimerTest, ResetRestoresInitialTime) {
    Timer timer(30);
    timer.start();

    std::this_thread::sleep_for(std::chrono::seconds(2));
    timer.reset();

    EXPECT_FALSE(timer.isRunning());
    EXPECT_EQ(timer.getRemainingTime(), 30);
}

// ============================================================================
// 超时测试
// ============================================================================

TEST(TimerTest, TimeoutDetection) {
    Timer timer(2);
    timer.start();

    EXPECT_FALSE(timer.isTimeout());

    std::this_thread::sleep_for(std::chrono::seconds(3));

    EXPECT_TRUE(timer.isTimeout());
    EXPECT_EQ(timer.getRemainingTime(), 0);
}

TEST(TimerTest, RemainingTimeNeverNegative) {
    Timer timer(1);
    timer.start();

    std::this_thread::sleep_for(std::chrono::seconds(3));

    EXPECT_EQ(timer.getRemainingTime(), 0);
    EXPECT_TRUE(timer.isTimeout());
}

// ============================================================================
// 边界测试
// ============================================================================

TEST(TimerTest, ZeroTimeLimit) {
    Timer timer(0);
    EXPECT_EQ(timer.getTimeLimit(), 0);

    timer.start();
    EXPECT_TRUE(timer.isTimeout());
}

TEST(TimerTest, LargeTimeLimit) {
    Timer timer(3600);  // 1小时
    timer.start();

    EXPECT_TRUE(timer.isRunning());
    EXPECT_EQ(timer.getRemainingTime(), 3600);
}

// ============================================================================
// 主函数
// ============================================================================

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
