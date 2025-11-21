# 设计文档:AI搜索算法增强

## 技术决策

### 1. 历史启发(History Heuristic)实现

**选择: 基于位置的二维历史表**

**数据结构**:
```cpp
class HistoryTable {
private:
    int table_[BOARD_SIZE][BOARD_SIZE];  // 15x15矩阵
public:
    void update(Position pos, int depth);  // 更新权重
    int getScore(Position pos) const;      // 获取权重
    void clear();                          // 清空表
};
```

**更新策略**:
- 导致Beta剪枝的走法: `table_[row][col] += depth * depth`
- 权重与深度平方成正比(深层剪枝更有价值)
- 新局开始时清空历史表

**理由**:
- **简单高效**: O(1)查询和更新
- **内存友好**: 15x15xsizeof(int) = 900字节
- **深度加权**: 深层剪枝价值更高,权重更大

---

### 2. Negamax算法重构

**Minimax vs Negamax对比**:

**旧代码(Minimax)**:
```cpp
int AIPlayer::minimax(Board& board, int depth, int alpha, int beta, bool isMaximizing) {
    if (depth == 0) {
        StoneColor player = isMaximizing ? color_ : opponent(color_);
        return evaluator_->evaluate(board, player);  // MAX玩家视角
    }

    if (isMaximizing) {
        int maxEval = -INF;
        for (auto& pos : generateMoves(board)) {
            board.place(pos, color_);
            int eval = minimax(board, depth-1, alpha, beta, false);
            board.undo();
            maxEval = max(maxEval, eval);
            alpha = max(alpha, eval);
            if (beta <= alpha) break;  // Beta剪枝
        }
        return maxEval;
    } else {
        int minEval = INF;
        for (auto& pos : generateMoves(board)) {
            board.place(pos, opponent(color_));
            int eval = minimax(board, depth-1, alpha, beta, true);
            board.undo();
            minEval = min(minEval, eval);
            beta = min(beta, eval);
            if (beta <= alpha) break;  // Alpha剪枝
        }
        return minEval;
    }
}
```

**新代码(Negamax)**:
```cpp
int AIPlayer::negamax(Board& board, int depth, int alpha, int beta, StoneColor player) {
    if (depth == 0) {
        // 总是从当前玩家视角评估
        return evaluator_->evaluate(board, player);
    }

    int maxEval = -INF;
    std::vector<Position> moves = generateMoves(board);
    sortMoves(board, moves, player);  // 集成历史启发

    for (auto& pos : moves) {
        board.place(pos, player);
        // 递归调用时取相反数(切换视角)
        int eval = -negamax(board, depth-1, -beta, -alpha, opponent(player));
        board.undo();

        if (eval > maxEval) {
            maxEval = eval;
            if (eval >= beta) {
                // Beta剪枝,更新历史表
                history_->update(pos, depth);
                return beta;
            }
            alpha = max(alpha, eval);
        }
    }
    return maxEval;
}
```

**关键差异**:
- **统一逻辑**: 只有一个搜索分支(消除if-else)
- **取反技巧**: 对手最优 = 我方最差 → 取反后变为我方最优
- **代码减少**: ~60行 → ~30行(减少50%)

---

### 3. 移动排序优化

**排序策略(优先级递减)**:
```cpp
void AIPlayer::sortMoves(Board& board, std::vector<Position>& moves, StoneColor player) {
    // 1. 置换表最佳走法(如果存在)
    Position ttBestMove = tt_->getBestMove(board.getHash());
    if (ttBestMove.isValid()) {
        // 将置换表走法移到首位
        moveToFront(moves, ttBestMove);
    }

    // 2. 按综合评分排序
    std::sort(moves.begin(), moves.end(), [&](const Position& a, const Position& b) {
        int scoreA = evaluator_->evaluatePosition(board, a, player)
                   + history_->getScore(a);  // 静态评估 + 历史权重
        int scoreB = evaluator_->evaluatePosition(board, b, player)
                   + history_->getScore(b);
        return scoreA > scoreB;
    });
}
```

**排序效果**:
- 置换表走法: 命中率30-40%,直接作为最优
- 历史启发: 提升20-30%的剪枝效率
- 静态评估: 基础排序保底

---

### 4. 历史表更新时机

**更新规则**:
```cpp
int negamax(...) {
    for (auto& pos : moves) {
        int eval = -negamax(...);
        if (eval >= beta) {
            // Beta剪枝发生,说明这是个"好走法"
            history_->update(pos, depth);
            return beta;
        }
    }
}
```

**权重计算**:
```cpp
void HistoryTable::update(Position pos, int depth) {
    table_[pos.row][pos.col] += depth * depth;
    // 防止溢出:权重 > 10000时衰减
    if (table_[pos.row][pos.col] > 10000) {
        decay();  // 所有权重 /= 2
    }
}
```

---

## 性能分析

### 搜索节点数对比(预期)

**测试场景**:中局(30子),搜索深度6

| 算法组合 | 搜索节点数 | 相对减少 |
|---------|-----------|---------|
| Minimax(无历史) | 100,000 | 基准 |
| Minimax(有历史) | 75,000 | -25% |
| Negamax(无历史) | 100,000 | 0% |
| **Negamax(有历史)** | **70,000** | **-30%** |

### 内存占用
- HistoryTable: 900字节(可忽略)
- 代码大小减少: ~2KB(移除冗余逻辑)

---

## 测试策略

### 单元测试
- **HistoryTable**: 更新、查询、清空、衰减
- **Negamax**: 等价性测试(与Minimax结果一致)

### 对比测试
- **棋力测试**: Negamax vs Minimax对战100局,胜率 ~50%(等价)
- **性能测试**: 相同局面搜索节点数减少 > 20%

### 回归测试
- 确保现有AI测试用例全部通过
- 置换表和多线程功能不受影响

---

## 风险与缓解

### 风险1: Negamax引入Bug
**缓解**: 保留Minimax代码,对比测试验证等价性

### 风险2: 历史表误导搜索
**缓解**: 定期衰减权重,避免过时数据影响

### 风险3: 性能提升不达预期
**缓解**: 可通过配置禁用历史启发,回退到原算法
