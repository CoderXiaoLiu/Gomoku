# 设计文档：改进AI评估算法

## 架构概览

改进评估算法的核心是**从基于点的评估转变为基于线段的评估**，同时引入**完整模式匹配**系统。

```
旧架构（存在重复计数）:
Board → evaluatePlayer() → 遍历每个棋子 → evaluatePosition() → 评估4个方向 → 累加
                                                                    ↓
                                                              重复计数5次

新架构（无重复）:
Board → evaluateBoard() → 扫描所有线段 → extractLine() → detectPatterns() → 累加
                              ↓                              ↓
                         每条线只评估一次              完整9格窗口匹配
```

## 核心组件设计

### 1. 线段扫描器 (Line Scanner)

**目的**: 遍历棋盘上所有可能的线段，每条线只扫描一次

**实现**:
```cpp
// 伪代码
std::vector<Line> scanAllLines(const Board& board) {
    std::vector<Line> lines;

    // 横向：每行扫描一次
    for (int row = 0; row < BOARD_SIZE; ++row) {
        lines.push_back(Line(row, 0, Direction::HORIZONTAL));
    }

    // 纵向：每列扫描一次
    for (int col = 0; col < BOARD_SIZE; ++col) {
        lines.push_back(Line(0, col, Direction::VERTICAL));
    }

    // 主对角线：左上到右下
    // 副对角线：右上到左下
    // ...

    return lines;
}
```

**关键**: 每条线只产生一个Line对象，避免重复。

### 2. 模式匹配器 (Pattern Matcher)

**目的**: 在9格窗口内识别所有标准棋型

**窗口设计**:
```
位置索引：-4  -3  -2  -1  [0]  +1  +2  +3  +4
示例：     _   ●   ●   _   ●   ●   _   _   ○
                     ↑
                  当前检查位置
```

**模式定义表**:
```cpp
struct PatternDefinition {
    std::string pattern;  // 使用字符串表示：X=己方, O=对手, _=空, ?=任意
    Pattern type;
    int score;
};

const std::vector<PatternDefinition> PATTERN_TABLE = {
    // 成五
    {"XXXXX", Pattern::FIVE, 100000},

    // 活四（两端开口）
    {"_XXXX_", Pattern::OPEN_FOUR, 50000},

    // 冲四（一端封闭或跳四）
    {"OXXXX_", Pattern::FOUR, 5000},
    {"_XXXXO", Pattern::FOUR, 5000},
    {"XXX_X", Pattern::FOUR, 5000},
    {"XX_XX", Pattern::FOUR, 5000},
    {"X_XXX", Pattern::FOUR, 5000},

    // 活三（可形成活四）
    {"_XXX__", Pattern::OPEN_THREE, 2000},
    {"__XXX_", Pattern::OPEN_THREE, 2000},
    {"_X_XX_", Pattern::OPEN_THREE, 2000},
    {"_XX_X_", Pattern::OPEN_THREE, 2000},

    // 眠三（单端封闭）
    {"OXXX__", Pattern::THREE, 200},
    {"__XXXO", Pattern::THREE, 200},
    {"OXX_X_", Pattern::THREE, 200},
    // ...

    // 活二
    {"_XX___", Pattern::OPEN_TWO, 100},
    {"___XX_", Pattern::OPEN_TWO, 100},
    {"_X_X__", Pattern::OPEN_TWO, 100},
    // ...
};
```

**匹配算法**:
```cpp
Pattern matchPattern(const std::vector<StoneColor>& window, StoneColor player) {
    // 转换窗口为字符串
    std::string windowStr = convertToString(window, player);

    // 从高价值到低价值匹配
    for (const auto& def : PATTERN_TABLE) {
        if (matches(windowStr, def.pattern)) {
            return def.type;
        }
    }

    return Pattern::NONE;
}
```

### 3. 窗口提取器 (Window Extractor)

**目的**: 提取9格窗口序列

**实现**:
```cpp
std::vector<StoneColor> extractWindow(const Board& board,
                                       Position center,
                                       Direction dir) {
    std::vector<StoneColor> window;

    // 向后4格
    for (int i = -4; i <= 4; ++i) {
        Position pos = center + delta(dir) * i;
        if (pos.isValid()) {
            window.push_back(board.get(pos));
        } else {
            // 越界视为对手棋子（封闭边界）
            window.push_back(StoneColor::OPPONENT_MARKER);
        }
    }

    return window;
}
```

### 4. 线段评估器 (Line Evaluator)

**目的**: 评估一条完整线段上的所有模式

**滑动窗口**:
```cpp
int evaluateLine(const Board& board, const Line& line, StoneColor player) {
    int score = 0;
    std::set<Position> counted;  // 防止窗口重叠重复计数

    Position pos = line.start;
    while (pos.isValid()) {
        // 提取9格窗口
        auto window = extractWindow(board, pos, line.direction);

        // 检测模式
        Pattern pattern = matchPattern(window, player);

        if (pattern != Pattern::NONE && !counted.count(pos)) {
            score += getPatternScore(pattern);
            counted.insert(pos);
        }

        // 移动到下一个位置
        pos = pos + delta(line.direction);
    }

    return score;
}
```

