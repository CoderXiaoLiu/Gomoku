/**
 * @file game.cpp
 * @brief 五子棋AI对战系统 - 游戏控制器实现
 */

#include "game.h"

namespace gomoku {

// ============================================================================
// 构造函数
// ============================================================================

Game::Game()
    : status_(GameStatus::NOT_STARTED),
      currentPlayer_(StoneColor::BLACK),
      config_(GameConfig::defaultConfig()),
      aiPlayer_(nullptr),
      moveCallback_(nullptr),
      statusCallback_(nullptr) {
}

// ============================================================================
// 游戏生命周期
// ============================================================================

void Game::startNewGame(const GameConfig& config) {
    // 保存配置
    config_ = config;

    // 重置棋盘
    board_.reset();

    // 创建AI玩家
    StoneColor aiColor = opponent(config.playerColor);
    aiPlayer_ = std::make_unique<AIPlayer>(config.aiDifficulty, aiColor, config.maxTimePerMove);

    // 设置初始状态
    status_ = GameStatus::ONGOING;
    currentPlayer_ = StoneColor::BLACK;  // 黑棋先手

    // 通知状态变化
    notifyStatusChange();

    // 如果玩家选择白棋，AI先手
    if (config.playerColor == StoneColor::WHITE) {
        Move aiMove = getAIMove();
        makeMove(aiMove.getPosition().row, aiMove.getPosition().col, aiColor);
    }
}

void Game::endGame() {
    status_ = GameStatus::NOT_STARTED;
    notifyStatusChange();
}

// ============================================================================
// 玩家操作
// ============================================================================

bool Game::playerMove(int row, int col) {
    // 验证游戏状态
    if (status_ != GameStatus::ONGOING) {
        return false;
    }

    // 验证是否是玩家回合
    if (!isPlayerTurn()) {
        return false;
    }

    // 尝试落子
    if (!makeMove(row, col, config_.playerColor)) {
        return false;
    }

    // 如果游戏继续，轮到AI
    if (status_ == GameStatus::ONGOING && isAITurn()) {
        Move aiMove = getAIMove();
        makeMove(aiMove.getPosition().row, aiMove.getPosition().col, aiPlayer_->getColor());
    }

    return true;
}

Move Game::getAIMove() {
    if (!aiPlayer_) {
        // 如果没有AI实例，返回默认Move
        return Move();
    }

    return aiPlayer_->calculateMove(board_);
}

// ============================================================================
// 状态查询
// ============================================================================

GameStatus Game::getStatus() const {
    return status_;
}

StoneColor Game::getCurrentPlayer() const {
    return currentPlayer_;
}

const Board& Game::getBoard() const {
    return board_;
}

const GameConfig& Game::getConfig() const {
    return config_;
}

bool Game::isPlayerTurn() const {
    return status_ == GameStatus::ONGOING && currentPlayer_ == config_.playerColor;
}

bool Game::isAITurn() const {
    return status_ == GameStatus::ONGOING && currentPlayer_ != config_.playerColor;
}

// ============================================================================
// 悔棋功能
// ============================================================================

bool Game::canUndo() const {
    // 需要至少2步可撤销（玩家+AI）
    return board_.getMoveCount() >= 2;
}

bool Game::undo() {
    if (!canUndo()) {
        return false;
    }

    // 撤销两步：AI的一步和玩家的一步
    board_.undo();  // 撤销AI的步
    board_.undo();  // 撤销玩家的步

    // 确保回到玩家回合
    currentPlayer_ = config_.playerColor;

    // 更新状态（可能从胜负回到进行中）
    status_ = GameStatus::ONGOING;
    updateStatus();

    notifyStatusChange();

    return true;
}

// ============================================================================
// 回调注册
// ============================================================================

void Game::setMoveCallback(MoveCallback callback) {
    moveCallback_ = callback;
}

void Game::setStatusCallback(StatusCallback callback) {
    statusCallback_ = callback;
}

// ============================================================================
// 私有辅助方法
// ============================================================================

bool Game::makeMove(int row, int col, StoneColor player) {
    // 尝试在棋盘上落子
    if (!board_.placeStone(row, col, player)) {
        return false;
    }

    // 获取刚下的Move
    const auto& history = board_.getHistory();
    if (!history.empty()) {
        const Move& lastMove = history.back();
        notifyMove(lastMove);
    }

    // 更新游戏状态
    updateStatus();

    // 如果游戏继续，切换玩家
    if (status_ == GameStatus::ONGOING) {
        switchPlayer();
    }

    return true;
}

void Game::updateStatus() {
    // 检查是否有获胜方
    WinResult result = board_.checkWin();

    if (result.hasWinner) {
        if (result.winner == StoneColor::BLACK) {
            status_ = GameStatus::BLACK_WIN;
        } else if (result.winner == StoneColor::WHITE) {
            status_ = GameStatus::WHITE_WIN;
        }
        notifyStatusChange();
        return;
    }

    // 检查是否平局（棋盘已满）
    if (board_.isFull()) {
        status_ = GameStatus::DRAW;
        notifyStatusChange();
        return;
    }

    // 游戏继续
    if (status_ != GameStatus::ONGOING) {
        status_ = GameStatus::ONGOING;
        notifyStatusChange();
    }
}

void Game::switchPlayer() {
    currentPlayer_ = opponent(currentPlayer_);
}

void Game::notifyMove(const Move& move) {
    if (moveCallback_) {
        moveCallback_(move);
    }
}

void Game::notifyStatusChange() {
    if (statusCallback_) {
        statusCallback_(status_);
    }
}

} // namespace gomoku
