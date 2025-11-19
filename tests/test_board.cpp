/**
 * @file test_board.cpp
 * @brief 五子棋AI对战系统 - Board类单元测试
 */

#include <gtest/gtest.h>
#include "board.h"

using namespace gomoku;

// ============================================================================
// 构造与初始化测试
// ============================================================================

TEST(BoardTest, DefaultConstructor) {
    Board board;

    // 验证棋盘为空
    EXPECT_EQ(board.getMoveCount(), 0);
    EXPECT_FALSE(board.isFull());

    // 验证所有位置为空
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            EXPECT_EQ(board.get(row, col), StoneColor::EMPTY);
        }
    }
}

TEST(BoardTest, Reset) {
    Board board;

    // 放置一些棋子
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);
    EXPECT_EQ(board.getMoveCount(), 2);

    // 重置
    board.reset();

    // 验证棋盘已清空
    EXPECT_EQ(board.getMoveCount(), 0);
    EXPECT_EQ(board.get(7, 7), StoneColor::EMPTY);
    EXPECT_EQ(board.get(7, 8), StoneColor::EMPTY);
    EXPECT_FALSE(board.getLastMove().has_value());
}

// ============================================================================
// 落子操作测试
// ============================================================================

TEST(BoardTest, PlaceStoneValid) {
    Board board;

    bool success = board.placeStone(7, 7, StoneColor::BLACK);

    EXPECT_TRUE(success);
    EXPECT_EQ(board.get(7, 7), StoneColor::BLACK);
    EXPECT_EQ(board.getMoveCount(), 1);
}

TEST(BoardTest, PlaceStoneOccupied) {
    Board board;

    // 第一次放置成功
    EXPECT_TRUE(board.placeStone(7, 7, StoneColor::BLACK));

    // 第二次放置相同位置失败
    EXPECT_FALSE(board.placeStone(7, 7, StoneColor::WHITE));
    EXPECT_EQ(board.get(7, 7), StoneColor::BLACK);  // 保持原来的棋子
    EXPECT_EQ(board.getMoveCount(), 1);
}

TEST(BoardTest, PlaceStoneInvalidPosition) {
    Board board;

    // 越界位置
    EXPECT_FALSE(board.placeStone(-1, 0, StoneColor::BLACK));
    EXPECT_FALSE(board.placeStone(0, -1, StoneColor::BLACK));
    EXPECT_FALSE(board.placeStone(15, 0, StoneColor::BLACK));
    EXPECT_FALSE(board.placeStone(0, 15, StoneColor::BLACK));
}

TEST(BoardTest, PlaceStoneEmptyColor) {
    Board board;

    // 不能放置EMPTY颜色的棋子
    EXPECT_FALSE(board.placeStone(7, 7, StoneColor::EMPTY));
    EXPECT_EQ(board.get(7, 7), StoneColor::EMPTY);
    EXPECT_EQ(board.getMoveCount(), 0);
}

TEST(BoardTest, IsValidMove) {
    Board board;

    // 空位置有效
    EXPECT_TRUE(board.isValidMove(7, 7));

    // 放置棋子后无效
    board.placeStone(7, 7, StoneColor::BLACK);
    EXPECT_FALSE(board.isValidMove(7, 7));

    // 越界位置无效
    EXPECT_FALSE(board.isValidMove(-1, 0));
    EXPECT_FALSE(board.isValidMove(15, 0));
}

// ============================================================================
// 状态查询测试
// ============================================================================

TEST(BoardTest, GetPosition) {
    Board board;

    board.placeStone(5, 10, StoneColor::BLACK);
    board.placeStone(8, 3, StoneColor::WHITE);

    EXPECT_EQ(board.get(5, 10), StoneColor::BLACK);
    EXPECT_EQ(board.get(8, 3), StoneColor::WHITE);
    EXPECT_EQ(board.get(0, 0), StoneColor::EMPTY);
}

TEST(BoardTest, GetInvalidPosition) {
    Board board;

    // 越界位置返回EMPTY
    EXPECT_EQ(board.get(-1, 0), StoneColor::EMPTY);
    EXPECT_EQ(board.get(15, 0), StoneColor::EMPTY);
}

TEST(BoardTest, GetEmptyPositions) {
    Board board;

    // 初始时所有位置为空
    std::vector<Position> empty = board.getEmptyPositions();
    EXPECT_EQ(empty.size(), BOARD_SIZE * BOARD_SIZE);

    // 放置一些棋子
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);

    empty = board.getEmptyPositions();
    EXPECT_EQ(empty.size(), BOARD_SIZE * BOARD_SIZE - 2);
}

TEST(BoardTest, GetMoveCount) {
    Board board;

    EXPECT_EQ(board.getMoveCount(), 0);

    board.placeStone(7, 7, StoneColor::BLACK);
    EXPECT_EQ(board.getMoveCount(), 1);

    board.placeStone(7, 8, StoneColor::WHITE);
    EXPECT_EQ(board.getMoveCount(), 2);
}

