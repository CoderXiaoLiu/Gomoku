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
      playerTimer_(nullptr),
      aiTimer_(nullptr),
      moveCallback_(nullptr),
      statusCallback_(nullptr),
      lastMoveWasAutoTimeout_(false),
      precomputeValid_(false),
      cancelPrecompute_(false) {
}

Game::~Game() {
    // 确保预计算线程正确结束
    cancelPrecompute();
    if (precomputeThread_.joinable()) {
        precomputeThread_.join();
    }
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

    // 创建计时器（如果启用）
    if (config.enableTimer) {
        playerTimer_ = std::make_unique<Timer>(config.timePerMove);
        aiTimer_ = std::make_unique<Timer>(config.timePerMove);
    } else {
        playerTimer_ = nullptr;
        aiTimer_ = nullptr;
    }

    // 设置初始状态
    status_ = GameStatus::ONGOING;
    currentPlayer_ = StoneColor::BLACK;  // 黑棋先手

    // 启动黑棋计时器（黑棋先手）
    if (hasTimerEnabled()) {
        if (currentPlayer_ == config.playerColor) {
            playerTimer_->start();
        } else {
            aiTimer_->start();
        }
    }

    // 通知状态变化
    notifyStatusChange();

    // 如果玩家选择白棋，AI先手
    if (config.playerColor == StoneColor::WHITE) {
        Move aiMove = getAIMove();
        makeMove(aiMove.getPosition().row, aiMove.getPosition().col, aiColor);
    }
}

