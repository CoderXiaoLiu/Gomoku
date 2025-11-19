/**
 * @file evaluator.cpp
 * @brief 五子棋AI对战系统 - 局面评估器实现
 */

#include "evaluator.h"
#include <algorithm>

namespace gomoku {

// ============================================================================
// 构造函数
// ============================================================================

Evaluator::Evaluator() {
    initializePatternScores();
}

void Evaluator::initializePatternScores() {
    patternScores_[Pattern::FIVE]        = 100000;  // 成五，已获胜
    patternScores_[Pattern::OPEN_FOUR]   = 10000;   // 活四，下一步必胜
    patternScores_[Pattern::FOUR]        = 1000;    // 冲四
    patternScores_[Pattern::OPEN_THREE]  = 1000;    // 活三
    patternScores_[Pattern::THREE]       = 100;     // 眠三
    patternScores_[Pattern::OPEN_TWO]    = 100;     // 活二
    patternScores_[Pattern::TWO]         = 10;      // 眠二
    patternScores_[Pattern::ONE]         = 1;       // 单子
    patternScores_[Pattern::NONE]        = 0;       // 无模式
}

// ============================================================================
// 评估接口
// ============================================================================

int Evaluator::evaluate(const Board& board, StoneColor player) const {
    if (player == StoneColor::EMPTY) {
        return 0;
    }

    int myScore = evaluatePlayer(board, player);
    int opponentScore = evaluatePlayer(board, opponent(player));

    return myScore - opponentScore;
}

int Evaluator::evaluatePosition(const Board& board, const Position& pos,
                                 StoneColor player) const {
    if (!pos.isValid() || player == StoneColor::EMPTY) {
        return 0;
    }

    int totalScore = 0;

    // 评估四个方向
    for (Direction dir : {Direction::HORIZONTAL, Direction::VERTICAL,
                          Direction::DIAG_MAIN, Direction::DIAG_ANTI}) {
        totalScore += evaluateLine(board, pos, dir, player);
    }

    return totalScore;
}

int Evaluator::evaluateLine(const Board& board, const Position& pos,
                             Direction dir, StoneColor player) const {
    // 提取该方向的五元组序列
    std::vector<StoneColor> sequence = extractSequence(board, pos, dir, 5);

    // 如果序列不足5个，返回0
    if (sequence.size() < 5) {
        return 0;
    }

    // 识别棋型
    Pattern pattern = detectPattern(sequence, player);

    // 返回棋型评分
    return getPatternScore(pattern);
}

// ============================================================================
// 棋型识别
// ============================================================================

Pattern Evaluator::detectPattern(const std::vector<StoneColor>& sequence,
                                  StoneColor player) const {
    if (sequence.size() < 5) {
        return Pattern::NONE;
    }

    // 统计棋子数量
    int playerCount = 0;
    int opponentCount = 0;
    int emptyCount = 0;

    StoneColor opp = opponent(player);

    for (const auto& color : sequence) {
        if (color == player) {
            playerCount++;
        } else if (color == opp) {
            opponentCount++;
        } else {
            emptyCount++;
        }
    }

    // 如果有对方棋子，无法形成己方棋型
    if (opponentCount > 0) {
        return Pattern::NONE;
    }

    // 根据己方棋子数量和空位判断棋型
    if (playerCount == 5) {
        return Pattern::FIVE;  // ●●●●●
    }

    if (playerCount == 4 && emptyCount == 1) {
        // 判断是活四还是冲四
        // 活四：_●●●●_ (两端都是空)
        // 冲四：○●●●●_ 或 _●●●●○ (一端被堵)

        // 简化判断：如果空位在两端，可能是活四
        if (sequence[0] == StoneColor::EMPTY || sequence[4] == StoneColor::EMPTY) {
            // 需要检查外围是否被堵
            // 这里简化为：如果4个连续则视为冲四，否则可能是开口

            // 检查是否连续4子
            bool consecutive = false;
            for (int i = 0; i <= 1; ++i) {
                if (sequence[i] == player && sequence[i+1] == player &&
                    sequence[i+2] == player && sequence[i+3] == player) {
                    consecutive = true;
                    break;
                }
            }

            if (consecutive) {
                // 如果两端都是空位，认为是活四（简化判断）
                if ((sequence[0] == StoneColor::EMPTY && sequence[1] == player) ||
                    (sequence[4] == StoneColor::EMPTY && sequence[3] == player)) {
                    return Pattern::FOUR;  // 简化为冲四
                }
            }
        }
        return Pattern::FOUR;
    }

    if (playerCount == 3 && emptyCount == 2) {
        // 活三：_●●●_ (三子连续且两端有空)
        // 眠三：●●_●_ 等模式

        // 检查是否连续3子
        bool consecutive = false;
        for (int i = 0; i <= 2; ++i) {
            if (sequence[i] == player && sequence[i+1] == player &&
                sequence[i+2] == player) {
                consecutive = true;
                break;
            }
        }

        if (consecutive) {
            return Pattern::OPEN_THREE;
        } else {
            return Pattern::THREE;
        }
    }

    if (playerCount == 2 && emptyCount == 3) {
        // 活二或眠二

        // 检查是否连续2子
        bool consecutive = false;
        for (int i = 0; i <= 3; ++i) {
            if (sequence[i] == player && sequence[i+1] == player) {
                consecutive = true;
                break;
            }
        }

        if (consecutive) {
            return Pattern::OPEN_TWO;
        } else {
            return Pattern::TWO;
        }
    }

    if (playerCount == 1) {
        return Pattern::ONE;
    }

    return Pattern::NONE;
}

int Evaluator::getPatternScore(Pattern pattern) const {
    auto it = patternScores_.find(pattern);
    if (it != patternScores_.end()) {
        return it->second;
    }
    return 0;
}

// ============================================================================
// 配置
// ============================================================================

void Evaluator::setPatternScore(Pattern pattern, int score) {
    patternScores_[pattern] = score;
}

// ============================================================================
// 私有辅助方法
// ============================================================================

std::vector<StoneColor> Evaluator::extractSequence(const Board& board,
                                                     const Position& pos,
                                                     Direction dir,
                                                     int length) const {
    std::vector<StoneColor> sequence;
    sequence.reserve(length);

    // 获取方向偏移
    int deltaRow = 0, deltaCol = 0;
    switch (dir) {
        case Direction::HORIZONTAL:
            deltaRow = 0; deltaCol = 1;
            break;
        case Direction::VERTICAL:
            deltaRow = 1; deltaCol = 0;
            break;
        case Direction::DIAG_MAIN:
            deltaRow = 1; deltaCol = 1;
            break;
        case Direction::DIAG_ANTI:
            deltaRow = 1; deltaCol = -1;
            break;
    }

    // 从当前位置沿方向提取序列
    int row = pos.row;
    int col = pos.col;

    for (int i = 0; i < length; ++i) {
        // 检查越界
        if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
            break;
        }

        sequence.push_back(board.get(row, col));
        row += deltaRow;
        col += deltaCol;
    }

    return sequence;
}

int Evaluator::evaluatePlayer(const Board& board, StoneColor player) const {
    if (player == StoneColor::EMPTY) {
        return 0;
    }

    int totalScore = 0;

    // 遍历棋盘上所有己方棋子
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (board.get(row, col) == player) {
                // 评估该位置的四个方向
                Position pos(row, col);
                totalScore += evaluatePosition(board, pos, player);
            }
        }
    }

    return totalScore;
}

} // namespace gomoku
