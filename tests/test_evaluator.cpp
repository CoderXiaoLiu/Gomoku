/**
 * @file test_evaluator.cpp
 * @brief 五子棋AI对战系统 - Evaluator类单元测试
 */

#include <gtest/gtest.h>
#include "evaluator.h"
#include "board.h"

using namespace gomoku;

// ============================================================================
// 构造函数和初始化测试
// ============================================================================

TEST(EvaluatorTest, Constructor) {
    Evaluator evaluator;

    // 验证棋型评分已初始化（新评分体系 v2.1.0）
    EXPECT_EQ(evaluator.getPatternScore(Pattern::FIVE), 100000);
    EXPECT_EQ(evaluator.getPatternScore(Pattern::OPEN_FOUR), 50000);  // 改为50000
    EXPECT_EQ(evaluator.getPatternScore(Pattern::FOUR), 5000);        // 改为5000
    EXPECT_EQ(evaluator.getPatternScore(Pattern::OPEN_THREE), 2000);  // 改为2000
    EXPECT_EQ(evaluator.getPatternScore(Pattern::THREE), 200);        // 改为200
    EXPECT_EQ(evaluator.getPatternScore(Pattern::OPEN_TWO), 100);
    EXPECT_EQ(evaluator.getPatternScore(Pattern::TWO), 10);
    EXPECT_EQ(evaluator.getPatternScore(Pattern::ONE), 1);
    EXPECT_EQ(evaluator.getPatternScore(Pattern::NONE), 0);
}

TEST(EvaluatorTest, SetPatternScore) {
    Evaluator evaluator;

    evaluator.setPatternScore(Pattern::OPEN_FOUR, 20000);
    EXPECT_EQ(evaluator.getPatternScore(Pattern::OPEN_FOUR), 20000);
}

// ============================================================================
// 棋型识别测试
// ============================================================================

TEST(EvaluatorTest, DetectPatternFive) {
    Evaluator evaluator;

    // ●●●●●
    std::vector<StoneColor> sequence = {
        StoneColor::BLACK, StoneColor::BLACK, StoneColor::BLACK,
        StoneColor::BLACK, StoneColor::BLACK
    };

    Pattern pattern = evaluator.detectPattern(sequence, StoneColor::BLACK);
    EXPECT_EQ(pattern, Pattern::FIVE);
}

TEST(EvaluatorTest, DetectPatternFour) {
    Evaluator evaluator;

    // ●●●●_
    std::vector<StoneColor> sequence = {
        StoneColor::BLACK, StoneColor::BLACK, StoneColor::BLACK,
        StoneColor::BLACK, StoneColor::EMPTY
    };

    Pattern pattern = evaluator.detectPattern(sequence, StoneColor::BLACK);
    EXPECT_EQ(pattern, Pattern::FOUR);
}

TEST(EvaluatorTest, DetectPatternOpenThree) {
    Evaluator evaluator;

    // ●●●__
    std::vector<StoneColor> sequence = {
        StoneColor::BLACK, StoneColor::BLACK, StoneColor::BLACK,
        StoneColor::EMPTY, StoneColor::EMPTY
    };

    Pattern pattern = evaluator.detectPattern(sequence, StoneColor::BLACK);
    EXPECT_EQ(pattern, Pattern::OPEN_THREE);
}

TEST(EvaluatorTest, DetectPatternThree) {
    Evaluator evaluator;

    // ●●_●_
    std::vector<StoneColor> sequence = {
        StoneColor::BLACK, StoneColor::BLACK, StoneColor::EMPTY,
        StoneColor::BLACK, StoneColor::EMPTY
    };

    Pattern pattern = evaluator.detectPattern(sequence, StoneColor::BLACK);
    EXPECT_EQ(pattern, Pattern::THREE);
}

TEST(EvaluatorTest, DetectPatternOpenTwo) {
    Evaluator evaluator;

    // ●●___
    std::vector<StoneColor> sequence = {
        StoneColor::BLACK, StoneColor::BLACK, StoneColor::EMPTY,
        StoneColor::EMPTY, StoneColor::EMPTY
    };

    Pattern pattern = evaluator.detectPattern(sequence, StoneColor::BLACK);
    EXPECT_EQ(pattern, Pattern::OPEN_TWO);
}

TEST(EvaluatorTest, DetectPatternTwo) {
    Evaluator evaluator;

    // ●_●__
    std::vector<StoneColor> sequence = {
        StoneColor::BLACK, StoneColor::EMPTY, StoneColor::BLACK,
        StoneColor::EMPTY, StoneColor::EMPTY
    };

    Pattern pattern = evaluator.detectPattern(sequence, StoneColor::BLACK);
    EXPECT_EQ(pattern, Pattern::TWO);
}

