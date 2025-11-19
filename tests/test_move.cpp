/**
 * @file test_move.cpp
 * @brief 五子棋AI对战系统 - Move类单元测试
 */

#include <gtest/gtest.h>
#include "move.h"
#include <thread>
#include <chrono>

using namespace gomoku;

// ============================================================================
// 构造函数测试
// ============================================================================

TEST(MoveTest, DefaultConstructor) {
    Move move;
    EXPECT_EQ(move.getPosition(), Position(-1, -1));
    EXPECT_EQ(move.getPlayer(), StoneColor::EMPTY);
    EXPECT_EQ(move.getSequenceNumber(), 0);
    EXPECT_FALSE(move.isValid());
}

TEST(MoveTest, ParameterizedConstructor) {
    Position pos(7, 7);
    Move move(pos, StoneColor::BLACK, 1);

    EXPECT_EQ(move.getPosition(), pos);
    EXPECT_EQ(move.getPlayer(), StoneColor::BLACK);
    EXPECT_EQ(move.getSequenceNumber(), 1);
    EXPECT_TRUE(move.isValid());
}

TEST(MoveTest, ConstructorWithWhitePlayer) {
    Position pos(3, 5);
    Move move(pos, StoneColor::WHITE, 2);

    EXPECT_EQ(move.getPosition().row, 3);
    EXPECT_EQ(move.getPosition().col, 5);
    EXPECT_EQ(move.getPlayer(), StoneColor::WHITE);
    EXPECT_EQ(move.getSequenceNumber(), 2);
    EXPECT_TRUE(move.isValid());
}

TEST(MoveTest, TimestampIsSet) {
    std::time_t before = std::time(nullptr);
    Move move(Position(7, 7), StoneColor::BLACK, 1);
    std::time_t after = std::time(nullptr);

    std::time_t timestamp = move.getTimestamp();
    EXPECT_GE(timestamp, before);
    EXPECT_LE(timestamp, after);
}

// ============================================================================
// 访问器测试
// ============================================================================

TEST(MoveTest, GetPosition) {
    Position pos(10, 12);
    Move move(pos, StoneColor::BLACK, 5);

    Position retrieved = move.getPosition();
    EXPECT_EQ(retrieved.row, 10);
    EXPECT_EQ(retrieved.col, 12);
}

TEST(MoveTest, GetPlayer) {
    Move blackMove(Position(0, 0), StoneColor::BLACK, 1);
    Move whiteMove(Position(1, 1), StoneColor::WHITE, 2);

    EXPECT_EQ(blackMove.getPlayer(), StoneColor::BLACK);
    EXPECT_EQ(whiteMove.getPlayer(), StoneColor::WHITE);
}

TEST(MoveTest, GetSequenceNumber) {
    Move move1(Position(7, 7), StoneColor::BLACK, 1);
    Move move2(Position(7, 8), StoneColor::WHITE, 15);
    Move move3(Position(8, 7), StoneColor::BLACK, 100);

    EXPECT_EQ(move1.getSequenceNumber(), 1);
    EXPECT_EQ(move2.getSequenceNumber(), 15);
    EXPECT_EQ(move3.getSequenceNumber(), 100);
}

TEST(MoveTest, GetTimestamp) {
    Move move(Position(7, 7), StoneColor::BLACK, 1);
    std::time_t timestamp = move.getTimestamp();

    // Timestamp should be a reasonable Unix timestamp
    EXPECT_GT(timestamp, 1000000000);  // After year 2001
    EXPECT_LT(timestamp, 2000000000);  // Before year 2033
}

// ============================================================================
// 验证测试
// ============================================================================

TEST(MoveTest, IsValidWithValidMove) {
    Move move(Position(7, 7), StoneColor::BLACK, 1);
    EXPECT_TRUE(move.isValid());
}

TEST(MoveTest, IsValidWithInvalidPosition) {
    // Invalid position (out of bounds)
    Move move1(Position(-1, 0), StoneColor::BLACK, 1);
    EXPECT_FALSE(move1.isValid());

    Move move2(Position(0, -1), StoneColor::WHITE, 1);
    EXPECT_FALSE(move2.isValid());

    Move move3(Position(15, 0), StoneColor::BLACK, 1);
    EXPECT_FALSE(move3.isValid());

    Move move4(Position(0, 15), StoneColor::WHITE, 1);
    EXPECT_FALSE(move4.isValid());
}

TEST(MoveTest, IsValidWithEmptyPlayer) {
    // EMPTY player should be invalid
    Move move(Position(7, 7), StoneColor::EMPTY, 1);
    EXPECT_FALSE(move.isValid());
}

TEST(MoveTest, IsValidWithZeroSequence) {
    // Sequence number must be positive
    Move move(Position(7, 7), StoneColor::BLACK, 0);
    EXPECT_FALSE(move.isValid());
}

