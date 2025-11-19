/**
 * @file ai_player.cpp
 * @brief 五子棋AI对战系统 - AI玩家实现
 */

#include "ai_player.h"
#include <algorithm>
#include <limits>
#include <vector>

namespace gomoku {

// ============================================================================
// 构造函数
// ============================================================================

AIPlayer::AIPlayer(Difficulty difficulty, StoneColor color, int maxTimeMs)
    : difficulty_(difficulty),
      color_(color),
      maxTimeMs_(maxTimeMs),
      lastThinkingTime_(0),
      evaluator_(std::make_unique<Evaluator>()) {
}

// ============================================================================
// 落子决策
// ============================================================================

Move AIPlayer::calculateMove(const Board& board) {
    // 记录开始时间
    startTime_ = std::chrono::steady_clock::now();

    Position bestPos;

    // 根据难度选择策略
    if (difficulty_ == Difficulty::BEGINNER) {
        // 初级：贪心搜索
        bestPos = greedySearch(board);
    } else if (useIterativeDeepening()) {
        // 高级：迭代加深
        Board mutableBoard = board.clone();
        bestPos = iterativeDeepening(mutableBoard, getSearchDepth());
    } else {
        // 中级：固定深度Minimax
        Board mutableBoard = board.clone();
        std::vector<Position> moves = generateMoves(board);

        if (useMoveOrdering()) {
            sortMoves(board, moves, color_);
        }

        int bestScore = std::numeric_limits<int>::min();
        bestPos = moves.empty() ? Position(7, 7) : moves[0];

        for (const auto& pos : moves) {
            if (isTimeOut()) break;

            // 尝试落子
            mutableBoard.placeStone(pos.row, pos.col, color_);

            // Minimax评估
            int score = minimax(mutableBoard, getSearchDepth() - 1,
                                std::numeric_limits<int>::min(),
                                std::numeric_limits<int>::max(),
                                false);

            // 撤销落子
            mutableBoard.undo();

            if (score > bestScore) {
                bestScore = score;
                bestPos = pos;
            }
        }
    }

    // 计算思考时间
    auto endTime = std::chrono::steady_clock::now();
    lastThinkingTime_ = static_cast<int>(
        std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime_).count()
    );

    // 创建Move对象
    int sequenceNumber = board.getMoveCount() + 1;
    return Move(bestPos, color_, sequenceNumber);
}

int AIPlayer::evaluatePosition(const Board& board, const Position& pos) const {
    return evaluator_->evaluatePosition(board, pos, color_);
}

// ============================================================================
// 配置与状态
// ============================================================================

Difficulty AIPlayer::getDifficulty() const {
    return difficulty_;
}

StoneColor AIPlayer::getColor() const {
    return color_;
}

void AIPlayer::setMaxTime(int maxTimeMs) {
    maxTimeMs_ = maxTimeMs;
}

int AIPlayer::getLastThinkingTime() const {
    return lastThinkingTime_;
}

// ============================================================================
// 搜索算法
// ============================================================================

int AIPlayer::minimax(Board& board, int depth, int alpha, int beta, bool isMaximizing) {
    // 超时检查
    if (isTimeOut()) {
        return evaluator_->evaluate(board, color_);
    }

    // 检查游戏结束
    WinResult result = board.checkWin();
    if (result.hasWinner) {
        if (result.winner == color_) {
            return 100000 + depth;  // 己方获胜，深度越浅越好
        } else {
            return -100000 - depth;  // 对方获胜，深度越浅越差
        }
    }

    // 达到搜索深度或棋盘已满
    if (depth == 0 || board.isFull()) {
        return evaluator_->evaluate(board, color_);
    }

    // 生成候选移动
    std::vector<Position> moves = generateMoves(board);

    if (moves.empty()) {
        return evaluator_->evaluate(board, color_);
    }

    // 移动排序（优化剪枝）
    if (useMoveOrdering()) {
        StoneColor currentPlayer = isMaximizing ? color_ : opponent(color_);
        sortMoves(board, moves, currentPlayer);
    }

    if (isMaximizing) {
        // MAX玩家（AI自己）
        int maxEval = std::numeric_limits<int>::min();

        for (const auto& pos : moves) {
            if (isTimeOut()) break;

            board.placeStone(pos.row, pos.col, color_);
            int eval = minimax(board, depth - 1, alpha, beta, false);
            board.undo();

            maxEval = std::max(maxEval, eval);
            alpha = std::max(alpha, eval);

            // Beta剪枝
            if (beta <= alpha) {
                break;
            }
        }

        return maxEval;
    } else {
        // MIN玩家（对手）
        int minEval = std::numeric_limits<int>::max();
        StoneColor opponentColor = opponent(color_);

        for (const auto& pos : moves) {
            if (isTimeOut()) break;

            board.placeStone(pos.row, pos.col, opponentColor);
            int eval = minimax(board, depth - 1, alpha, beta, true);
            board.undo();

            minEval = std::min(minEval, eval);
            beta = std::min(beta, eval);

            // Alpha剪枝
            if (beta <= alpha) {
                break;
            }
        }

        return minEval;
    }
}