TEST(EvaluatorTest, DetectPatternOne) {
    Evaluator evaluator;

    // ●____
    std::vector<StoneColor> sequence = {
        StoneColor::BLACK, StoneColor::EMPTY, StoneColor::EMPTY,
        StoneColor::EMPTY, StoneColor::EMPTY
    };

    Pattern pattern = evaluator.detectPattern(sequence, StoneColor::BLACK);
    EXPECT_EQ(pattern, Pattern::ONE);
}

TEST(EvaluatorTest, DetectPatternNone) {
    Evaluator evaluator;

    // _____
    std::vector<StoneColor> sequence = {
        StoneColor::EMPTY, StoneColor::EMPTY, StoneColor::EMPTY,
        StoneColor::EMPTY, StoneColor::EMPTY
    };

    Pattern pattern = evaluator.detectPattern(sequence, StoneColor::BLACK);
    EXPECT_EQ(pattern, Pattern::NONE);
}

TEST(EvaluatorTest, DetectPatternWithOpponent) {
    Evaluator evaluator;

    // ●●○__
    std::vector<StoneColor> sequence = {
        StoneColor::BLACK, StoneColor::BLACK, StoneColor::WHITE,
        StoneColor::EMPTY, StoneColor::EMPTY
    };

    // 有对方棋子，无法形成己方棋型
    Pattern pattern = evaluator.detectPattern(sequence, StoneColor::BLACK);
    EXPECT_EQ(pattern, Pattern::NONE);
}

// ============================================================================
// 位置评估测试
// ============================================================================

TEST(EvaluatorTest, EvaluatePositionEmpty) {
    Evaluator evaluator;
    Board board;

    // 空棋盘中心位置
    Position pos(7, 7);
    int score = evaluator.evaluatePosition(board, pos, StoneColor::BLACK);

    // 空位置评分为0
    EXPECT_EQ(score, 0);
}

TEST(EvaluatorTest, EvaluatePositionWithPiece) {
    Evaluator evaluator;
    Board board;

    // 放置一个棋子
    board.placeStone(7, 7, StoneColor::BLACK);

    Position pos(7, 7);
    int score = evaluator.evaluatePosition(board, pos, StoneColor::BLACK);

    // 单个棋子在四个方向上都有评分
    EXPECT_GT(score, 0);
}

TEST(EvaluatorTest, EvaluatePositionInvalid) {
    Evaluator evaluator;
    Board board;

    // 越界位置
    Position pos(-1, -1);
    int score = evaluator.evaluatePosition(board, pos, StoneColor::BLACK);

    EXPECT_EQ(score, 0);
}

// ============================================================================
// 线评估测试
// ============================================================================

TEST(EvaluatorTest, EvaluateLineHorizontal) {
    Evaluator evaluator;
    Board board;

    // 放置横向三个棋子：(7,5) (7,6) (7,7)
    board.placeStone(7, 5, StoneColor::BLACK);
    board.placeStone(7, 6, StoneColor::BLACK);
    board.placeStone(7, 7, StoneColor::BLACK);

    // 评估(7,5)位置的横向得分
    int score = evaluator.evaluateLine(board, Position(7, 5),
                                        Direction::HORIZONTAL, StoneColor::BLACK);

    // 应该识别出一个棋型
    EXPECT_GT(score, 0);
}

TEST(EvaluatorTest, EvaluateLineVertical) {
    Evaluator evaluator;
    Board board;

    // 放置纵向四个棋子：(5,7) (6,7) (7,7) (8,7)
    board.placeStone(5, 7, StoneColor::BLACK);
    board.placeStone(6, 7, StoneColor::BLACK);
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(8, 7, StoneColor::BLACK);

    // 评估(5,7)位置的纵向得分
    int score = evaluator.evaluateLine(board, Position(5, 7),
                                        Direction::VERTICAL, StoneColor::BLACK);

    EXPECT_GT(score, 0);
}

TEST(EvaluatorTest, EvaluateLineDiagonalMain) {
    Evaluator evaluator;
    Board board;

    // 放置主对角线三个棋子：(5,5) (6,6) (7,7)
    board.placeStone(5, 5, StoneColor::WHITE);
    board.placeStone(6, 6, StoneColor::WHITE);
    board.placeStone(7, 7, StoneColor::WHITE);

    int score = evaluator.evaluateLine(board, Position(5, 5),
                                        Direction::DIAG_MAIN, StoneColor::WHITE);

    EXPECT_GT(score, 0);
}

TEST(EvaluatorTest, EvaluateLineDiagonalAnti) {
    Evaluator evaluator;
    Board board;

    // 放置副对角线棋子：(5,9) (6,8) (7,7)
    board.placeStone(5, 9, StoneColor::WHITE);
    board.placeStone(6, 8, StoneColor::WHITE);
    board.placeStone(7, 7, StoneColor::WHITE);

    int score = evaluator.evaluateLine(board, Position(5, 9),
                                        Direction::DIAG_ANTI, StoneColor::WHITE);

    EXPECT_GT(score, 0);
}

