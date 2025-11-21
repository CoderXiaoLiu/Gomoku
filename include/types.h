/**
 * @file types.h
 * @brief 五子棋AI对战系统 - 核心类型定义
 * @version 1.0.0
 * @date 2025-11-19
 *
 * 定义系统中使用的基础类型、枚举和常量
 */

#ifndef GOMOKU_TYPES_H
#define GOMOKU_TYPES_H

#include <cstdint>
#include <vector>
#include <optional>
#include <string>

namespace gomoku {

// ============================================================================
// 常量定义
// ============================================================================

/// 棋盘大小（15×15标准五子棋）
constexpr int BOARD_SIZE = 15;

/// 获胜所需连续棋子数
constexpr int WIN_COUNT = 5;

/// 默认AI最大思考时间（毫秒）
/// 优化：从1000ms降到500ms，进一步提升响应速度
constexpr int DEFAULT_MAX_TIME_MS = 500;

/// 最小每步时间限制（秒）
constexpr int MIN_TIME_PER_MOVE = 5;

// ============================================================================
// 枚举类型
// ============================================================================

/**
 * @brief 棋子颜色/棋盘位置状态
 */
enum class StoneColor : uint8_t {
    EMPTY = 0,  ///< 空位
    BLACK = 1,  ///< 黑棋
    WHITE = 2   ///< 白棋
};

/**
 * @brief 游戏状态
 */
enum class GameStatus {
    NOT_STARTED,   ///< 游戏未开始
    ONGOING,       ///< 游戏进行中
    BLACK_WIN,     ///< 黑方获胜
    WHITE_WIN,     ///< 白方获胜
    DRAW,          ///< 平局
    TIMEOUT_BLACK, ///< 黑方超时
    TIMEOUT_WHITE  ///< 白方超时
};

/**
 * @brief AI难度级别
 */
enum class Difficulty {
    BEGINNER,      ///< 初级（深度1，贪心）
    INTERMEDIATE,  ///< 中级（深度3-4，Minimax）
    ADVANCED       ///< 高级（深度5-6，迭代加深）
};

/**
 * @brief 方向枚举（用于五元组评估）
 */
enum class Direction {
    HORIZONTAL,   ///< 横向（→）
    VERTICAL,     ///< 纵向（↓）
    DIAG_MAIN,    ///< 主对角线（↘）
    DIAG_ANTI     ///< 副对角线（↙）
};

/**
 * @brief 棋型模式（用于五元组评估）
 */
enum class Pattern {
    FIVE,        ///< 成五: ●●●●●
    OPEN_FOUR,   ///< 活四: _●●●●_
    FOUR,        ///< 冲四: ○●●●●_
    OPEN_THREE,  ///< 活三: _●●●_
    THREE,       ///< 眠三: ○●●●_
    OPEN_TWO,    ///< 活二: _●●_
    TWO,         ///< 眠二: ○●●_
    ONE,         ///< 单子: _●_
    NONE         ///< 无模式
};

// ============================================================================
// 结构体类型
// ============================================================================

/**
 * @brief 棋盘位置坐标
 */
struct Position {
    int row;  ///< 行坐标 [0, 14]
    int col;  ///< 列坐标 [0, 14]

    /// 默认构造函数
    Position() : row(-1), col(-1) {}

    /// 构造函数
    Position(int r, int c) : row(r), col(c) {}

    /// 验证坐标是否有效
    bool isValid() const {
        return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
    }

    /// 相等比较
    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }

    /// 不等比较
    bool operator!=(const Position& other) const {
        return !(*this == other);
    }

    /// 小于比较（用于std::map等）
    bool operator<(const Position& other) const {
        if (row != other.row) return row < other.row;
        return col < other.col;
    }
};

/**
 * @brief 获胜结果
 */
struct WinResult {
    bool hasWinner;                    ///< 是否存在获胜方
    StoneColor winner;                 ///< 获胜方颜色
    std::vector<Position> winningLine; ///< 获胜的五连位置

    /// 创建"无获胜者"结果
    static WinResult noWinner() {
        return WinResult{false, StoneColor::EMPTY, {}};
    }

    /// 创建获胜结果
    static WinResult win(StoneColor w, const std::vector<Position>& line) {
        return WinResult{true, w, line};
    }
};

/**
 * @brief 游戏配置
 */