TEST(MoveTest, IsValidWithNegativeSequence) {
    // Negative sequence number should be invalid
    Move move(Position(7, 7), StoneColor::BLACK, -1);
    EXPECT_FALSE(move.isValid());
}

TEST(MoveTest, IsValidDefaultConstructor) {
    // Default constructor creates invalid move
    Move move;
    EXPECT_FALSE(move.isValid());
}

// ============================================================================
// 比较运算符测试
// ============================================================================

TEST(MoveTest, EqualityOperatorSameMoves) {
    Move move1(Position(7, 7), StoneColor::BLACK, 1);
    Move move2(Position(7, 7), StoneColor::BLACK, 1);

    EXPECT_TRUE(move1 == move2);
    EXPECT_FALSE(move1 != move2);
}

TEST(MoveTest, EqualityOperatorDifferentPositions) {
    Move move1(Position(7, 7), StoneColor::BLACK, 1);
    Move move2(Position(7, 8), StoneColor::BLACK, 1);

    EXPECT_FALSE(move1 == move2);
    EXPECT_TRUE(move1 != move2);
}

TEST(MoveTest, EqualityOperatorDifferentPlayers) {
    Move move1(Position(7, 7), StoneColor::BLACK, 1);
    Move move2(Position(7, 7), StoneColor::WHITE, 1);

    EXPECT_FALSE(move1 == move2);
    EXPECT_TRUE(move1 != move2);
}

TEST(MoveTest, EqualityOperatorDifferentSequences) {
    Move move1(Position(7, 7), StoneColor::BLACK, 1);
    Move move2(Position(7, 7), StoneColor::BLACK, 2);

    EXPECT_FALSE(move1 == move2);
    EXPECT_TRUE(move1 != move2);
}

TEST(MoveTest, EqualityOperatorDifferentTimestamps) {
    Move move1(Position(7, 7), StoneColor::BLACK, 1);

    // Sleep to ensure different timestamp
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    Move move2(Position(7, 7), StoneColor::BLACK, 1);

    // Equality should NOT compare timestamps
    EXPECT_TRUE(move1 == move2);
    EXPECT_FALSE(move1 != move2);
}

// ============================================================================
// 边界测试
// ============================================================================

TEST(MoveTest, BoundaryPositions) {
    // Test all corner positions
    Move topLeft(Position(0, 0), StoneColor::BLACK, 1);
    Move topRight(Position(0, 14), StoneColor::BLACK, 2);
    Move bottomLeft(Position(14, 0), StoneColor::BLACK, 3);
    Move bottomRight(Position(14, 14), StoneColor::BLACK, 4);

    EXPECT_TRUE(topLeft.isValid());
    EXPECT_TRUE(topRight.isValid());
    EXPECT_TRUE(bottomLeft.isValid());
    EXPECT_TRUE(bottomRight.isValid());
}

TEST(MoveTest, LargeSequenceNumber) {
    // Test with very large sequence number (full game is max 225 moves)
    Move move(Position(7, 7), StoneColor::BLACK, 225);
    EXPECT_TRUE(move.isValid());
    EXPECT_EQ(move.getSequenceNumber(), 225);
}

// ============================================================================
// 集成测试
// ============================================================================

TEST(MoveTest, SimulateGameSequence) {
    // Simulate first few moves of a game
    std::vector<Move> moves;

    moves.emplace_back(Position(7, 7), StoneColor::BLACK, 1);
    moves.emplace_back(Position(7, 8), StoneColor::WHITE, 2);
    moves.emplace_back(Position(8, 7), StoneColor::BLACK, 3);
    moves.emplace_back(Position(8, 8), StoneColor::WHITE, 4);

    EXPECT_EQ(moves.size(), 4);

    for (const auto& move : moves) {
        EXPECT_TRUE(move.isValid());
    }

    EXPECT_EQ(moves[0].getPlayer(), StoneColor::BLACK);
    EXPECT_EQ(moves[1].getPlayer(), StoneColor::WHITE);
    EXPECT_EQ(moves[2].getPlayer(), StoneColor::BLACK);
    EXPECT_EQ(moves[3].getPlayer(), StoneColor::WHITE);
}

TEST(MoveTest, MoveInVector) {
    // Test that Move works correctly in STL containers
    std::vector<Move> history;

    for (int i = 0; i < 10; ++i) {
        StoneColor player = (i % 2 == 0) ? StoneColor::BLACK : StoneColor::WHITE;
        history.emplace_back(Position(i, i), player, i + 1);
    }

    EXPECT_EQ(history.size(), 10);
    EXPECT_EQ(history[0].getSequenceNumber(), 1);
    EXPECT_EQ(history[9].getSequenceNumber(), 10);
}

// Main function is provided by gtest_main
