/**
 * @file test_types.cpp
 * @brief 五子棋AI对战系统 - 基础类型单元测试
 */

#include <gtest/gtest.h>
#include "types.h"

using namespace gomoku;

// ============================================================================
// Position 测试
// ============================================================================

TEST(PositionTest, DefaultConstructor) {
    Position pos;
    EXPECT_EQ(pos.row, -1);
    EXPECT_EQ(pos.col, -1);
    EXPECT_FALSE(pos.isValid());
}

TEST(PositionTest, ParameterizedConstructor) {
    Position pos(7, 7);
    EXPECT_EQ(pos.row, 7);
    EXPECT_EQ(pos.col, 7);
    EXPECT_TRUE(pos.isValid());
}

TEST(PositionTest, IsValidBoundaryCheck) {
    // Valid positions
    EXPECT_TRUE(Position(0, 0).isValid());
    EXPECT_TRUE(Position(14, 14).isValid());
    EXPECT_TRUE(Position(7, 7).isValid());

    // Invalid positions
    EXPECT_FALSE(Position(-1, 0).isValid());
    EXPECT_FALSE(Position(0, -1).isValid());
    EXPECT_FALSE(Position(15, 0).isValid());
    EXPECT_FALSE(Position(0, 15).isValid());
    EXPECT_FALSE(Position(-1, -1).isValid());
    EXPECT_FALSE(Position(15, 15).isValid());
}

TEST(PositionTest, EqualityOperator) {
    Position pos1(5, 5);
    Position pos2(5, 5);
    Position pos3(5, 6);

    EXPECT_TRUE(pos1 == pos2);
    EXPECT_FALSE(pos1 == pos3);
    EXPECT_TRUE(pos1 != pos3);
    EXPECT_FALSE(pos1 != pos2);
}

TEST(PositionTest, LessThanOperator) {
    Position pos1(3, 5);
    Position pos2(4, 2);
    Position pos3(3, 7);

    EXPECT_TRUE(pos1 < pos2);     // Different rows
    EXPECT_TRUE(pos1 < pos3);     // Same row, different cols
    EXPECT_FALSE(pos2 < pos1);
}

// ============================================================================
// StoneColor 测试
// ============================================================================

TEST(StoneColorTest, EnumValues) {
    EXPECT_EQ(static_cast<uint8_t>(StoneColor::EMPTY), 0);
    EXPECT_EQ(static_cast<uint8_t>(StoneColor::BLACK), 1);
    EXPECT_EQ(static_cast<uint8_t>(StoneColor::WHITE), 2);
}

TEST(StoneColorTest, OpponentFunction) {
    EXPECT_EQ(opponent(StoneColor::BLACK), StoneColor::WHITE);
    EXPECT_EQ(opponent(StoneColor::WHITE), StoneColor::BLACK);
    EXPECT_EQ(opponent(StoneColor::EMPTY), StoneColor::EMPTY);
}

TEST(StoneColorTest, ToStringFunction) {
    EXPECT_STREQ(toString(StoneColor::EMPTY), "Empty");
    EXPECT_STREQ(toString(StoneColor::BLACK), "Black");
    EXPECT_STREQ(toString(StoneColor::WHITE), "White");
}

// ============================================================================
// GameStatus 测试
// ============================================================================

TEST(GameStatusTest, ToStringFunction) {
    EXPECT_STREQ(toString(GameStatus::NOT_STARTED), "Not Started");
    EXPECT_STREQ(toString(GameStatus::ONGOING), "Ongoing");
    EXPECT_STREQ(toString(GameStatus::BLACK_WIN), "Black Wins");
    EXPECT_STREQ(toString(GameStatus::WHITE_WIN), "White Wins");
    EXPECT_STREQ(toString(GameStatus::DRAW), "Draw");
}

// ============================================================================
// Difficulty 测试
// ============================================================================

TEST(DifficultyTest, ToStringFunction) {
    EXPECT_STREQ(toString(Difficulty::BEGINNER), "Beginner");
    EXPECT_STREQ(toString(Difficulty::INTERMEDIATE), "Intermediate");
    EXPECT_STREQ(toString(Difficulty::ADVANCED), "Advanced");
}

// ============================================================================
// Direction 测试
// ============================================================================

