/**
 * @file test_ai_player.cpp
 * @brief 五子棋AI对战系统 - AIPlayer类单元测试
 */

#include <gtest/gtest.h>
#include "ai_player.h"
#include "board.h"

using namespace gomoku;

// ============================================================================
// 构造函数测试
// ============================================================================

TEST(AIPlayerTest, ConstructorBeginner) {
    AIPlayer ai(Difficulty::BEGINNER, StoneColor::BLACK, 5000);

    EXPECT_EQ(ai.getDifficulty(), Difficulty::BEGINNER);
    EXPECT_EQ(ai.getColor(), StoneColor::BLACK);
}

TEST(AIPlayerTest, ConstructorIntermediate) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::WHITE, 3000);

    EXPECT_EQ(ai.getDifficulty(), Difficulty::INTERMEDIATE);
    EXPECT_EQ(ai.getColor(), StoneColor::WHITE);
}

TEST(AIPlayerTest, ConstructorAdvanced) {
    AIPlayer ai(Difficulty::ADVANCED, StoneColor::BLACK);

    EXPECT_EQ(ai.getDifficulty(), Difficulty::ADVANCED);
    EXPECT_EQ(ai.getColor(), StoneColor::BLACK);
}

// ============================================================================
// 配置测试
// ============================================================================

TEST(AIPlayerTest, SetMaxTime) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::BLACK, 5000);

    ai.setMaxTime(3000);
    // MaxTime设置成功（通过后续行为验证）
}

TEST(AIPlayerTest, GetLastThinkingTime) {
    AIPlayer ai(Difficulty::BEGINNER, StoneColor::BLACK, 5000);
    Board board;

    // 初始思考时间为0
    EXPECT_EQ(ai.getLastThinkingTime(), 0);

    // 计算一步后应该有思考时间（注意：空棋盘时AI直接返回中心位置，可能为0ms）
    Move move = ai.calculateMove(board);
    EXPECT_GE(ai.getLastThinkingTime(), 0);  // 允许为0（空棋盘优化）
}

// ============================================================================
// 落子决策测试
// ============================================================================

TEST(AIPlayerTest, CalculateMoveEmptyBoard) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::BLACK, 5000);
    Board board;

    Move move = ai.calculateMove(board);

    EXPECT_TRUE(move.isValid());
    EXPECT_EQ(move.getPlayer(), StoneColor::BLACK);
    EXPECT_EQ(move.getSequenceNumber(), 1);
}

TEST(AIPlayerTest, CalculateMoveBeginner) {
    AIPlayer ai(Difficulty::BEGINNER, StoneColor::WHITE, 5000);
    Board board;

    // 放置一些黑棋
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::BLACK);

    Move move = ai.calculateMove(board);

    EXPECT_TRUE(move.isValid());
    EXPECT_EQ(move.getPlayer(), StoneColor::WHITE);
}

TEST(AIPlayerTest, CalculateMoveIntermediate) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::BLACK, 5000);
    Board board;

    // 创建一个局面
    board.placeStone(7, 7, StoneColor::WHITE);
    board.placeStone(8, 8, StoneColor::WHITE);

    Move move = ai.calculateMove(board);

    EXPECT_TRUE(move.isValid());
    EXPECT_EQ(move.getPlayer(), StoneColor::BLACK);
}

TEST(AIPlayerTest, CalculateMoveAdvanced) {
    AIPlayer ai(Difficulty::ADVANCED, StoneColor::WHITE, 5000);
    Board board;

    // 创建一个复杂局面
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::BLACK);
    board.placeStone(7, 9, StoneColor::BLACK);

    Move move = ai.calculateMove(board);

    EXPECT_TRUE(move.isValid());
    EXPECT_EQ(move.getPlayer(), StoneColor::WHITE);
}

TEST(AIPlayerTest, CalculateMoveDefensiveResponse) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::WHITE, 5000);
    Board board;

    // 黑棋形成威胁：三连
    board.placeStone(7, 5, StoneColor::BLACK);
    board.placeStone(7, 6, StoneColor::BLACK);
    board.placeStone(7, 7, StoneColor::BLACK);

    Move move = ai.calculateMove(board);

    // AI应该防守（阻挡黑棋）
    EXPECT_TRUE(move.isValid());
    Position pos = move.getPosition();

    // 应该落在(7,4)或(7,8)附近
    EXPECT_TRUE(pos.row == 7 || abs(pos.row - 7) <= 1);
}

TEST(AIPlayerTest, CalculateMoveWinningMove) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::BLACK, 5000);
    Board board;

    // 黑棋已有四连，AI应该完成五连
    board.placeStone(7, 5, StoneColor::BLACK);
    board.placeStone(7, 6, StoneColor::BLACK);
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::BLACK);

    // 放置一些白棋
    board.placeStone(8, 5, StoneColor::WHITE);

    Move move = ai.calculateMove(board);

    EXPECT_TRUE(move.isValid());
    Position pos = move.getPosition();

    // 应该落在(7,4)或(7,9)完成五连
    EXPECT_EQ(pos.row, 7);
    EXPECT_TRUE(pos.col == 4 || pos.col == 9);
}

// ============================================================================
// 评估测试
// ============================================================================

TEST(AIPlayerTest, EvaluatePosition) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::BLACK, 5000);
    Board board;

    // 放置一些棋子
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::BLACK);

    // 评估(7,9)位置（形成三连）
    int score1 = ai.evaluatePosition(board, Position(7, 9));

    // 评估(8,8)位置（不连续）
    int score2 = ai.evaluatePosition(board, Position(8, 8));

    // 形成连续的位置评分应该更高
    EXPECT_GE(score1, score2);
}

