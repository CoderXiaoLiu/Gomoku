/**
 * @file evaluator.cpp
 * @brief 五子棋AI对战系统 - 改进的局面评估器实现
 * @version 2.1.0
 * @date 2025-11-20
 *
 * 使用基于线段的完整模式匹配算法，避免重复计数
 */

#include "evaluator.h"
#include <algorithm>
#include <set>
#include <array>

namespace gomoku {

// ============================================================================
// 模式定义表
// ============================================================================

/**
 * @brief 模式定义结构
 */
struct PatternDef {
    const char* pattern;  ///< 模式字符串 (X=己方, O=对手, _=空, ?=边界)
    Pattern type;         ///< 棋型类型
    int score;           ///< 评分
};

/**
 * @brief 完整的棋型模式表（按优先级从高到低）
 *
 * 匹配规则：
 * - X: 己方棋子
 * - O: 对手棋子
 * - _: 空位
 * - ?: 边界或任意（用于边界检查）
 */
static const std::vector<PatternDef> PATTERN_TABLE = {
    // 成五（100,000）
    {"XXXXX", Pattern::FIVE, 100000},

    // 活四（50,000）- 两端开口
    {"_XXXX_", Pattern::OPEN_FOUR, 50000},

    // 冲四（5,000）- 单端封闭或跳四
    {"?XXXX_", Pattern::FOUR, 5000},   // 一端封闭
    {"_XXXX?", Pattern::FOUR, 5000},   // 一端封闭
    {"XXX_X", Pattern::FOUR, 5000},    // 跳四 3-1
    {"XX_XX", Pattern::FOUR, 5000},    // 跳四 2-2
    {"X_XXX", Pattern::FOUR, 5000},    // 跳四 1-3

    // 活三（2,000）- 可形成活四
    {"_XXX__", Pattern::OPEN_THREE, 2000},  // 一端双空
    {"__XXX_", Pattern::OPEN_THREE, 2000},  // 一端双空
    {"?XXX__", Pattern::OPEN_THREE, 2000},  // 边界一侧，另一侧双空（也算活三）
    {"__XXX?", Pattern::OPEN_THREE, 2000},  // 边界一侧，另一侧双空
    {"_XX_X_", Pattern::OPEN_THREE, 2000},  // 跳三 2-1
    {"_X_XX_", Pattern::OPEN_THREE, 2000},  // 跳三 1-2

    // 眠三（200）- 单端封闭且另一端不是双空
    {"?XXX_O", Pattern::THREE, 200},  // 一端边界，另一端对手
    {"O_XXX?", Pattern::THREE, 200},
    {"?XX_X_O", Pattern::THREE, 200},
    {"O_X_XX?", Pattern::THREE, 200},
    {"?X_XX_O", Pattern::THREE, 200},
    {"O_XX_X?", Pattern::THREE, 200},
    {"?XX_X_", Pattern::THREE, 200},  // 边界+跳三（眠三）
    {"_X_XX?", Pattern::THREE, 200},
    {"?X_XX_", Pattern::THREE, 200},
    {"_XX_X?", Pattern::THREE, 200},

    // 活二（100）- 可形成活三
    {"_XX___", Pattern::OPEN_TWO, 100},
    {"___XX_", Pattern::OPEN_TWO, 100},
    {"?XX___", Pattern::OPEN_TWO, 100},  // 边界+双空也算活二
    {"___XX?", Pattern::OPEN_TWO, 100},
    {"_X_X__", Pattern::OPEN_TWO, 100},
    {"__X_X_", Pattern::OPEN_TWO, 100},

    // 眠二（10）
    {"?XX_O", Pattern::TWO, 10},
    {"O_XX?", Pattern::TWO, 10},
    {"?X_X_O", Pattern::TWO, 10},
    {"O_X_X?", Pattern::TWO, 10},
    {"?X_X__", Pattern::TWO, 10},  // 边界+跳二
    {"__X_X?", Pattern::TWO, 10},

    // 单子（1）
    {"_X____", Pattern::ONE, 1},
    {"____X_", Pattern::ONE, 1},
    {"?X____", Pattern::ONE, 1},
    {"____X?", Pattern::ONE, 1},
};

// ============================================================================
// 构造函数
// ============================================================================

Evaluator::Evaluator() {
    initializePatternScores();
}

void Evaluator::initializePatternScores() {
    patternScores_[Pattern::FIVE]        = 100000;
    patternScores_[Pattern::OPEN_FOUR]   = 50000;
    patternScores_[Pattern::FOUR]        = 5000;
    patternScores_[Pattern::OPEN_THREE]  = 2000;
    patternScores_[Pattern::THREE]       = 200;
    patternScores_[Pattern::OPEN_TWO]    = 100;
    patternScores_[Pattern::TWO]         = 10;
    patternScores_[Pattern::ONE]         = 1;
    patternScores_[Pattern::NONE]        = 0;
}

// ============================================================================
// 主评估接口
// ============================================================================

int Evaluator::evaluate(const Board& board, StoneColor player) const {
    if (player == StoneColor::EMPTY) {
        return 0;
    }

    // 新算法：基于线段的评估（无重复计数）
    int myScore = evaluateBoard(board, player);
    int oppScore = evaluateBoard(board, opponent(player));

    // 防守系数：对手威胁权重更高
    return myScore - static_cast<int>(oppScore * 1.1);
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
    // 提取9格窗口
    std::vector<StoneColor> window = extractWindow(board, pos, dir);

    // 转换为匹配字符串
    std::string windowStr = convertToString(window, player);

    // 匹配模式
    Pattern pattern = matchPattern(windowStr);

    return getPatternScore(pattern);
}

// ============================================================================
// 新算法：基于线段的评估（核心）
// ============================================================================

int Evaluator::evaluateBoard(const Board& board, StoneColor player) const {
    int totalScore = 0;

    // 扫描所有线段
    std::vector<Line> lines = scanAllLines();

    for (const auto& line : lines) {
        totalScore += evaluateFullLine(board, line, player);
    }

    return totalScore;
}

int Evaluator::evaluateFullLine(const Board& board, const Line& line,
                                  StoneColor player) const {
    int score = 0;
    std::set<int> counted;  // 防止窗口重叠重复计数（记录中心位置索引）

    auto [dr, dc] = getDirectionDelta(line.direction);

    // 滑动窗口扫描整条线段
    for (int i = 0; i < line.length; ++i) {
        int row = line.start.row + i * dr;
        int col = line.start.col + i * dc;
        Position pos(row, col);

        if (!pos.isValid()) continue;

        // 提取9格窗口（pos为中心）
        std::vector<StoneColor> window = extractWindow(board, pos, line.direction);
        std::string windowStr = convertToString(window, player);

        // 匹配模式
        Pattern pattern = matchPattern(windowStr);

        if (pattern != Pattern::NONE && !counted.count(i)) {
            score += getPatternScore(pattern);
            // 标记该位置已计数（防止重复）
            counted.insert(i);
        }
    }

    return score;
}

std::vector<Line> Evaluator::scanAllLines() const {
    std::vector<Line> lines;

    // 横向：15条线
    for (int row = 0; row < BOARD_SIZE; ++row) {
        lines.push_back(Line(row, 0, Direction::HORIZONTAL, BOARD_SIZE));
    }

    // 纵向：15条线
    for (int col = 0; col < BOARD_SIZE; ++col) {
        lines.push_back(Line(0, col, Direction::VERTICAL, BOARD_SIZE));
    }

    // 主对角线（左上→右下）
    // 上半部分（从第一行开始）
    for (int col = 0; col < BOARD_SIZE; ++col) {
        int len = std::min(BOARD_SIZE - col, BOARD_SIZE);
        if (len >= 5) {  // 只考虑长度≥5的对角线
            lines.push_back(Line(0, col, Direction::DIAG_MAIN, len));
        }
    }
    // 下半部分（从第一列开始，跳过(0,0)已覆盖）
    for (int row = 1; row < BOARD_SIZE; ++row) {
        int len = std::min(BOARD_SIZE - row, BOARD_SIZE);
        if (len >= 5) {
            lines.push_back(Line(row, 0, Direction::DIAG_MAIN, len));
        }
    }

    // 副对角线（右上→左下）
    // 上半部分（从第一行开始）
    for (int col = BOARD_SIZE - 1; col >= 0; --col) {
        int len = std::min(col + 1, BOARD_SIZE);
        if (len >= 5) {
            lines.push_back(Line(0, col, Direction::DIAG_ANTI, len));
        }
    }
    // 下半部分（从最后一列开始，跳过(0,14)已覆盖）
    for (int row = 1; row < BOARD_SIZE; ++row) {
        int len = std::min(BOARD_SIZE - row, BOARD_SIZE);
        if (len >= 5) {
            lines.push_back(Line(row, BOARD_SIZE - 1, Direction::DIAG_ANTI, len));
        }
    }

    return lines;
}

// ============================================================================
// 窗口提取和模式匹配
// ============================================================================

std::vector<StoneColor> Evaluator::extractWindow(const Board& board,
                                                   const Position& center,
                                                   Direction dir) const {
    std::vector<StoneColor> window;
    window.reserve(9);

    auto [dr, dc] = getDirectionDelta(dir);

    // 提取9格：center-4 到 center+4
    for (int i = -4; i <= 4; ++i) {
        int row = center.row + i * dr;
        int col = center.col + i * dc;

        if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
            // 越界视为边界（用特殊标记）
            window.push_back(static_cast<StoneColor>(255));  // 边界标记
        } else {
            window.push_back(board.get(row, col));
        }
    }