TEST(BoardTest, IsFull) {
    Board board;

    EXPECT_FALSE(board.isFull());

    // 填满棋盘
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            StoneColor color = ((row + col) % 2 == 0) ? StoneColor::BLACK : StoneColor::WHITE;
            board.placeStone(row, col, color);
        }
    }

    EXPECT_TRUE(board.isFull());
}

// ============================================================================
// 获胜检测测试
// ============================================================================

TEST(BoardTest, CheckWinNoWinner) {
    Board board;

    WinResult result = board.checkWin();
    EXPECT_FALSE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::EMPTY);
}

TEST(BoardTest, CheckWinHorizontal) {
    Board board;

    // 横向五连：(7,5) (7,6) (7,7) (7,8) (7,9)
    for (int col = 5; col <= 9; ++col) {
        board.placeStone(7, col, StoneColor::BLACK);
    }

    WinResult result = board.checkWin();
    EXPECT_TRUE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::BLACK);
    EXPECT_EQ(result.winningLine.size(), 5);
    EXPECT_EQ(result.winningLine[0], Position(7, 5));
    EXPECT_EQ(result.winningLine[4], Position(7, 9));
}

TEST(BoardTest, CheckWinVertical) {
    Board board;

    // 纵向五连：(3,7) (4,7) (5,7) (6,7) (7,7)
    for (int row = 3; row <= 7; ++row) {
        board.placeStone(row, 7, StoneColor::WHITE);
    }

    WinResult result = board.checkWin();
    EXPECT_TRUE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::WHITE);
    EXPECT_EQ(result.winningLine.size(), 5);
}

TEST(BoardTest, CheckWinDiagonalMain) {
    Board board;

    // 主对角线五连：(3,3) (4,4) (5,5) (6,6) (7,7)
    for (int i = 3; i <= 7; ++i) {
        board.placeStone(i, i, StoneColor::BLACK);
    }

    WinResult result = board.checkWin();
    EXPECT_TRUE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::BLACK);
    EXPECT_EQ(result.winningLine.size(), 5);
}

TEST(BoardTest, CheckWinDiagonalAnti) {
    Board board;

    // 副对角线五连：(3,11) (4,10) (5,9) (6,8) (7,7)
    for (int i = 0; i < 5; ++i) {
        board.placeStone(3 + i, 11 - i, StoneColor::WHITE);
    }

    WinResult result = board.checkWin();
    EXPECT_TRUE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::WHITE);
    EXPECT_EQ(result.winningLine.size(), 5);
}

TEST(BoardTest, CheckWinEdge) {
    Board board;

    // 边缘横向五连：(0,0) (0,1) (0,2) (0,3) (0,4)
    for (int col = 0; col < 5; ++col) {
        board.placeStone(0, col, StoneColor::BLACK);
    }

    WinResult result = board.checkWin();
    EXPECT_TRUE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::BLACK);
}

TEST(BoardTest, CheckWinCorner) {
    Board board;

    // 右下角对角线：(10,10) (11,11) (12,12) (13,13) (14,14)
    for (int i = 10; i <= 14; ++i) {
        board.placeStone(i, i, StoneColor::WHITE);
    }

    WinResult result = board.checkWin();
    EXPECT_TRUE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::WHITE);
}

TEST(BoardTest, CheckWinFourInRow) {
    Board board;

    // 只有四连，不算获胜
    for (int col = 5; col <= 8; ++col) {
        board.placeStone(7, col, StoneColor::BLACK);
    }

    WinResult result = board.checkWin();
    EXPECT_FALSE(result.hasWinner);
}

// ============================================================================
// 历史管理测试
// ============================================================================

TEST(BoardTest, GetHistory) {
    Board board;

    EXPECT_TRUE(board.getHistory().empty());

    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);

    const auto& history = board.getHistory();
    EXPECT_EQ(history.size(), 2);
    EXPECT_EQ(history[0].getPlayer(), StoneColor::BLACK);
    EXPECT_EQ(history[1].getPlayer(), StoneColor::WHITE);
}

TEST(BoardTest, GetLastMove) {
    Board board;

    // 初始无最后一步
    EXPECT_FALSE(board.getLastMove().has_value());

    // 放置第一个棋子
    board.placeStone(7, 7, StoneColor::BLACK);
    auto lastMove = board.getLastMove();
    EXPECT_TRUE(lastMove.has_value());
    EXPECT_EQ(lastMove.value(), Position(7, 7));

    // 放置第二个棋子
    board.placeStone(8, 8, StoneColor::WHITE);
    lastMove = board.getLastMove();
    EXPECT_TRUE(lastMove.has_value());
    EXPECT_EQ(lastMove.value(), Position(8, 8));
}

