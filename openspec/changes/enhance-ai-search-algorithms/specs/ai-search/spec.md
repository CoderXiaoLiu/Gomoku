## ADDED Requirements

### Requirement: 历史启发表

系统必须(MUST)实现历史启发表,记录搜索过程中导致剪枝的走法,优化移动排序。

#### Scenario: 更新历史权重

**Given** 历史表已初始化为0
**When** 位置(7,7)在深度4导致Beta剪枝
**Then** 调用update(Position(7,7), 4)
**And** 该位置权重增加depth²=16

**测试用例**:
```cpp
HistoryTable history;
history.update(Position(7, 7), 4);
EXPECT_EQ(history.getScore(Position(7, 7)), 16);
```

#### Scenario: 权重累积

**Given** 位置(7,7)权重为16
**When** 该位置再次在深度3导致剪枝
**Then** 权重增加9,总权重变为25

**测试用例**:
```cpp
history.update(Position(7, 7), 4);  // +16
history.update(Position(7, 7), 3);  // +9
EXPECT_EQ(history.getScore(Position(7, 7)), 25);
```

#### Scenario: 清空历史表

**Given** 历史表有多个非零权重
**When** 调用clear()
**Then** 所有位置权重重置为0

**测试用例**:
```cpp
history.update(Position(7, 7), 5);
history.update(Position(8, 8), 3);
history.clear();
EXPECT_EQ(history.getScore(Position(7, 7)), 0);
EXPECT_EQ(history.getScore(Position(8, 8)), 0);
```

#### Scenario: 权重衰减防溢出

**Given** 某位置权重累积到12000(> 阈值10000)
**When** 下次更新时检测到溢出
**Then** 所有权重除以2,防止溢出

**测试用例**:
```cpp
history.setScore(Position(7, 7), 12000);
history.update(Position(7, 7), 1);  // 触发衰减
EXPECT_EQ(history.getScore(Position(7, 7)), 6000);  // 12000/2
```

---

### Requirement: 负极大值算法

系统必须(MUST)实现Negamax搜索算法,统一MAX和MIN玩家逻辑,简化代码。

#### Scenario: Negamax基本搜索

**Given** 棋盘局面和搜索深度3
**When** 调用negamax(board, 3, -INF, INF, BLACK)
**Then** 返回从BLACK视角的最优评分
**And** 搜索结果与minimax()等价

**测试用例**:
```cpp
Board board;
board.place(Position(7, 7), StoneColor::BLACK);
int negamaxScore = aiPlayer.negamax(board, 3, -INF, INF, BLACK);
int minimaxScore = aiPlayer.minimax(board, 3, -INF, INF, true);
EXPECT_EQ(negamaxScore, minimaxScore);
```

#### Scenario: 视角切换的对称性

**Given** 相同棋盘局面
**When** 分别从BLACK和WHITE视角调用negamax
**Then** 两者评分互为相反数(零和博弈)

**测试用例**:
```cpp
Board board = setupMidGameBoard();
int blackScore = aiPlayer.negamax(board, 4, -INF, INF, BLACK);
int whiteScore = aiPlayer.negamax(board, 4, -INF, INF, WHITE);
EXPECT_EQ(blackScore, -whiteScore);
```

#### Scenario: Alpha-Beta剪枝生效

**Given** 搜索深度5的棋局
**When** 使用Negamax搜索
**Then** 搜索节点数 < 不剪枝时的节点数
**And** 剪枝不影响最终结果

**测试用例**:
```cpp
int nodesWithPruning = aiPlayer.negamax(board, 5, -INF, INF, BLACK);
int nodesWithoutPruning = aiPlayer.negamaxNoPruning(board, 5, BLACK);
EXPECT_LT(getSearchedNodes(), totalPossibleNodes);
EXPECT_EQ(nodesWithPruning, nodesWithoutPruning);  // 结果相同
```

#### Scenario: 集成置换表

**Given** Negamax搜索中启用置换表
**When** 搜索到已缓存的局面
**Then** 直接返回缓存评分,不重复搜索
**And** 命中率 > 30%

**测试用例**:
```cpp
aiPlayer.setEnableTT(true);
aiPlayer.negamax(board, 6, -INF, INF, BLACK);
double hitRate;
uint64_t probes, hits;
aiPlayer.getTTStats(hitRate, probes, hits);
EXPECT_GT(hitRate, 0.3);
```

---

### Requirement: 增强移动排序

系统必须(MUST)在移动排序中集成历史启发,优先搜索历史上表现好的走法。

#### Scenario: 历史权重影响排序

**Given** 位置(7,7)历史权重1000,位置(8,8)历史权重100
**When** 调用sortMoves()排序候选走法
**Then** (7,7)排在(8,8)前面(假设静态评估相同)

