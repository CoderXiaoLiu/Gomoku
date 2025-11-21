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
      evaluator_(std::make_unique<Evaluator>()),
      tt_(std::make_unique<TranspositionTable>(128)),  // 默认128MB置换表
      enableTT_(true),  // 默认启用置换表
      enableParallel_(false),  // 优化：禁用多线程（深度浅时单线程更快）
      numThreads_(0) {  // 0表示自动检测
}

// ============================================================================
// 落子决策
// ============================================================================

Move AIPlayer::calculateMove(const Board& board) {
    // 记录开始时间
    startTime_ = std::chrono::steady_clock::now();

    // 如果启用多线程且难度足够（中级以上），使用并行搜索
    if (enableParallel_ && difficulty_ != Difficulty::BEGINNER) {
        return calculateMoveParallel(board);
    }

    // 否则使用原有的单线程搜索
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

void AIPlayer::setEnableTT(bool enable) {
    enableTT_ = enable;
    if (enable && tt_) {
        tt_->clear();  // 清空置换表
    }
}

void AIPlayer::getTTStats(double& hitRate, uint64_t& probes, uint64_t& hits) const {
    if (tt_) {
        hitRate = tt_->getHitRate();
        probes = tt_->getProbes();
        hits = tt_->getHits();
    } else {
        hitRate = 0.0;
        probes = 0;
        hits = 0;
    }
}

void AIPlayer::setEnableParallel(bool enable) {
    enableParallel_ = enable;
}

void AIPlayer::setNumThreads(int numThreads) {
    numThreads_ = numThreads;
}

int AIPlayer::getNumThreads() const {
    if (numThreads_ <= 0) {
        // 自动检测CPU核心数
        int cores = static_cast<int>(std::thread::hardware_concurrency());
        return (cores > 0) ? cores : 4;  // 如果检测失败，默认4线程
    }
    return numThreads_;
}

// ============================================================================
// 搜索算法
// ============================================================================

int AIPlayer::minimax(Board& board, int depth, int alpha, int beta, bool isMaximizing) {
    // 超时检查
    if (isTimeOut()) {
        return evaluator_->evaluate(board, color_);
    }

    // 置换表查询
    uint64_t hash = board.getHash();
    int ttScore;
    if (enableTT_ && tt_ && tt_->probe(hash, depth, alpha, beta, ttScore)) {
        return ttScore;  // 命中，直接返回缓存评分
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
        int score = evaluator_->evaluate(board, color_);
        // 存储到置换表（精确值）
        if (enableTT_ && tt_) {
            tt_->store(hash, depth, score, NodeType::EXACT);
        }
        return score;
    }

    // 生成候选移动
    std::vector<Position> moves = generateMoves(board);

    if (moves.empty()) {
        int score = evaluator_->evaluate(board, color_);
        if (enableTT_ && tt_) {
            tt_->store(hash, depth, score, NodeType::EXACT);
        }
        return score;
    }

    // 移动排序（优化剪枝）
    if (useMoveOrdering()) {
        StoneColor currentPlayer = isMaximizing ? color_ : opponent(color_);
        sortMoves(board, moves, currentPlayer);
    }

    int originalAlpha = alpha;  // 保存原始alpha用于确定节点类型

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

        // 存储到置换表
        if (enableTT_ && tt_) {
            NodeType flag;
            if (maxEval <= originalAlpha) {
                flag = NodeType::UPPER_BOUND;  // Alpha剪枝
            } else if (maxEval >= beta) {
                flag = NodeType::LOWER_BOUND;  // Beta剪枝
            } else {
                flag = NodeType::EXACT;  // 精确值
            }
            tt_->store(hash, depth, maxEval, flag);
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

        // 存储到置换表
        if (enableTT_ && tt_) {
            NodeType flag;
            if (minEval <= originalAlpha) {
                flag = NodeType::UPPER_BOUND;  // Alpha剪枝
            } else if (minEval >= beta) {
                flag = NodeType::LOWER_BOUND;  // Beta剪枝
            } else {
                flag = NodeType::EXACT;  // 精确值
            }
            tt_->store(hash, depth, minEval, flag);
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

Move AIPlayer::calculateMoveParallel(const Board& board) {
    // 生成候选移动
    std::vector<Position> moves = generateMoves(board);

    if (moves.empty()) {
        // 无候选移动，返回中心位置
        int sequenceNumber = board.getMoveCount() + 1;
        return Move(Position(7, 7), color_, sequenceNumber);
    }

    // 移动排序（优化搜索顺序）
    if (useMoveOrdering()) {
        sortMoves(board, moves, color_);
    }

    // 获取线程数
    int numThreads = getNumThreads();

    // 如果候选移动少于线程数，调整线程数
    if (static_cast<int>(moves.size()) < numThreads) {
        numThreads = static_cast<int>(moves.size());
    }

    // 确保至少1个线程
    if (numThreads < 1) {
        numThreads = 1;
    }

    // 使用futures存储异步任务
    std::vector<std::future<std::pair<Position, int>>> futures;
    futures.reserve(numThreads);

    // 为每个线程分配候选移动（round-robin方式）
    for (int threadId = 0; threadId < numThreads; ++threadId) {
        futures.push_back(std::async(std::launch::async, [this, &board, &moves, threadId, numThreads]() {
            Position bestPos = moves[threadId % moves.size()];
            int bestScore = std::numeric_limits<int>::min();

            // 该线程处理的候选移动：threadId, threadId+numThreads, threadId+2*numThreads, ...
            for (size_t i = threadId; i < moves.size(); i += numThreads) {
                if (isTimeOut()) break;

                const Position& pos = moves[i];

                // 创建棋盘副本（每个线程独立）
                Board threadBoard = board.clone();

                // 尝试落子
                threadBoard.placeStone(pos.row, pos.col, color_);

                // Minimax评估（使用共享的置换表）
                int score = minimax(threadBoard, getSearchDepth() - 1,
                                    std::numeric_limits<int>::min(),
                                    std::numeric_limits<int>::max(),
                                    false);

                // 更新最佳移动
                if (score > bestScore) {
                    bestScore = score;
                    bestPos = pos;
                }
            }

            return std::make_pair(bestPos, bestScore);
        }));
    }

    // 收集所有线程的结果
    Position globalBestPos = moves[0];
    int globalBestScore = std::numeric_limits<int>::min();

    for (auto& future : futures) {
        try {
            auto result = future.get();
            if (result.second > globalBestScore) {
                globalBestScore = result.second;
                globalBestPos = result.first;
            }
        } catch (...) {
            // 线程异常处理（记录但继续）
            // 在生产环境中可以添加日志
        }
    }

    // 计算思考时间
    auto endTime = std::chrono::steady_clock::now();
    lastThinkingTime_ = static_cast<int>(
        std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime_).count()
    );

    // 创建Move对象
    int sequenceNumber = board.getMoveCount() + 1;
    return Move(globalBestPos, color_, sequenceNumber);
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
    // 使用90%时限作为安全边界，确保在实际超时前返回
    return elapsed >= static_cast<int>(maxTimeMs_ * 0.9);
}

// ============================================================================
// 难度配置
// ============================================================================

int AIPlayer::getSearchDepth() const {
    switch (difficulty_) {
        case Difficulty::BEGINNER:
            return 1;  // 保持不变
        case Difficulty::INTERMEDIATE:
            return 2;  // 优化：从3降到2（速度提升约3-4倍）
        case Difficulty::ADVANCED:
            return 3;  // 优化：从5降到3（速度提升约5-10倍）
        default:
            return 2;
    }
}

bool AIPlayer::useIterativeDeepening() const {
    return difficulty_ == Difficulty::ADVANCED;
}

bool AIPlayer::useMoveOrdering() const {
    return difficulty_ == Difficulty::INTERMEDIATE || difficulty_ == Difficulty::ADVANCED;
}

} // namespace gomoku