### 5. 复合威胁检测器 (Threat Detector)

**目的**: 识别多个棋型组合形成的必胜局面

**检测类型**:
1. **双活三**: 同一落子点形成两个活三
2. **四三**: 同一落子点形成冲四+活三
3. **双冲四**: 同一落子点形成两个冲四

**实现**:
```cpp
int detectThreats(const Board& board, StoneColor player) {
    int threatScore = 0;

    // 对每个空位，模拟落子检测
    for (auto pos : board.getEmptyPositions()) {
        Board temp = board.clone();
        temp.placeStone(pos, player);

        // 统计该位置形成的高价值棋型
        std::vector<Pattern> patterns = detectAllPatterns(temp, pos, player);

        int openThreeCount = count(patterns, Pattern::OPEN_THREE);
        int fourCount = count(patterns, Pattern::FOUR);

        if (openThreeCount >= 2) {
            threatScore += 10000;  // 双活三必胜
        } else if (fourCount >= 1 && openThreeCount >= 1) {
            threatScore += 10000;  // 四三必胜
        } else if (fourCount >= 2) {
            threatScore += 8000;   // 双冲四强势
        }
    }

    return threatScore;
}
```

### 6. 新评估函数架构

**主入口**:
```cpp
int Evaluator::evaluate(const Board& board, StoneColor player) {
    int myScore = evaluateBoard(board, player);
    int oppScore = evaluateBoard(board, opponent(player));

    // 防守系数：对手威胁权重更高
    return myScore - (oppScore * 1.1);
}
```

**核心评估**:
```cpp
int Evaluator::evaluateBoard(const Board& board, StoneColor player) {
    int totalScore = 0;

    // 1. 基于线段的评估（避免重复计数）
    auto lines = scanAllLines(board);
    for (const auto& line : lines) {
        totalScore += evaluateLine(board, line, player);
    }

    // 2. 位置价值加成（中心区域）
    totalScore += evaluatePositionValues(board, player);

    // 3. 复合威胁检测
    totalScore += detectThreats(board, player);

    return totalScore;
}
```

## 数据结构

### Line 结构
```cpp
struct Line {
    Position start;        // 起始位置
    Direction direction;   // 方向
    int length;           // 长度（通常15）
};
```

### 模式优先级
按检测顺序（从高到低）：
1. FIVE (100000)
2. OPEN_FOUR (50000)
3. FOUR (5000)
4. OPEN_THREE (2000)
5. THREE (200)
6. OPEN_TWO (100)
7. TWO (10)
8. ONE (1)

## 性能考虑

### 时间复杂度
- **旧算法**: O(N² × 4) = O(N²) - 遍历所有棋子×4方向
- **新算法**: O(4N) = O(N) - 扫描4个方向的所有线段
- **改进**: 常数因子更小，实际更快

### 空间复杂度
- 需要存储Line列表: O(4N)
- 临时窗口缓存: O(9)
- 可接受

### 缓存优化
- 置换表缓存整个局面评分
- 增量评估：只重新评估受影响的线段（未来优化）

## 测试策略

### 单元测试覆盖
1. **模式匹配测试**: 每种棋型至少3个测试用例
2. **线段扫描测试**: 验证无重复、无遗漏
3. **评分测试**: 验证无重复计数
4. **威胁检测测试**: 验证双活三、四三识别

### 集成测试
1. 完整棋局回放测试
2. 与旧算法对比测试
3. AI自对弈测试

### 回归测试
- 保留旧算法作为baseline对比
- 确保所有现有测试继续通过

## 迁移计划

### 阶段1: 重构评估器内部实现
- 保持接口不变（`evaluate()`, `evaluatePosition()`）
- 替换内部实现为新算法

### 阶段2: 测试和验证
- 运行完整测试套件
- 性能基准测试
- 修复发现的问题

### 阶段3: 调优
- 根据实际对局调整评分权重
- 优化性能瓶颈

## 风险缓解

### 风险1: 性能下降
- **缓解**: 充分利用置换表缓存
- **备选**: 如果性能不可接受，保留旧算法作为"快速模式"

### 风险2: 评分不平衡
- **缓解**: 通过大量测试对局调优权重
- **工具**: 添加调试模式输出每种棋型的贡献

### 风险3: 引入新bug
- **缓解**: 完整的测试覆盖
- **备选**: 保留旧代码，支持运行时切换

## 未来扩展

1. **增量评估**: 只重新评估受落子影响的线段
2. **学习权重**: 通过自对弈学习最优评分权重
3. **更多棋型**: 支持更细粒度的棋型分类