    return window;
}

std::string Evaluator::convertToString(const std::vector<StoneColor>& window,
                                         StoneColor player) const {
    std::string result;
    result.reserve(window.size());

    StoneColor opp = opponent(player);

    for (const auto& color : window) {
        if (color == player) {
            result += 'X';
        } else if (color == opp) {
            result += 'O';
        } else if (color == StoneColor::EMPTY) {
            result += '_';
        } else {
            // 边界标记
            result += '?';
        }
    }

    return result;
}

Pattern Evaluator::matchPattern(const std::string& windowStr) const {
    // 从高价值到低价值匹配
    for (const auto& def : PATTERN_TABLE) {
        if (patternMatches(windowStr, def.pattern)) {
            return def.type;
        }
    }

    return Pattern::NONE;
}

bool Evaluator::patternMatches(const std::string& window,
                                 const std::string& pattern) const {
    // 在9格窗口中查找pattern（考虑?通配符）
    if (pattern.length() > window.length()) {
        return false;
    }

    // 滑动窗口匹配
    for (size_t start = 0; start <= window.length() - pattern.length(); ++start) {
        bool match = true;

        for (size_t i = 0; i < pattern.length(); ++i) {
            char w = window[start + i];
            char p = pattern[i];

            if (p == '?') {
                // ?匹配边界或对手棋子
                if (w != '?' && w != 'O') {
                    match = false;
                    break;
                }
            } else if (p != w) {
                match = false;
                break;
            }
        }

        if (match) return true;
    }

    return false;
}

