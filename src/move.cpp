/**
 * @file move.cpp
 * @brief 五子棋AI对战系统 - 落子类实现
 */

#include "move.h"

namespace gomoku {

// ============================================================================
// 构造函数
// ============================================================================

Move::Move()
    : position_(-1, -1),
      player_(StoneColor::EMPTY),
      sequenceNumber_(0),
      timestamp_(std::time(nullptr)) {
}

Move::Move(Position pos, StoneColor player, int seq)
    : position_(pos),
      player_(player),
      sequenceNumber_(seq),
      timestamp_(std::time(nullptr)) {
}

// ============================================================================
// 访问器
// ============================================================================

Position Move::getPosition() const {
    return position_;
}

StoneColor Move::getPlayer() const {
    return player_;
}

int Move::getSequenceNumber() const {
    return sequenceNumber_;
}

std::time_t Move::getTimestamp() const {
    return timestamp_;
}

// ============================================================================
// 验证
// ============================================================================

bool Move::isValid() const {
    return position_.isValid() && player_ != StoneColor::EMPTY && sequenceNumber_ > 0;
}

// ============================================================================
// 比较运算符
// ============================================================================

bool Move::operator==(const Move& other) const {
    return position_ == other.position_ &&
           player_ == other.player_ &&
           sequenceNumber_ == other.sequenceNumber_;
}

bool Move::operator!=(const Move& other) const {
    return !(*this == other);
}

} // namespace gomoku
