# 技术设计文档：AI搜索优化

## 上下文

当前五子棋AI使用经典的Minimax搜索算法配合Alpha-Beta剪枝，虽然基础算法正确，但在性能上存在优化空间。置换表和多线程并行搜索是博弈树搜索中成熟的优化技术，已在国际象棋、围棋等AI中广泛应用并证明有效。

### 背景
- 现有代码：C++17，单线程Minimax + Alpha-Beta剪枝
- 性能瓶颈：重复计算、单核利用率
- 目标：在相同时间限制内搜索更深，提升AI棋力

### 约束
- 保持现有API兼容性，不影响Game、Board等外部接口
- 内存开销可控（置换表大小可配置）
- 线程安全（多线程访问共享数据结构）

### 利益相关者
- AI决策引擎（AIPlayer）
- 性能测试和基准测试

## 目标 / 非目标

### 目标
- 实现置换表，缓存已搜索的棋局状态，减少重复计算
- 实现多线程根节点并行搜索，提升搜索速度
- 在相同时间限制（5秒）下，搜索深度提升2-3层
- 保持代码可维护性和可测试性

### 非目标
- 不实现更复杂的并行策略（如PVS-split、Lazy SMP），保持简单性
- 不改变评估函数（五元组算法保持不变）
- 不引入外部依赖库（使用C++标准库的线程支持）
- 不实现持久化缓存（置换表仅在单局游戏中有效）

## 决策

### 决策1：置换表实现 - Zobrist哈希 + LRU替换策略

**选择**：使用Zobrist哈希算法生成棋局哈希值，使用固定大小的哈希表存储，采用"始终替换"策略。

**理由**：
- Zobrist哈希是博弈树搜索的标准方法，碰撞概率极低（使用64位哈希）
- 增量更新哈希值（落子/撤销时O(1)更新），性能高效
- 固定大小哈希表实现简单，内存可预测
- "始终替换"策略在五子棋搜索中效果良好（深度优先搜索特性）

**替代方案考虑**：
- 两级替换策略（deep/shallow）：增加复杂度，收益有限
- 动态调整表大小：实现复杂，内存管理困难
- 使用std::unordered_map：性能不如定制哈希表，内存开销大

**实现要点**：
```cpp
// Zobrist哈希初始化（静态随机数表）
class ZobristHash {
    static uint64_t table[BOARD_SIZE][BOARD_SIZE][3]; // [row][col][color]
    uint64_t hash_;
public:
    void init(); // 随机初始化
    void update(int row, int col, StoneColor color); // 增量更新
    uint64_t get() const { return hash_; }
};

// 置换表条目
struct TTEntry {
    uint64_t hash;     // 完整哈希值（验证碰撞）
    int depth;         // 搜索深度
    int score;         // 评分
    enum { EXACT, LOWER, UPPER } flag; // 节点类型
};

// 置换表
class TranspositionTable {
    std::vector<TTEntry> table_;
    size_t size_; // 默认 2^20 entries (约128MB)
public:
    bool probe(uint64_t hash, int depth, int& score, int alpha, int beta);
    void store(uint64_t hash, int depth, int score, int flag);
};
```

### 决策2：多线程策略 - 根节点并行（Root Parallelization）

**选择**：在顶层候选移动中分配多个线程并行搜索，每个线程独立搜索一个或多个候选位置。

**理由**：
- 实现简单，无需复杂的线程同步和工作窃取
- 扩展性好，线程数可配置（默认使用std::thread::hardware_concurrency()）
- 适合五子棋的分支因子（候选移动通常20-60个）
- 与置换表结合良好（共享置换表，读多写少）

**替代方案考虑**：
- PVS-split（主变分分割）：实现复杂，需要复杂的同步机制
- Lazy SMP：多个线程搜索整棵树，需要处理重复工作
- YBWC（Young Brothers Wait Concept）：复杂度高，收益不明显

**实现要点**：
```cpp
Move AIPlayer::calculateMoveParallel(const Board& board) {
    std::vector<Position> moves = generateMoves(board);
    int numThreads = std::thread::hardware_concurrency();

    std::vector<std::future<SearchResult>> futures;
    std::mutex ttMutex; // 保护置换表写入

    // 为每个线程分配候选移动
    for (int i = 0; i < numThreads && i < moves.size(); ++i) {
        futures.push_back(std::async(std::launch::async, [&, i]() {
            // 每个线程搜索一部分候选移动
            SearchResult best;
            for (size_t j = i; j < moves.size(); j += numThreads) {
                Board copy = board.clone();
                copy.placeStone(moves[j], color_);
                int score = minimax(copy, depth, alpha, beta, false, ttMutex);
                if (score > best.score) {
                    best = {moves[j], score};
                }
            }
            return best;
        }));
    }

    // 收集结果
    SearchResult bestMove = collectResults(futures);
    return bestMove;
}
```

### 决策3：Board哈希集成 - 增量更新

**选择**：在Board类中维护Zobrist哈希值，在placeStone和undo操作中增量更新。

**理由**：
- 增量更新O(1)，比重新计算整个棋盘O(n²)高效
- 封装在Board内部，对外部透明
- 与现有undo机制配合良好

**实现要点**：
```cpp
class Board {
    uint64_t zobristHash_;

public:
    bool placeStone(int row, int col, StoneColor color) {
        // 原有逻辑 ...
        zobristHash_ ^= ZobristHash::get(row, col, color); // XOR更新
    }

    bool undo() {
        Move last = moveHistory_.back();
        zobristHash_ ^= ZobristHash::get(last.pos.row, last.pos.col, last.color);
        // 原有撤销逻辑 ...
    }

    uint64_t getHash() const { return zobristHash_; }
};
```