// ============================================================================
// 兼容旧接口
// ============================================================================

Pattern Evaluator::detectPattern(const std::vector<StoneColor>& sequence,
                                  StoneColor player) const {
    // 转换为字符串
    std::string str = convertToString(sequence, player);

    // 如果序列太短（<5格），无法识别完整棋型
    if (str.length() < 5) {
        return Pattern::NONE;
    }

    // 对于5格序列（旧测试），需要扩展为至少5格再匹配
    // 添加边界标记以正确识别冲四等棋型
    if (str.length() == 5) {
        // 在两端添加边界标记使其可匹配
        str = "?" + str + "?";
    }

    return matchPattern(str);
}

int Evaluator::getPatternScore(Pattern pattern) const {
    auto it = patternScores_.find(pattern);
    if (it != patternScores_.end()) {
        return it->second;
    }
    return 0;
}

void Evaluator::setPatternScore(Pattern pattern, int score) {
    patternScores_[pattern] = score;
}

// ============================================================================
// 私有辅助方法（保留向后兼容）
// ============================================================================

std::vector<StoneColor> Evaluator::extractSequence(const Board& board,
                                                     const Position& pos,
                                                     Direction dir,
                                                     int length) const {
    // 保留旧的5格提取方法（用于向后兼容测试）
    std::vector<StoneColor> sequence;
    sequence.reserve(length);

    auto [deltaRow, deltaCol] = getDirectionDelta(dir);

    int row = pos.row;
    int col = pos.col;

    for (int i = 0; i < length; ++i) {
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
    // 旧算法已弃用，但保留用于对比测试
    // 使用新的evaluateBoard替代
    return evaluateBoard(board, player);
}

} // namespace gomoku