TEST(BoardTest, Undo) {
    Board board;

    // 空棋盘无法撤销
    EXPECT_FALSE(board.undo());

    // 放置棋子
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);

    EXPECT_EQ(board.getMoveCount(), 2);
    EXPECT_EQ(board.get(7, 8), StoneColor::WHITE);

    // 撤销一步
    EXPECT_TRUE(board.undo());
    EXPECT_EQ(board.getMoveCount(), 1);
    EXPECT_EQ(board.get(7, 8), StoneColor::EMPTY);
    EXPECT_EQ(board.getLastMove().value(), Position(7, 7));

    // 再撤销一步
    EXPECT_TRUE(board.undo());
    EXPECT_EQ(board.getMoveCount(), 0);
    EXPECT_EQ(board.get(7, 7), StoneColor::EMPTY);
    EXPECT_FALSE(board.getLastMove().has_value());

    // 无法再撤销
    EXPECT_FALSE(board.undo());
}

TEST(BoardTest, UndoMultipleMoves) {
    Board board;

    // 放置5步棋
    for (int i = 0; i < 5; ++i) {
        StoneColor color = (i % 2 == 0) ? StoneColor::BLACK : StoneColor::WHITE;
        board.placeStone(i, i, color);
    }

    EXPECT_EQ(board.getMoveCount(), 5);

    // 撤销全部
    for (int i = 0; i < 5; ++i) {
        EXPECT_TRUE(board.undo());
    }

    EXPECT_EQ(board.getMoveCount(), 0);
    EXPECT_FALSE(board.undo());
}

// ============================================================================
// 辅助功能测试
// ============================================================================

TEST(BoardTest, Clone) {
    Board board;

    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);

    Board cloned = board.clone();

    // 验证克隆正确
    EXPECT_EQ(cloned.getMoveCount(), 2);
    EXPECT_EQ(cloned.get(7, 7), StoneColor::BLACK);
    EXPECT_EQ(cloned.get(7, 8), StoneColor::WHITE);

    // 修改原棋盘不影响克隆
    board.placeStone(8, 8, StoneColor::BLACK);
    EXPECT_EQ(board.getMoveCount(), 3);
    EXPECT_EQ(cloned.getMoveCount(), 2);
    EXPECT_EQ(cloned.get(8, 8), StoneColor::EMPTY);
}

TEST(BoardTest, ExportHistoryEmpty) {
    Board board;

    std::string history = board.exportHistory();
    EXPECT_NE(history.find("No moves"), std::string::npos);
}

TEST(BoardTest, ExportHistoryWithMoves) {
    Board board;

    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);

    std::string history = board.exportHistory();

    EXPECT_NE(history.find("Move 1"), std::string::npos);
    EXPECT_NE(history.find("Move 2"), std::string::npos);
    EXPECT_NE(history.find("Black"), std::string::npos);
    EXPECT_NE(history.find("White"), std::string::npos);
}

// ============================================================================
// 集成测试
// ============================================================================

TEST(BoardTest, SimulateGameSequence) {
    Board board;

    // 模拟一个简单的对局序列
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);
    board.placeStone(8, 7, StoneColor::BLACK);
    board.placeStone(8, 8, StoneColor::WHITE);
    board.placeStone(9, 7, StoneColor::BLACK);

    EXPECT_EQ(board.getMoveCount(), 5);
    EXPECT_FALSE(board.checkWin().hasWinner);

    // 继续对局直到获胜
    board.placeStone(9, 8, StoneColor::WHITE);
    board.placeStone(10, 7, StoneColor::BLACK);
    board.placeStone(10, 8, StoneColor::WHITE);
    board.placeStone(11, 7, StoneColor::BLACK);

    // 黑棋纵向五连
    WinResult result = board.checkWin();
    EXPECT_TRUE(result.hasWinner);
    EXPECT_EQ(result.winner, StoneColor::BLACK);
}

TEST(BoardTest, ComplexUndoScenario) {
    Board board;

    // 放置一些棋子
    board.placeStone(7, 7, StoneColor::BLACK);
    board.placeStone(7, 8, StoneColor::WHITE);
    board.placeStone(8, 7, StoneColor::BLACK);

    // 撤销两步
    board.undo();
    board.undo();

    // 重新放置不同的棋子
    board.placeStone(8, 8, StoneColor::WHITE);

    // 验证状态
    EXPECT_EQ(board.getMoveCount(), 2);
    EXPECT_EQ(board.get(7, 7), StoneColor::BLACK);
    EXPECT_EQ(board.get(8, 8), StoneColor::WHITE);
    EXPECT_EQ(board.get(7, 8), StoneColor::EMPTY);
    EXPECT_EQ(board.get(8, 7), StoneColor::EMPTY);
}

// Main function is provided by gtest_main