### 决策4：线程安全 - 读写分离 + 细粒度锁

**选择**：置换表读操作无锁，写操作使用细粒度互斥锁（每个bucket一个锁或分段锁）。

**理由**：
- 读操作远多于写操作（搜索中查询频繁，存储较少）
- 细粒度锁减少锁竞争，提高并发性能
- 读取过时数据的影响很小（启发式搜索，不影响正确性）

**实现要点**：
```cpp
class TranspositionTable {
    std::vector<TTEntry> table_;
    std::vector<std::mutex> locks_; // 每256个entry一个锁

public:
    bool probe(uint64_t hash, int depth, int& score) {
        size_t index = hash % table_.size();
        // 读取无锁（可能读到过时数据，但影响很小）
        if (table_[index].hash == hash && table_[index].depth >= depth) {
            score = table_[index].score;
            return true;
        }
        return false;
    }

    void store(uint64_t hash, int depth, int score) {
        size_t index = hash % table_.size();
        size_t lockIndex = index / 256;
        std::lock_guard<std::mutex> lock(locks_[lockIndex]);
        table_[index] = {hash, depth, score};
    }
};
```

## 风险 / 权衡

### 风险1：内存开销
- **风险**：置换表占用大量内存（默认128MB）
- **缓解**：
  - 提供可配置的表大小（支持64MB/128MB/256MB）
  - 在移动设备或低内存环境可禁用置换表
  - 文档说明内存需求

### 风险2：线程竞争
- **风险**：多线程访问置换表可能产生竞争，影响性能
- **缓解**：
  - 使用分段锁减少竞争
  - 读操作无锁设计
  - 性能测试验证加速比（目标：4线程加速3倍）

### 风险3：哈希碰撞
- **风险**：不同棋局可能产生相同哈希值，导致错误评分
- **缓解**：
  - 使用64位哈希，碰撞概率约2^-64（极低）
  - 在置换表中存储完整哈希值，验证命中
  - 如果出现碰撞，最坏情况是次优移动，不影响正确性

### 风险4：代码复杂度
- **风险**：多线程和哈希表增加代码复杂度和调试难度
- **缓解**：
  - 模块化设计，置换表独立于搜索逻辑
  - 提供开关可禁用新功能（回退到原始算法）
  - 充分的单元测试和集成测试

## 权衡

| 维度 | 优势 | 劣势 | 决策 |
|------|------|------|------|
| 置换表大小 | 更大=更高命中率 | 更大=更多内存 | 默认128MB，可配置 |
| 线程数 | 更多=更快搜索 | 更多=更多竞争 | 默认=核心数，可配置 |
| 锁粒度 | 细粒度=高并发 | 细粒度=复杂度 | 分段锁（256 entries/锁） |
| 哈希位数 | 64位=低碰撞 | 128位=更安全 | 64位（碰撞概率已极低） |

## 迁移计划

### 阶段1：基础设施（无破坏性）
1. 添加Zobrist哈希类（types.h或新文件zobrist.h）
2. 在Board中集成哈希计算（可选开关）
3. 实现TranspositionTable类（独立模块）
4. 添加单元测试验证哈希和表功能

### 阶段2：集成搜索（渐进式）
1. 在AIPlayer中添加置换表成员变量
2. 在minimax函数中集成TT查询（probe before search）
3. 在minimax函数中集成TT存储（store after search）
4. 添加配置选项enableTT_（默认true）
5. 性能测试验证加速效果

### 阶段3：多线程搜索（可选）
1. 实现calculateMoveParallel方法
2. 根据配置选择单线程/多线程（enableParallel_）
3. 添加线程数配置（numThreads_）
4. 集成测试验证正确性和性能

### 回滚计划
- 如果性能未达预期：通过配置关闭新功能（enableTT=false, enableParallel=false）
- 如果出现严重bug：回退提交，恢复原始算法
- 兼容性保证：所有新功能都是可选的，不影响现有接口

## 性能基准

### 测试场景
1. **深度测试**：固定时间5秒，测量平均搜索深度
2. **速度测试**：固定深度7层，测量完成时间
3. **棋力测试**：AI vs AI对弈1000局，统计胜率

### 预期指标
| 指标 | 当前（单线程无TT） | 目标（多线程+TT） |
|------|-------------------|------------------|
| 5秒内搜索深度 | 5-6层 | 7-9层 |
| 深度7完成时间 | >10秒 | <5秒 |
| TT命中率 | N/A | >30% |
| 多线程加速比 | 1x | 2.5-3.5x (4核) |

## 开放问题

1. **置换表大小如何动态调整？**
   - 初步决策：固定大小，提供配置选项（64MB/128MB/256MB）
   - 未来可考虑：根据系统内存自动选择

2. **是否需要Opening Book（开局库）？**
   - 当前：不实现，保持搜索算法的通用性
   - 未来可能：单独提案添加开局库

3. **是否支持UCI协议？**
   - 当前：不需要，本项目是独立游戏
   - 未来可能：如果要对接第三方引擎，再考虑

4. **多线程搜索的负载均衡？**
   - 初步决策：简单轮询分配（round-robin）
   - 未来优化：动态工作窃取（work-stealing）
