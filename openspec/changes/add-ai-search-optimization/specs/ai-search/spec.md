# AI搜索引擎规格增量

## ADDED Requirements

### Requirement: Zobrist哈希计算
系统必须(MUST)为每个棋局状态计算唯一的Zobrist哈希值，用于置换表的键值。

#### Scenario: 初始化哈希表
- **WHEN** 系统启动时
- **THEN** 应当生成15×15×3的随机数表（位置×颜色）
- **AND** 每个随机数应当是64位无符号整数

#### Scenario: 增量更新哈希值
- **WHEN** 在棋盘上落子（row=7, col=7, color=BLACK）
- **THEN** 应当通过XOR操作更新哈希值：hash ^= zobristTable[7][7][BLACK]
- **AND** 哈希值更新操作应当在O(1)时间内完成

#### Scenario: 撤销落子时恢复哈希
- **WHEN** 撤销最后一步落子（row=7, col=7, color=BLACK）
- **THEN** 应当通过XOR操作恢复哈希值：hash ^= zobristTable[7][7][BLACK]
- **AND** 恢复后的哈希值应当与落子前的哈希值相同

#### Scenario: 相同棋局生成相同哈希
- **WHEN** 两个不同顺序的落子序列到达相同棋局状态
- **THEN** 生成的哈希值应当相同（转置检测）

### Requirement: 置换表缓存
系统必须(MUST)实现置换表，缓存已搜索过的棋局状态及其评分，避免重复计算。

#### Scenario: 查询置换表命中
- **WHEN** 搜索到某个棋局状态，该状态已在置换表中（哈希匹配，深度足够）
- **THEN** 应当直接返回缓存的评分，而不重新搜索
- **AND** 命中查询应当在O(1)时间内完成

#### Scenario: 查询置换表未命中
- **WHEN** 搜索到某个棋局状态，该状态不在置换表中
- **THEN** 应当返回未命中标志
- **AND** 继续执行正常的Minimax搜索

#### Scenario: 存储搜索结果到置换表
- **WHEN** 完成某个棋局状态的搜索，得到评分和搜索深度
- **THEN** 应当将该状态的哈希值、深度、评分、节点类型存入置换表
- **AND** 如果表已满，应当替换旧条目（始终替换策略）

#### Scenario: 验证哈希碰撞
- **WHEN** 置换表查询时发现索引位置有条目
- **THEN** 应当比较存储的完整哈希值与查询哈希值
- **AND** 仅当完整哈希值匹配时才认为命中
- **AND** 避免因哈希碰撞导致的错误评分

#### Scenario: 深度要求验证
- **WHEN** 置换表中找到匹配的棋局状态
- **THEN** 应当检查缓存条目的搜索深度是否 >= 当前需要的深度
- **AND** 仅当深度足够时才使用缓存评分
- **AND** 深度不足时应当返回未命中

#### Scenario: 配置置换表大小
- **WHEN** 初始化AI玩家时，指定置换表大小（如128MB）
- **THEN** 应当分配相应大小的内存用于置换表
- **AND** 表大小应当是2的幂次方（便于模运算优化）

### Requirement: 多线程并行搜索
系统必须(MUST)支持多线程并行搜索顶层候选移动，提升搜索速度。

#### Scenario: 启用多线程搜索
- **WHEN** AI计算落子时，启用多线程搜索（enableParallel=true）
- **THEN** 应当创建N个线程（N=CPU核心数）
- **AND** 将顶层候选移动分配给各个线程并行搜索

#### Scenario: 线程间分配候选移动
- **WHEN** 有30个候选移动，4个线程
- **THEN** 线程0搜索移动 0, 4, 8, 12, ...
- **AND** 线程1搜索移动 1, 5, 9, 13, ...
- **AND** 线程2搜索移动 2, 6, 10, 14, ...
- **AND** 线程3搜索移动 3, 7, 11, 15, ...
- **AND** 使用轮询（round-robin）策略确保负载均衡

#### Scenario: 收集线程搜索结果
- **WHEN** 所有线程完成各自的搜索任务
- **THEN** 应当收集每个线程找到的最佳移动和评分
- **AND** 从中选择全局最佳移动
- **AND** 等待所有线程完成后再返回结果

#### Scenario: 线程安全的置换表访问
- **WHEN** 多个线程同时访问置换表
- **THEN** 读操作（probe）应当无锁或使用读锁
- **AND** 写操作（store）应当使用细粒度互斥锁（分段锁）
- **AND** 避免数据竞争和死锁