Position AIPlayer::iterativeDeepening(Board& board, int maxDepth) {
    Position bestPos(7, 7);
    std::vector<Position> moves = generateMoves(board);

    if (moves.empty()) {
        return bestPos;
    }

    // 从深度1开始逐渐加深
    for (int depth = 1; depth <= maxDepth; ++depth) {
        if (isTimeOut()) break;

        int bestScore = std::numeric_limits<int>::min();
        Position currentBestPos = bestPos;

        for (const auto& pos : moves) {
            if (isTimeOut()) break;

            board.placeStone(pos.row, pos.col, color_);
            int score = minimax(board, depth - 1,
                                std::numeric_limits<int>::min(),
                                std::numeric_limits<int>::max(),
                                false);
            board.undo();

            if (score > bestScore) {
                bestScore = score;
                currentBestPos = pos;
            }
        }

        bestPos = currentBestPos;
    }

    return bestPos;
}

Position AIPlayer::greedySearch(const Board& board) const {
    std::vector<Position> emptyPositions = board.getEmptyPositions();

    if (emptyPositions.empty()) {
        return Position(7, 7);
    }

    Position bestPos = emptyPositions[0];
    int bestScore = std::numeric_limits<int>::min();

    for (const auto& pos : emptyPositions) {
        // 创建临时棋盘评估该位置
        Board tempBoard = board.clone();
        tempBoard.placeStone(pos.row, pos.col, color_);

        int score = evaluator_->evaluate(tempBoard, color_);

        if (score > bestScore) {
            bestScore = score;
            bestPos = pos;
        }
    }

    return bestPos;
}

// ============================================================================
// 候选移动生成与排序
// ============================================================================

std::vector<Position> AIPlayer::generateMoves(const Board& board) const {
    std::vector<Position> moves;

    if (board.getMoveCount() == 0) {
        // 首步落在中心
        moves.push_back(Position(7, 7));
        return moves;
    }

    // 获取所有空位
    std::vector<Position> emptyPositions = board.getEmptyPositions();

    // 限制候选移动数量（优化性能）
    // 只考虑已落子位置周围的空位
    std::vector<Position> candidates;

    for (const auto& pos : emptyPositions) {
        // 检查周围是否有棋子
        bool hasNeighbor = false;

        for (int dr = -2; dr <= 2 && !hasNeighbor; ++dr) {
            for (int dc = -2; dc <= 2 && !hasNeighbor; ++dc) {
                if (dr == 0 && dc == 0) continue;

                int newRow = pos.row + dr;
                int newCol = pos.col + dc;

                if (newRow >= 0 && newRow < BOARD_SIZE &&
                    newCol >= 0 && newCol < BOARD_SIZE) {
                    if (board.get(newRow, newCol) != StoneColor::EMPTY) {
                        hasNeighbor = true;
                    }
                }
            }
        }

        if (hasNeighbor) {
            candidates.push_back(pos);
        }
    }

    // 如果没有候选位置，返回所有空位
    if (candidates.empty()) {
        return emptyPositions;
    }

    return candidates;
}

void AIPlayer::sortMoves(const Board& board, std::vector<Position>& moves,
                         StoneColor player) const {
    // 按评分降序排序
    std::sort(moves.begin(), moves.end(),
        [&board, player, this](const Position& a, const Position& b) {
            int scoreA = evaluator_->evaluatePosition(board, a, player);
            int scoreB = evaluator_->evaluatePosition(board, b, player);
            return scoreA > scoreB;
        }
    );
}

bool AIPlayer::isTimeOut() const {
    auto currentTime = std::chrono::steady_clock::now();
    int elapsed = static_cast<int>(
        std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime_).count()
    );
    return elapsed >= maxTimeMs_;
}

// ============================================================================
// 难度配置
// ============================================================================

int AIPlayer::getSearchDepth() const {
    switch (difficulty_) {
        case Difficulty::BEGINNER:
            return 1;
        case Difficulty::INTERMEDIATE:
            return 3;
        case Difficulty::ADVANCED:
            return 5;
        default:
            return 3;
    }
}

bool AIPlayer::useIterativeDeepening() const {
    return difficulty_ == Difficulty::ADVANCED;
}

bool AIPlayer::useMoveOrdering() const {
    return difficulty_ == Difficulty::INTERMEDIATE || difficulty_ == Difficulty::ADVANCED;
}

} // namespace gomoku