// ============================================================================
// 整体评估测试
// ============================================================================

TEST(EvaluatorTest, EvaluateEmptyBoard) {
    Evaluator evaluator;
    Board board;

    int score = evaluator.evaluate(board, StoneColor::BLACK);

    // 空棋盘评分为0
    EXPECT_EQ(score, 0);
}

TEST(EvaluatorTest, EvaluateBalancedBoard) {
    Evaluator evaluator;
    Board board;

    // 放置对称的棋子
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);

    int score = evaluator.evaluate(board, StoneColor::BLACK);

    // 对称局面，评分应该接近0（但不一定完全相等）
    // 这里只验证返回了有效值
    EXPECT_NE(score, INT_MIN);
    EXPECT_NE(score, INT_MAX);
}

TEST(EvaluatorTest, EvaluateBlackAdvantage) {
    Evaluator evaluator;
    Board board;

    // 黑棋形成更强的棋型
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::BLACK);
    board.placeStone(7, 9, StoneColor::BLACK);
    board.placeStone(8, 7, StoneColor::WHITE);

    int score = evaluator.evaluate(board, StoneColor::BLACK);

    // 黑棋优势，评分应为正
    EXPECT_GT(score, 0);
}

TEST(EvaluatorTest, EvaluateWhiteAdvantage) {
    Evaluator evaluator;
    Board board;

    // 白棋形成更强的棋型
    board.placeStone(7, 7, StoneColor::WHITE);
    board.placeStone(7, 8, StoneColor::WHITE);
    board.placeStone(7, 9, StoneColor::WHITE);
    board.placeStone(7, 10, StoneColor::WHITE);
    board.placeStone(8, 7, StoneColor::BLACK);

    int score = evaluator.evaluate(board, StoneColor::BLACK);

    // 白棋优势，评分应为负
    EXPECT_LT(score, 0);
}

TEST(EvaluatorTest, EvaluateWinningPosition) {
    Evaluator evaluator;
    Board board;

    // 黑棋五连
    for (int col = 5; col <= 9; ++col) {
        board.placeStone(7, col, StoneColor::BLACK);
    }

    int score = evaluator.evaluate(board, StoneColor::BLACK);

    // 获胜局面，评分应该非常高
    EXPECT_GT(score, 50000);
}

// ============================================================================
// 边界测试
// ============================================================================

TEST(EvaluatorTest, EvaluateEmptyPlayer) {
    Evaluator evaluator;
    Board board;

    board.placeStone(7, 7, StoneColor::BLACK);

    // EMPTY玩家评分为0
    int score = evaluator.evaluate(board, StoneColor::EMPTY);
    EXPECT_EQ(score, 0);
}

TEST(EvaluatorTest, EvaluateFullBoard) {
    Evaluator evaluator;
    Board board;

    // 填满棋盘
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            StoneColor color = ((row + col) % 2 == 0) ?
                                StoneColor::BLACK : StoneColor::WHITE;
            board.placeStone(row, col, color);
        }
    }

    int score = evaluator.evaluate(board, StoneColor::BLACK);

    // 满棋盘应该有评分
    EXPECT_NE(score, 0);
}

// ============================================================================
// 集成测试
// ============================================================================

TEST(EvaluatorTest, ComparePositions) {
    Evaluator evaluator;
    Board board;

    // 放置一些棋子创建局面
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::BLACK);

    // 评估两个不同的落子位置
    int score1 = evaluator.evaluatePosition(board, Position(7, 9),
                                             StoneColor::BLACK);  // 形成三连
    int score2 = evaluator.evaluatePosition(board, Position(8, 8),
                                             StoneColor::BLACK);  // 不连续

    // 形成连续的位置应该评分更高
    EXPECT_GE(score1, score2);
}

TEST(EvaluatorTest, PatternScoreOrdering) {
    Evaluator evaluator;

    // 验证棋型评分的顺序
    EXPECT_GT(evaluator.getPatternScore(Pattern::FIVE),
              evaluator.getPatternScore(Pattern::OPEN_FOUR));
    EXPECT_GT(evaluator.getPatternScore(Pattern::OPEN_FOUR),
              evaluator.getPatternScore(Pattern::FOUR));
    EXPECT_GT(evaluator.getPatternScore(Pattern::FOUR),
              evaluator.getPatternScore(Pattern::THREE));
    EXPECT_GT(evaluator.getPatternScore(Pattern::THREE),
              evaluator.getPatternScore(Pattern::TWO));
    EXPECT_GT(evaluator.getPatternScore(Pattern::TWO),
              evaluator.getPatternScore(Pattern::ONE));
}

// Main function is provided by gtest_main