TEST(DirectionTest, ToStringFunction) {
    EXPECT_STREQ(toString(Direction::HORIZONTAL), "Horizontal");
    EXPECT_STREQ(toString(Direction::VERTICAL), "Vertical");
    EXPECT_STREQ(toString(Direction::DIAG_MAIN), "Diagonal Main");
    EXPECT_STREQ(toString(Direction::DIAG_ANTI), "Diagonal Anti");
}

// ============================================================================
// Pattern 测试
// ============================================================================

TEST(PatternTest, ToStringFunction) {
    EXPECT_STREQ(toString(Pattern::FIVE), "Five");
    EXPECT_STREQ(toString(Pattern::OPEN_FOUR), "Open Four");
    EXPECT_STREQ(toString(Pattern::FOUR), "Four");
    EXPECT_STREQ(toString(Pattern::OPEN_THREE), "Open Three");
    EXPECT_STREQ(toString(Pattern::THREE), "Three");
    EXPECT_STREQ(toString(Pattern::OPEN_TWO), "Open Two");
    EXPECT_STREQ(toString(Pattern::TWO), "Two");
    EXPECT_STREQ(toString(Pattern::ONE), "One");
    EXPECT_STREQ(toString(Pattern::NONE), "None");
}

// ============================================================================
// WinResult 测试
// ============================================================================

TEST(WinResultTest, NoWinnerFactory) {
    WinResult result = WinResult::noWinner();
    EXPECT_FALSE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::EMPTY);
    EXPECT_TRUE(result.winningLine.empty());
}

TEST(WinResultTest, WinFactory) {
    std::vector<Position> line = {
        Position(0, 0), Position(0, 1), Position(0, 2),
        Position(0, 3), Position(0, 4)
    };

    WinResult result = WinResult::win(StoneColor::BLACK, line);
    EXPECT_TRUE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::BLACK);
    EXPECT_EQ(result.winningLine.size(), 5);
    EXPECT_EQ(result.winningLine[0], Position(0, 0));
    EXPECT_EQ(result.winningLine[4], Position(0, 4));
}

// ============================================================================
// GameConfig 测试
// ============================================================================

TEST(GameConfigTest, DefaultConfig) {
    GameConfig config = GameConfig::defaultConfig();
    EXPECT_EQ(config.playerColor, StoneColor::BLACK);
    EXPECT_EQ(config.aiDifficulty, Difficulty::INTERMEDIATE);
    EXPECT_EQ(config.maxTimePerMove, DEFAULT_MAX_TIME_MS);
    EXPECT_EQ(config.maxTimePerMove, 5000);
}

TEST(GameConfigTest, CustomConfig) {
    GameConfig config{
        StoneColor::WHITE,
        Difficulty::ADVANCED,
        3000
    };

    EXPECT_EQ(config.playerColor, StoneColor::WHITE);
    EXPECT_EQ(config.aiDifficulty, Difficulty::ADVANCED);
    EXPECT_EQ(config.maxTimePerMove, 3000);
}

// ============================================================================
// Constants 测试
// ============================================================================

TEST(ConstantsTest, BoardSizeConstant) {
    EXPECT_EQ(BOARD_SIZE, 15);
}

TEST(ConstantsTest, WinCountConstant) {
    EXPECT_EQ(WIN_COUNT, 5);
}

TEST(ConstantsTest, DefaultMaxTimeConstant) {
    EXPECT_EQ(DEFAULT_MAX_TIME_MS, 5000);
}

// ============================================================================
// Integration Tests
// ============================================================================

TEST(TypesIntegrationTest, PositionInVector) {
    std::vector<Position> positions;
    positions.push_back(Position(0, 0));
    positions.push_back(Position(1, 1));
    positions.push_back(Position(2, 2));

    EXPECT_EQ(positions.size(), 3);
    EXPECT_TRUE(positions[0] == Position(0, 0));
    EXPECT_TRUE(positions[1] == Position(1, 1));
}

TEST(TypesIntegrationTest, OpponentToggle) {
    StoneColor current = StoneColor::BLACK;
    current = opponent(current);
    EXPECT_EQ(current, StoneColor::WHITE);

    current = opponent(current);
    EXPECT_EQ(current, StoneColor::BLACK);
}

// Main function is provided by gtest_main
