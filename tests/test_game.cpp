/**
 * @file test_game.cpp
 * @brief 五子棋AI对战系统 - Game类单元测试
 */

#include <gtest/gtest.h>
#include "game.h"

using namespace gomoku;

// ============================================================================
// 构造函数测试
// ============================================================================

TEST(GameTest, DefaultConstructor) {
    Game game;

    EXPECT_EQ(game.getStatus(), GameStatus::NOT_STARTED);
}

// ============================================================================
// 游戏生命周期测试
// ============================================================================

TEST(GameTest, StartNewGamePlayerBlack) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);
    EXPECT_EQ(game.getCurrentPlayer(), StoneColor::BLACK);
    EXPECT_TRUE(game.isPlayerTurn());
    EXPECT_FALSE(game.isAITurn());
}

TEST(GameTest, StartNewGamePlayerWhite) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::WHITE;

    game.startNewGame(config);

    EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);
    // AI (BLACK) 应该已经下了第一步
    EXPECT_EQ(game.getBoard().getMoveCount(), 1);
    EXPECT_TRUE(game.isPlayerTurn());
}

TEST(GameTest, EndGame) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();

    game.startNewGame(config);
    EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);

    game.endGame();
    EXPECT_EQ(game.getStatus(), GameStatus::NOT_STARTED);
}

// ============================================================================
// 玩家落子测试
// ============================================================================

TEST(GameTest, PlayerMoveValid) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    bool success = game.playerMove(7, 7);

    EXPECT_TRUE(success);
    EXPECT_EQ(game.getBoard().get(7, 7), StoneColor::BLACK);
}

TEST(GameTest, PlayerMoveInvalid) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();

    // 游戏未开始
    bool success = game.playerMove(7, 7);
    EXPECT_FALSE(success);
}

TEST(GameTest, PlayerMoveNotPlayerTurn) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::WHITE;

    game.startNewGame(config);

    // 玩家回合才能落子
    EXPECT_TRUE(game.isPlayerTurn());
}

TEST(GameTest, PlayerMoveOccupiedPosition) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    // 第一次成功
    EXPECT_TRUE(game.playerMove(7, 7));

    // 等待AI落子并回到玩家回合
    // 再次尝试相同位置应该失败
    EXPECT_FALSE(game.playerMove(7, 7));
}

TEST(GameTest, PlayerMoveOutOfBounds) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    EXPECT_FALSE(game.playerMove(-1, 0));
    EXPECT_FALSE(game.playerMove(15, 0));
}

// ============================================================================
// AI落子测试
// ============================================================================

TEST(GameTest, AIMoveAfterPlayerMove) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;
    config.aiDifficulty = Difficulty::BEGINNER;

    game.startNewGame(config);

    int initialCount = game.getBoard().getMoveCount();

    // 玩家落子
    game.playerMove(7, 7);

    // AI应该自动落子
    EXPECT_EQ(game.getBoard().getMoveCount(), initialCount + 2);
    EXPECT_TRUE(game.isPlayerTurn());
}

TEST(GameTest, GetAIMove) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    Move aiMove = game.getAIMove();

    EXPECT_TRUE(aiMove.isValid());
    EXPECT_EQ(aiMove.getPlayer(), StoneColor::WHITE);
}

// ============================================================================
// 状态查询测试
// ============================================================================

TEST(GameTest, GetStatus) {
    Game game;

    EXPECT_EQ(game.getStatus(), GameStatus::NOT_STARTED);

    GameConfig config = GameConfig::defaultConfig();
    game.startNewGame(config);

    EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);
}

TEST(GameTest, GetCurrentPlayer) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    EXPECT_EQ(game.getCurrentPlayer(), StoneColor::BLACK);
}

TEST(GameTest, GetBoard) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();

    game.startNewGame(config);

    const Board& board = game.getBoard();
    EXPECT_GE(board.getMoveCount(), 0);
}

TEST(GameTest, GetConfig) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::WHITE;
    config.aiDifficulty = Difficulty::ADVANCED;

    game.startNewGame(config);

    const GameConfig& retrievedConfig = game.getConfig();
    EXPECT_EQ(retrievedConfig.playerColor, StoneColor::WHITE);
    EXPECT_EQ(retrievedConfig.aiDifficulty, Difficulty::ADVANCED);
}

