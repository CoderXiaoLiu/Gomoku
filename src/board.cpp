/**
 * @file board.cpp
 * @brief 五子棋AI对战系统 - 棋盘类实现
 */

#include "board.h"
#include "zobrist.h"
#include <sstream>
#include <algorithm>

namespace gomoku {

// ============================================================================
// 构造与初始化
// ============================================================================

Board::Board() {
    // 确保Zobrist哈希表已初始化
    ZobristHash::initialize();
    reset();
}

void Board::reset() {
    // 清空所有棋子
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            grid_[row][col] = StoneColor::EMPTY;
        }
    }

    // 清空历史
    moveHistory_.clear();
    lastMove_ = std::nullopt;

    // 重置哈希值（空棋盘哈希为0）
    zobristHash_ = 0;
}

// ============================================================================
// 落子操作
// ============================================================================

bool Board::placeStone(int row, int col, StoneColor color) {
    // 验证位置有效性
    if (!isValidMove(row, col)) {
        return false;
    }

    // 验证颜色有效性（不能是EMPTY）
    if (color == StoneColor::EMPTY) {
        return false;
    }

    // 放置棋子
    grid_[row][col] = color;

    // 更新Zobrist哈希（增量更新）
    zobristHash_ ^= ZobristHash::get(row, col, color);

    // 更新历史
    int sequenceNumber = static_cast<int>(moveHistory_.size()) + 1;
    Move move(Position(row, col), color, sequenceNumber);
    moveHistory_.push_back(move);

    // 更新最后一步
    lastMove_ = Position(row, col);

    return true;
}

bool Board::isValidMove(int row, int col) const {
    // 检查坐标范围
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return false;
    }

    // 检查位置是否为空
    return grid_[row][col] == StoneColor::EMPTY;
}

// ============================================================================
// 状态查询
// ============================================================================

StoneColor Board::get(int row, int col) const {
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return StoneColor::EMPTY;
    }
    return grid_[row][col];
}

std::vector<Position> Board::getEmptyPositions() const {
    std::vector<Position> emptyPositions;
    emptyPositions.reserve(BOARD_SIZE * BOARD_SIZE);

    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (grid_[row][col] == StoneColor::EMPTY) {
                emptyPositions.emplace_back(row, col);
            }
        }
    }

    return emptyPositions;
}

int Board::getMoveCount() const {
    return static_cast<int>(moveHistory_.size());
}

bool Board::isFull() const {
    return getMoveCount() >= (BOARD_SIZE * BOARD_SIZE);
}

// ============================================================================
// 获胜检测
// ============================================================================

WinResult Board::checkWin() const {
    // 检查所有位置的四个方向
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            StoneColor color = grid_[row][col];

            // 跳过空位
            if (color == StoneColor::EMPTY) {
                continue;
            }

            // 检查四个方向
            for (Direction dir : {Direction::HORIZONTAL, Direction::VERTICAL,
                                  Direction::DIAG_MAIN, Direction::DIAG_ANTI}) {
                std::vector<Position> line = checkDirection(row, col, dir, color);

                if (line.size() == WIN_COUNT) {
                    return WinResult::win(color, line);
                }
            }
        }
    }

    return WinResult::noWinner();
}

std::vector<Position> Board::checkDirection(int startRow, int startCol,
                                              Direction dir, StoneColor color) const {
    std::vector<Position> line;
    line.reserve(WIN_COUNT);

    auto [deltaRow, deltaCol] = getDirectionOffset(dir);

    // 从起始位置沿方向收集连续的同色棋子
    int row = startRow;
    int col = startCol;

    for (int i = 0; i < WIN_COUNT; ++i) {
        // 检查越界
        if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
            return {};  // 越界，返回空
        }

        // 检查颜色是否匹配
        if (grid_[row][col] != color) {
            return {};  // 颜色不匹配，返回空
        }

        line.emplace_back(row, col);
        row += deltaRow;
        col += deltaCol;
    }

    return line;
}

std::pair<int, int> Board::getDirectionOffset(Direction dir) const {
    switch (dir) {
        case Direction::HORIZONTAL:
            return {0, 1};   // 向右 →
        case Direction::VERTICAL:
            return {1, 0};   // 向下 ↓
        case Direction::DIAG_MAIN:
            return {1, 1};   // 右下 ↘
        case Direction::DIAG_ANTI:
            return {1, -1};  // 左下 ↙
        default:
            return {0, 0};
    }
}

// ============================================================================
// 历史管理
// ============================================================================

const std::vector<Move>& Board::getHistory() const {
    return moveHistory_;
}

std::optional<Position> Board::getLastMove() const {
    return lastMove_;
}

bool Board::undo() {
    // 检查是否有历史可撤销
    if (moveHistory_.empty()) {
        return false;
    }

    // 获取最后一步
    const Move& lastMove = moveHistory_.back();
    Position pos = lastMove.getPosition();
    StoneColor color = lastMove.getPlayer();

    // 清除棋盘上的棋子
    grid_[pos.row][pos.col] = StoneColor::EMPTY;

    // 恢复Zobrist哈希（XOR同一个值恢复）
    zobristHash_ ^= ZobristHash::get(pos.row, pos.col, color);

    // 移除历史记录
    moveHistory_.pop_back();

    // 更新lastMove_
    if (moveHistory_.empty()) {
        lastMove_ = std::nullopt;
    } else {
        lastMove_ = moveHistory_.back().getPosition();
    }

    return true;
}

// ============================================================================
// 辅助功能
// ============================================================================

Board Board::clone() const {
    Board newBoard;

    // 复制棋盘网格
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            newBoard.grid_[row][col] = grid_[row][col];
        }
    }

    // 复制历史
    newBoard.moveHistory_ = moveHistory_;
    newBoard.lastMove_ = lastMove_;

    // 复制Zobrist哈希
    newBoard.zobristHash_ = zobristHash_;

    return newBoard;
}

std::string Board::exportHistory() const {
    if (moveHistory_.empty()) {
        return "No moves yet.";
    }

    std::ostringstream oss;
    oss << "Move History (" << moveHistory_.size() << " moves):\n";
    oss << "----------------------------------------\n";

    for (const auto& move : moveHistory_) {
        Position pos = move.getPosition();
        oss << "Move " << move.getSequenceNumber() << ": "
            << toString(move.getPlayer()) << " at ("
            << pos.row << ", " << pos.col << ")\n";
    }

    return oss.str();
}

uint64_t Board::getHash() const {
    return zobristHash_;
}

} // namespace gomoku