void Game::endGame() {
    // 停止计时器
    if (playerTimer_) {
        playerTimer_->pause();
    }
    if (aiTimer_) {
        aiTimer_->pause();
    }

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

    // 重置超时自动落子标志（正常落子）
    lastMoveWasAutoTimeout_ = false;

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

bool Game::playerMoveOnly(int row, int col) {
    // 验证游戏状态
    if (status_ != GameStatus::ONGOING) {
        return false;
    }

    // 验证是否是玩家回合
    if (!isPlayerTurn()) {
        return false;
    }

    // 重置超时自动落子标志（正常落子）
    lastMoveWasAutoTimeout_ = false;

    // 尝试落子（不触发AI）
    return makeMove(row, col, config_.playerColor);
}

bool Game::makeAIMoveIfNeeded() {
    // 如果游戏继续且轮到AI
    if (status_ == GameStatus::ONGOING && isAITurn()) {
        Move aiMove = getAIMove();
        if (aiMove.isValid()) {
            return makeMove(aiMove.getPosition().row, aiMove.getPosition().col, aiPlayer_->getColor());
        }
        return false;
    }
    return false;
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

    // 重置计时器
    if (hasTimerEnabled()) {
        playerTimer_->reset();
        aiTimer_->reset();
        // 启动玩家计时器（悔棋后回到玩家回合）
        playerTimer_->start();
    }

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
        switchTimer();  // 切换计时器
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

// ============================================================================
// 计时器管理
// ============================================================================

bool Game::hasTimerEnabled() const {
    return playerTimer_ != nullptr && aiTimer_ != nullptr;
}

const Timer& Game::getPlayerTimer() const {
    return *playerTimer_;
}

const Timer& Game::getAITimer() const {
    return *aiTimer_;
}

void Game::checkTimeout() {
    if (!hasTimerEnabled() || status_ != GameStatus::ONGOING) {
        return;
    }

    // 检查当前玩家是否超时
    if (isPlayerTurn() && playerTimer_->isTimeout()) {
        handleTimeout(config_.playerColor);
    } else if (isAITurn() && aiTimer_->isTimeout()) {
        handleTimeout(opponent(config_.playerColor));
    }
}

void Game::switchTimer() {
    if (!hasTimerEnabled()) {
        return;
    }

    // 暂停上一个玩家的计时器，启动当前玩家的计时器
    if (currentPlayer_ == config_.playerColor) {
        // 轮到玩家
        if (aiTimer_->isRunning()) {
            aiTimer_->pause();
        }
        playerTimer_->start();
    } else {
        // 轮到AI
        if (playerTimer_->isRunning()) {
            playerTimer_->pause();
        }
        aiTimer_->start();
    }
}

void Game::handleTimeout(StoneColor player) {
    // 判断是玩家还是AI超时
    bool isPlayerTimeout = (player == config_.playerColor);

    if (isPlayerTimeout) {
        // 玩家超时：自动使用AI算法为玩家落子
        if (aiPlayer_ && status_ == GameStatus::ONGOING) {
            Move aiMove;

            // 优先使用预计算的结果（避免等待）
            if (hasPrecomputedMove()) {
                aiMove = getPrecomputedMove();
            } else {
                // 如果没有预计算结果，现场计算
                aiMove = aiPlayer_->calculateMove(board_);
            }

            if (aiMove.isValid()) {
                // 设置超时自动落子标志
                lastMoveWasAutoTimeout_ = true;

                // 为玩家自动落子（使用makeMove确保完整的游戏流程）
                Position pos = aiMove.getPosition();
                if (makeMove(pos.row, pos.col, player)) {
                    // 重置玩家计时器，继续游戏
                    if (playerTimer_) {
                        playerTimer_->reset();
                        playerTimer_->start();
                    }

                    // 如果游戏继续且轮到AI，让AI落子
                    if (status_ == GameStatus::ONGOING && isAITurn()) {
                        Move nextAIMove = aiPlayer_->calculateMove(board_);
                        if (nextAIMove.isValid()) {
                            Position nextPos = nextAIMove.getPosition();
                            makeMove(nextPos.row, nextPos.col, aiPlayer_->getColor());
                        }
                    }

                    return;
                }
            }
        }

        // 如果无法自动落子，才判负
        status_ = (player == StoneColor::BLACK) ? GameStatus::TIMEOUT_BLACK : GameStatus::TIMEOUT_WHITE;
    } else {
        // AI超时：直接判负
        status_ = (player == StoneColor::BLACK) ? GameStatus::TIMEOUT_BLACK : GameStatus::TIMEOUT_WHITE;
    }

    // 停止所有计时器
    if (playerTimer_) {
        playerTimer_->pause();
    }
    if (aiTimer_) {
        aiTimer_->pause();
    }

    // 通知状态变化
    notifyStatusChange();
}

bool Game::wasLastMoveAutoTimeout() const {
    return lastMoveWasAutoTimeout_;
}

// ============================================================================
// AI预计算
// ============================================================================

void Game::startPrecomputeForPlayer() {
    // 取消之前的预计算
    cancelPrecompute();

    // 检查是否可以预计算
    if (!aiPlayer_ || status_ != GameStatus::ONGOING || !isPlayerTurn()) {
        return;
    }

    // 重置标志
    precomputeValid_ = false;
    cancelPrecompute_ = false;

    // 启动预计算线程
    precomputeThread_ = std::thread([this]() {
        // 复制当前棋盘状态用于计算
        Board boardCopy = board_;

        // 计算最佳落子
        Move move = aiPlayer_->calculateMove(boardCopy);

        // 检查是否被取消
        if (!cancelPrecompute_) {
            std::lock_guard<std::mutex> lock(precomputeMutex_);
            precomputedMove_ = move;
            precomputeValid_ = true;
        }
    });
}

void Game::cancelPrecompute() {
    cancelPrecompute_ = true;
    precomputeValid_ = false;

    // 等待线程结束
    if (precomputeThread_.joinable()) {
        precomputeThread_.join();
    }
}

bool Game::hasPrecomputedMove() const {
    return precomputeValid_.load();
}

Move Game::getPrecomputedMove() {
    std::lock_guard<std::mutex> lock(precomputeMutex_);
    return precomputedMove_;
}

} // namespace gomoku