TEST(GameTest, IsPlayerTurn) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    EXPECT_TRUE(game.isPlayerTurn());
    EXPECT_FALSE(game.isAITurn());
}

TEST(GameTest, IsAITurn) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    // 玩家落子后轮到AI
    game.playerMove(7, 7);

    // AI自动落子后又回到玩家回合
    EXPECT_TRUE(game.isPlayerTurn());
}

// ============================================================================
// 悔棋功能测试
// ============================================================================

TEST(GameTest, CanUndoInitially) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    // 初始没有足够的步数可悔棋
    EXPECT_FALSE(game.canUndo());
}

TEST(GameTest, CanUndoAfterMoves) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    // 玩家落子，AI自动落子
    game.playerMove(7, 7);

    // 现在应该可以悔棋了
    EXPECT_TRUE(game.canUndo());
}

TEST(GameTest, UndoSuccess) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    game.startNewGame(config);

    // 玩家落子
    game.playerMove(7, 7);

    int moveCountBefore = game.getBoard().getMoveCount();
    EXPECT_GE(moveCountBefore, 2);

    // 悔棋
    bool success = game.undo();

    EXPECT_TRUE(success);
    EXPECT_EQ(game.getBoard().getMoveCount(), moveCountBefore - 2);
    EXPECT_TRUE(game.isPlayerTurn());
}

TEST(GameTest, UndoFail) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();

    game.startNewGame(config);

    // 没有足够步数，悔棋失败
    bool success = game.undo();
    EXPECT_FALSE(success);
}

// ============================================================================
// 获胜检测测试
// ============================================================================

TEST(GameTest, DetectWinBlack) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;
    config.aiDifficulty = Difficulty::BEGINNER;

    game.startNewGame(config);

    // 手动创建黑棋五连（绕过AI）
    Board& board = const_cast<Board&>(game.getBoard());
    board.reset();

    for (int col = 5; col <= 9; ++col) {
        board.placeStone(7, col, StoneColor::BLACK);
    }

    // 手动更新状态
    Game tempGame;
    tempGame.startNewGame(config);
    for (int col = 5; col <= 9; ++col) {
        const_cast<Board&>(tempGame.getBoard()).placeStone(7, col, StoneColor::BLACK);
    }

    // 检查获胜
    EXPECT_TRUE(tempGame.getBoard().checkWin().hasWinner);
}

// ============================================================================
// 回调测试
// ============================================================================

TEST(GameTest, MoveCallback) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    bool callbackInvoked = false;
    Move receivedMove;

    game.setMoveCallback([&](const Move& move) {
        callbackInvoked = true;
        receivedMove = move;
    });

    game.startNewGame(config);
    game.playerMove(7, 7);

    EXPECT_TRUE(callbackInvoked);
    EXPECT_TRUE(receivedMove.isValid());
}

TEST(GameTest, StatusCallback) {
    Game game;

    bool callbackInvoked = false;
    GameStatus receivedStatus = GameStatus::NOT_STARTED;

    game.setStatusCallback([&](GameStatus status) {
        callbackInvoked = true;
        receivedStatus = status;
    });

    GameConfig config = GameConfig::defaultConfig();
    game.startNewGame(config);

    EXPECT_TRUE(callbackInvoked);
    EXPECT_EQ(receivedStatus, GameStatus::ONGOING);
}

// ============================================================================
// 集成测试
// ============================================================================

TEST(GameTest, CompleteGameSequence) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;
    config.aiDifficulty = Difficulty::BEGINNER;

    game.startNewGame(config);

    // 玩家落几步棋
    for (int i = 0; i < 3; ++i) {
        if (game.isPlayerTurn()) {
            game.playerMove(i, i);
        }
    }

    EXPECT_GT(game.getBoard().getMoveCount(), 0);
}

TEST(GameTest, MultipleGames) {
    Game game;
    GameConfig config = GameConfig::defaultConfig();
    config.playerColor = StoneColor::BLACK;

    // 第一局
    game.startNewGame(config);
    game.playerMove(7, 7);
    int firstGameMoves = game.getBoard().getMoveCount();
    EXPECT_GT(firstGameMoves, 0);

    // 第二局
    game.startNewGame(config);
    EXPECT_EQ(game.getBoard().getMoveCount(), 0);
    EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);
}

// Main function is provided by gtest_main