struct GameConfig {
    StoneColor playerColor;   ///< 玩家执棋颜色（默认BLACK）
    Difficulty aiDifficulty;  ///< AI难度级别（默认INTERMEDIATE）
    int maxTimePerMove;       ///< AI单步最大思考时间（毫秒）
    bool enableTimer;         ///< 是否启用计时器（默认false）
    int timePerMove;          ///< 每步时间限制（秒，默认30）

    /// 默认配置
    static GameConfig defaultConfig() {
        return GameConfig{
            StoneColor::BLACK,
            Difficulty::INTERMEDIATE,
            DEFAULT_MAX_TIME_MS,
            false,  // enableTimer
            30      // timePerMove
        };
    }
};

// ============================================================================
// 辅助函数
// ============================================================================

/**
 * @brief 获取对手颜色
 * @param color 当前颜色
 * @return 对手颜色（BLACK<->WHITE，EMPTY返回EMPTY）
 */
inline StoneColor opponent(StoneColor color) {
    if (color == StoneColor::BLACK) return StoneColor::WHITE;
    if (color == StoneColor::WHITE) return StoneColor::BLACK;
    return StoneColor::EMPTY;
}

/**
 * @brief 将StoneColor转换为字符串
 */
inline const char* toString(StoneColor color) {
    switch (color) {
        case StoneColor::EMPTY: return "Empty";
        case StoneColor::BLACK: return "Black";
        case StoneColor::WHITE: return "White";
        default: return "Unknown";
    }
}

/**
 * @brief 将GameStatus转换为字符串
 */
inline const char* toString(GameStatus status) {
    switch (status) {
        case GameStatus::NOT_STARTED: return "Not Started";
        case GameStatus::ONGOING: return "Ongoing";
        case GameStatus::BLACK_WIN: return "Black Wins";
        case GameStatus::WHITE_WIN: return "White Wins";
        case GameStatus::DRAW: return "Draw";
        case GameStatus::TIMEOUT_BLACK: return "Black Timeout";
        case GameStatus::TIMEOUT_WHITE: return "White Timeout";
        default: return "Unknown";
    }
}

/**
 * @brief 将Difficulty转换为字符串
 */
inline const char* toString(Difficulty diff) {
    switch (diff) {
        case Difficulty::BEGINNER: return "Beginner";
        case Difficulty::INTERMEDIATE: return "Intermediate";
        case Difficulty::ADVANCED: return "Advanced";
        default: return "Unknown";
    }
}

/**
 * @brief 将Pattern转换为字符串
 */
inline const char* toString(Pattern pattern) {
    switch (pattern) {
        case Pattern::FIVE: return "Five";
        case Pattern::OPEN_FOUR: return "Open Four";
        case Pattern::FOUR: return "Four";
        case Pattern::OPEN_THREE: return "Open Three";
        case Pattern::THREE: return "Three";
        case Pattern::OPEN_TWO: return "Open Two";
        case Pattern::TWO: return "Two";
        case Pattern::ONE: return "One";
        case Pattern::NONE: return "None";
        default: return "Unknown";
    }
}

/**
 * @brief 将Direction转换为字符串
 */
inline const char* toString(Direction dir) {
    switch (dir) {
        case Direction::HORIZONTAL: return "Horizontal";
        case Direction::VERTICAL: return "Vertical";
        case Direction::DIAG_MAIN: return "Diagonal Main";
        case Direction::DIAG_ANTI: return "Diagonal Anti";
        default: return "Unknown";
    }
}

/**
 * @brief 获取方向的增量（用于线段扫描）
 * @param dir 方向
 * @return {deltaRow, deltaCol}
 */
inline std::pair<int, int> getDirectionDelta(Direction dir) {
    switch (dir) {
        case Direction::HORIZONTAL: return {0, 1};
        case Direction::VERTICAL: return {1, 0};
        case Direction::DIAG_MAIN: return {1, 1};
        case Direction::DIAG_ANTI: return {1, -1};
        default: return {0, 0};
    }
}

/**
 * @brief 线段定义（用于基于线段的评估）
 */
struct Line {
    Position start;       ///< 起始位置
    Direction direction;  ///< 方向
    int length;          ///< 长度

    Line() : start(), direction(Direction::HORIZONTAL), length(0) {}
    Line(Position s, Direction d, int len = BOARD_SIZE)
        : start(s), direction(d), length(len) {}
    Line(int row, int col, Direction d, int len = BOARD_SIZE)
        : start(row, col), direction(d), length(len) {}
};

} // namespace gomoku

#endif // GOMOKU_TYPES_H