#### Scenario: 配置线程数量
- **WHEN** 初始化AI玩家时，指定线程数量
- **THEN** 应当使用指定的线程数进行并行搜索
- **AND** 如果未指定，应当默认使用 std::thread::hardware_concurrency()

#### Scenario: 单线程模式兼容
- **WHEN** 配置禁用多线程搜索（enableParallel=false）
- **THEN** 应当回退到单线程Minimax搜索
- **AND** 保持与原有算法相同的行为

### Requirement: AI搜索性能优化
系统必须(MUST)通过置换表和多线程搜索显著提升AI搜索性能。

#### Scenario: 搜索深度提升
- **WHEN** AI在5秒时间限制内搜索（高级难度）
- **THEN** 使用置换表和多线程搜索后，平均搜索深度应当从5-6层提升到7-9层

#### Scenario: 搜索速度提升
- **WHEN** AI搜索固定深度7层
- **THEN** 使用多线程搜索（4核）后，完成时间应当从>10秒减少到<5秒
- **AND** 多线程加速比应当在2.5-3.5倍之间

#### Scenario: 置换表命中率
- **WHEN** AI进行完整的一局游戏搜索（约100步）
- **THEN** 置换表查询命中率应当 >= 30%
- **AND** 命中率越高，重复计算越少

#### Scenario: 内存占用可控
- **WHEN** AI使用默认配置（置换表128MB）
- **THEN** 总内存占用应当不超过200MB
- **AND** 内存占用应当是可预测和可配置的

#### Scenario: 保持响应时间要求
- **WHEN** AI在任何难度级别下计算落子
- **THEN** 95%的情况下应当在5秒内完成
- **AND** 不应因为新功能导致超时情况增加

### Requirement: 棋局哈希集成
Board类必须(MUST)集成Zobrist哈希计算，支持AI搜索的置换表功能。

#### Scenario: Board初始化时计算哈希
- **WHEN** 创建新的Board对象
- **THEN** 应当初始化Zobrist哈希值为0（空棋盘）

#### Scenario: 落子时更新Board哈希
- **WHEN** 在Board上执行 placeStone(row, col, color)
- **THEN** 应当更新内部哈希值：hash ^= zobristTable[row][col][color]
- **AND** 落子操作的时间复杂度应当保持为O(1)

#### Scenario: 撤销时恢复Board哈希
- **WHEN** 在Board上执行 undo()
- **THEN** 应当恢复哈希值到撤销前的状态
- **AND** 通过XOR同一个值来恢复（XOR的对合性）

#### Scenario: 获取当前棋局哈希
- **WHEN** AI需要查询或存储棋局到置换表
- **THEN** 应当调用 board.getHash() 获取当前哈希值
- **AND** 该操作应当在O(1)时间内完成

#### Scenario: 克隆Board时复制哈希
- **WHEN** 执行 board.clone() 创建副本
- **THEN** 副本应当包含相同的哈希值
- **AND** 后续对副本的操作不应影响原Board的哈希值

### Requirement: 配置选项和兼容性
系统必须(MUST)提供配置选项控制新功能，并保持向后兼容性。

#### Scenario: 启用/禁用置换表
- **WHEN** 初始化AIPlayer时，设置 enableTT=false
- **THEN** 应当禁用置换表功能
- **AND** AI搜索应当回退到原始Minimax算法
- **AND** 行为应当与未启用置换表时完全相同

#### Scenario: 启用/禁用多线程搜索
- **WHEN** 初始化AIPlayer时，设置 enableParallel=false
- **THEN** 应当禁用多线程搜索
- **AND** AI搜索应当使用单线程Minimax算法

#### Scenario: 保持API兼容性
- **WHEN** 外部代码调用 ai.calculateMove(board)
- **THEN** 接口签名和返回值应当保持不变
- **AND** 新功能应当对调用者透明（内部优化）

#### Scenario: 配置默认值
- **WHEN** 创建AIPlayer而不指定配置
- **THEN** 应当使用默认配置：enableTT=true, enableParallel=true
- **AND** 置换表大小默认为128MB
- **AND** 线程数默认为CPU核心数

#### Scenario: 调试和性能监控
- **WHEN** AI完成一步搜索
- **THEN** 应当提供查询置换表命中率的接口
- **AND** 应当提供查询实际使用的线程数的接口
- **AND** 便于性能分析和调优