**测试用例**:
```cpp
history.update(Position(7, 7), 10);  // 权重100
history.update(Position(8, 8), 3);   // 权重9
std::vector<Position> moves = {Position(8, 8), Position(7, 7)};
aiPlayer.sortMoves(board, moves, BLACK);
EXPECT_EQ(moves[0], Position(7, 7));  // 权重高的排前面
```

#### Scenario: 置换表走法优先级最高

**Given** 置换表记录最佳走法为(6,6)
**When** 排序候选走法列表
**Then** (6,6)必须排在首位,无论历史权重如何

**测试用例**:
```cpp
tt_->store(board.getHash(), 5, 1000, Position(6, 6));
std::vector<Position> moves = generateMoves(board);
aiPlayer.sortMoves(board, moves, BLACK);
EXPECT_EQ(moves[0], Position(6, 6));
```

#### Scenario: 综合评分排序

**Given** 候选走法A静态评估5000,历史权重200
**And** 候选走法B静态评估4500,历史权重800
**When** 计算综合评分(静态+历史)
**Then** A总分5200, B总分5300, B排在A前面

**测试用例**:
```cpp
// A: 高静态评估,低历史
evaluator.mock_setScore(posA, 5000);
history.setScore(posA, 200);
// B: 中静态评估,高历史
evaluator.mock_setScore(posB, 4500);
history.setScore(posB, 800);

std::vector<Position> moves = {posA, posB};
aiPlayer.sortMoves(board, moves, BLACK);
EXPECT_EQ(moves[0], posB);  // 综合评分更高
```

---

### Requirement: 性能优化指标

系统必须(MUST)通过历史启发和Negamax提升搜索效率,减少搜索节点数。

#### Scenario: 搜索节点数减少

**Given** 中局棋盘(30子),搜索深度6
**When** 使用Negamax+历史启发搜索
**Then** 搜索节点数比原Minimax(无历史)减少 > 20%

**测试用例**:
```cpp
Board midGame = loadMidGameBoard();
int nodesOld = countNodes_Minimax(midGame, 6);
int nodesNew = countNodes_Negamax_WithHistory(midGame, 6);
double reduction = (nodesOld - nodesNew) / (double)nodesOld;
EXPECT_GT(reduction, 0.20);  // 减少 > 20%
```

#### Scenario: 响应时间不降低

**Given** 高级难度AI,搜索深度6
**When** 使用Negamax+历史启发
**Then** 单步思考时间 < 5秒(与原算法相同或更快)

**测试用例**:
```cpp
AIPlayer ai(Difficulty::ADVANCED, StoneColor::WHITE);
auto start = highResolutionClock::now();
ai.calculateMove(board);
auto elapsed = duration(highResolutionClock::now() - start).count();
EXPECT_LT(elapsed, 5.0);
```

#### Scenario: 代码行数减少

**Given** 原Minimax实现约60行
**When** 重构为Negamax
**Then** 代码行数减少到约30行(减少~50%)

---

### Requirement: 向后兼容性

系统必须(MUST)保留Minimax接口,默认使用Negamax,确保不破坏现有代码。

#### Scenario: 默认使用Negamax

**Given** AIPlayer实例未显式配置搜索算法
**When** 调用calculateMove()
**Then** 内部使用negamax()搜索

#### Scenario: 可切换到Minimax(对比测试)

**Given** 设置useNegamax = false
**When** 调用calculateMove()
**Then** 内部使用旧的minimax()搜索
**And** 结果与Negamax一致

**测试用例**:
```cpp
AIPlayer ai(Difficulty::ADVANCED, StoneColor::WHITE);
ai.setUseNegamax(false);  // 使用旧算法
Move moveOld = ai.calculateMove(board);

ai.setUseNegamax(true);   // 使用新算法
board.reset();
Move moveNew = ai.calculateMove(board);

EXPECT_EQ(moveOld, moveNew);  // 结果应一致
```

---

## MODIFIED Requirements

### Requirement: 移动排序策略(修改)

系统必须(MUST)对候选移动按综合评分排序(静态评估分数 + 历史启发权重),取代原有的纯静态评估排序。

**原需求**:
- 系统必须对候选移动按静态评估分数排序

**修改后**:
- 综合评分 = 静态评估分数 + 历史启发权重
- 历史启发记录导致剪枝的走法,提升移动排序质量

#### Scenario: 综合排序优于纯静态排序

**Given** 使用综合排序(静态+历史)
**When** 在标准测试集(100个局面)上测试剪枝效率
**Then** 平均剪枝率比纯静态排序提升 > 15%