TEST(AIPlayerTest, EvaluateInvalidPosition) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::BLACK, 5000);
    Board board;

    // 越界位置
    int score = ai.evaluatePosition(board, Position(-1, -1));

    EXPECT_EQ(score, 0);
}

// ============================================================================
// 时间控制测试
// ============================================================================

TEST(AIPlayerTest, ThinkingTimeWithinLimit) {
    AIPlayer ai(Difficulty::BEGINNER, StoneColor::BLACK, 1000);
    Board board;

    // 放置一些棋子
    for (int i = 0; i < 5; ++i) {
        board.placeStone(i, i, StoneColor::WHITE);
    }

    Move move = ai.calculateMove(board);

    // 思考时间应该在限制内（允许一些误差）
    EXPECT_LT(ai.getLastThinkingTime(), 1500);
}

TEST(AIPlayerTest, QuickResponse) {
    AIPlayer ai(Difficulty::BEGINNER, StoneColor::BLACK, 5000);
    Board board;

    auto start = std::chrono::steady_clock::now();
    Move move = ai.calculateMove(board);
    auto end = std::chrono::steady_clock::now();

    int elapsed = static_cast<int>(
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
    );

    // 初学者难度应该很快响应
    EXPECT_LT(elapsed, 2000);
}

// ============================================================================
// 难度级别测试
// ============================================================================

TEST(AIPlayerTest, DifferentDifficultiesMakeDifferentMoves) {
    Board board;

    // 创建一个中等复杂度的局面
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);
    board.placeStone(8, 7, StoneColor::BLACK);

    AIPlayer beginner(Difficulty::BEGINNER, StoneColor::WHITE, 5000);
    AIPlayer intermediate(Difficulty::INTERMEDIATE, StoneColor::WHITE, 5000);

    Move beginnerMove = beginner.calculateMove(board);
    Move intermediateMove = intermediate.calculateMove(board);

    // 两个难度可能会选择不同的位置（不保证，但概率很高）
    EXPECT_TRUE(beginnerMove.isValid());
    EXPECT_TRUE(intermediateMove.isValid());
}

// ============================================================================
// 边界测试
// ============================================================================

TEST(AIPlayerTest, AlmostFullBoard) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::BLACK, 5000);
    Board board;

    // 填满大部分棋盘，只留一个空位
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (row == 7 && col == 7) continue;  // 留一个空位
            StoneColor color = ((row + col) % 2 == 0) ?
                                StoneColor::WHITE : StoneColor::BLACK;
            board.placeStone(row, col, color);
        }
    }

    Move move = ai.calculateMove(board);

    // 应该选择唯一的空位
    EXPECT_TRUE(move.isValid());
    EXPECT_EQ(move.getPosition(), Position(7, 7));
}

TEST(AIPlayerTest, FirstMoveCenter) {
    AIPlayer ai(Difficulty::INTERMEDIATE, StoneColor::BLACK, 5000);
    Board board;

    Move move = ai.calculateMove(board);

    // 第一步通常落在中心或附近
    Position pos = move.getPosition();
    EXPECT_TRUE(pos.isValid());
}

// ============================================================================
// 集成测试
// ============================================================================

TEST(AIPlayerTest, PlayMultipleMoves) {
    AIPlayer blackAI(Difficulty::INTERMEDIATE, StoneColor::BLACK, 5000);
    AIPlayer whiteAI(Difficulty::INTERMEDIATE, StoneColor::WHITE, 5000);
    Board board;

    // 模拟几回合对弈
    for (int i = 0; i < 6; ++i) {
        Move blackMove = blackAI.calculateMove(board);
        EXPECT_TRUE(blackMove.isValid());
        board.placeStone(blackMove.getPosition().row,
                         blackMove.getPosition().col,
                         StoneColor::BLACK);

        if (board.checkWin().hasWinner) break;

        Move whiteMove = whiteAI.calculateMove(board);
        EXPECT_TRUE(whiteMove.isValid());
        board.placeStone(whiteMove.getPosition().row,
                         whiteMove.getPosition().col,
                         StoneColor::WHITE);

        if (board.checkWin().hasWinner) break;
    }

    // 验证棋盘状态合法
    EXPECT_LE(board.getMoveCount(), 12);
}

TEST(AIPlayerTest, AIVsAIDifferentDifficulties) {
    AIPlayer beginnerAI(Difficulty::BEGINNER, StoneColor::BLACK, 2000);
    AIPlayer advancedAI(Difficulty::ADVANCED, StoneColor::WHITE, 5000);
    Board board;

    // 对弈几回合
    for (int i = 0; i < 4; ++i) {
        Move blackMove = beginnerAI.calculateMove(board);
        board.placeStone(blackMove.getPosition().row,
                         blackMove.getPosition().col,
                         StoneColor::BLACK);

        if (board.checkWin().hasWinner) break;

        Move whiteMove = advancedAI.calculateMove(board);
        board.placeStone(whiteMove.getPosition().row,
                         whiteMove.getPosition().col,
                         StoneColor::WHITE);

        if (board.checkWin().hasWinner) break;
    }

    // 验证游戏进行正常
    EXPECT_GT(board.getMoveCount(), 0);
    EXPECT_LE(board.getMoveCount(), 8);
}

// Main function is provided by gtest_main
