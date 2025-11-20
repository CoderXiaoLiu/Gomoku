# 实施任务清单

## 1. 基础设施 - Zobrist哈希

- [ ] 1.1 创建 `include/zobrist.h` 和 `src/zobrist.cpp`
  - [ ] 1.1.1 定义ZobristHash类
  - [ ] 1.1.2 实现静态随机数表初始化（15×15×3）
  - [ ] 1.1.3 实现get方法获取哈希值 `uint64_t get(int row, int col, StoneColor color)`
  - [ ] 1.1.4 实现单例模式确保全局唯一初始化

- [ ] 1.2 在Board类中集成Zobrist哈希
  - [ ] 1.2.1 在`include/board.h`中添加成员变量 `uint64_t zobristHash_`
  - [ ] 1.2.2 在Board构造函数中初始化哈希为0
  - [ ] 1.2.3 在`placeStone`方法中增量更新哈希：`zobristHash_ ^= ZobristHash::get(...)`
  - [ ] 1.2.4 在`undo`方法中恢复哈希（XOR同一个值）
  - [ ] 1.2.5 添加`getHash() const`方法返回当前哈希值
  - [ ] 1.2.6 在`clone()`方法中复制哈希值
  - [ ] 1.2.7 在`reset()`方法中重置哈希为0

- [ ] 1.3 编写Zobrist哈希的单元测试
  - [ ] 1.3.1 测试哈希初始化（空棋盘哈希为0）
  - [ ] 1.3.2 测试增量更新（落子后哈希改变）
  - [ ] 1.3.3 测试撤销恢复（undo后哈希恢复）
  - [ ] 1.3.4 测试转置检测（不同顺序到达相同状态，哈希相同）
  - [ ] 1.3.5 测试XOR对合性（两次XOR同一值，哈希不变）

## 2. 置换表实现

- [ ] 2.1 创建 `include/transposition_table.h` 和 `src/transposition_table.cpp`
  - [ ] 2.1.1 定义TTEntry结构体（hash, depth, score, flag）
  - [ ] 2.1.2 定义NodeType枚举（EXACT, LOWER_BOUND, UPPER_BOUND）
  - [ ] 2.1.3 定义TranspositionTable类
  - [ ] 2.1.4 实现构造函数，接受表大小参数（默认128MB）
  - [ ] 2.1.5 实现`probe`方法：查询置换表，返回是否命中及评分
  - [ ] 2.1.6 实现`store`方法：存储搜索结果到置换表
  - [ ] 2.1.7 实现哈希碰撞验证（比较完整哈希值）
  - [ ] 2.1.8 实现深度验证（缓存深度 >= 需要深度）
  - [ ] 2.1.9 实现统计功能：命中率、总查询数、命中数

- [ ] 2.2 编写置换表的单元测试
  - [ ] 2.2.1 测试存储和查询（store后probe能命中）
  - [ ] 2.2.2 测试未命中情况（新哈希值probe返回false）
  - [ ] 2.2.3 测试深度验证（深度不足时不命中）
  - [ ] 2.2.4 测试替换策略（表满时新条目替换旧条目）
  - [ ] 2.2.5 测试节点类型（EXACT/LOWER/UPPER）
  - [ ] 2.2.6 测试统计功能（命中率计算正确）

## 3. 集成置换表到AI搜索

- [ ] 3.1 在AIPlayer类中添加置换表支持
  - [ ] 3.1.1 在`include/ai_player.h`中添加成员变量 `std::unique_ptr<TranspositionTable> tt_`
  - [ ] 3.1.2 添加配置变量 `bool enableTT_`（默认true）
  - [ ] 3.1.3 在构造函数中初始化置换表（根据enableTT_决定是否创建）
  - [ ] 3.1.4 添加`setEnableTT(bool enable)`方法
  - [ ] 3.1.5 添加`getTTStats()`方法返回命中率等统计信息

- [ ] 3.2 在minimax方法中集成置换表
  - [ ] 3.2.1 在minimax开始时，获取当前棋局哈希：`uint64_t hash = board.getHash()`
  - [ ] 3.2.2 查询置换表：`if (tt_->probe(hash, depth, score, alpha, beta)) return score;`
  - [ ] 3.2.3 在minimax结束时，存储结果：`tt_->store(hash, depth, score, flag);`
  - [ ] 3.2.4 根据alpha-beta窗口确定节点类型（EXACT/LOWER/UPPER）
  - [ ] 3.2.5 添加enableTT_的条件判断，支持禁用置换表

- [ ] 3.3 编写置换表集成的测试
  - [ ] 3.3.1 测试启用置换表后搜索结果正确性（与不启用时一致）
  - [ ] 3.3.2 测试置换表命中率（真实搜索场景）
  - [ ] 3.3.3 测试禁用置换表后行为（回退到原始算法）
  - [ ] 3.3.4 测试转置情况（不同路径到达相同状态，第二次命中）

## 4. 多线程并行搜索

- [ ] 4.1 在AIPlayer类中添加多线程支持
  - [ ] 4.1.1 添加配置变量 `bool enableParallel_`（默认true）
  - [ ] 4.1.2 添加配置变量 `int numThreads_`（默认 hardware_concurrency()）
  - [ ] 4.1.3 添加`setEnableParallel(bool enable)`方法
  - [ ] 4.1.4 添加`setNumThreads(int n)`方法
  - [ ] 4.1.5 在`#include`中添加 `<thread>`, `<future>`, `<mutex>`

- [ ] 4.2 实现并行搜索方法
  - [ ] 4.2.1 实现`calculateMoveParallel(const Board& board)`方法
  - [ ] 4.2.2 生成候选移动列表
  - [ ] 4.2.3 创建N个std::async任务，每个任务搜索一部分候选
  - [ ] 4.2.4 使用round-robin策略分配候选移动给线程
  - [ ] 4.2.5 每个线程执行独立的minimax搜索，记录最佳移动和评分
  - [ ] 4.2.6 收集所有线程的结果，选择全局最佳移动
  - [ ] 4.2.7 在`calculateMove`中根据enableParallel_选择单线程/多线程

- [ ] 4.3 实现线程安全的置换表访问
  - [ ] 4.3.1 在TranspositionTable中添加分段锁：`std::vector<std::mutex> locks_`
  - [ ] 4.3.2 每256个entry共享一个互斥锁
  - [ ] 4.3.3 在`probe`方法中无锁读取（接受偶尔读到过时数据）
  - [ ] 4.3.4 在`store`方法中使用细粒度锁保护写入
  - [ ] 4.3.5 确保无死锁风险

- [ ] 4.4 编写多线程搜索的测试
  - [ ] 4.4.1 测试多线程搜索结果正确性（与单线程结果一致或更优）
  - [ ] 4.4.2 测试线程数配置（1/2/4线程）
  - [ ] 4.4.3 测试禁用多线程后行为（回退到单线程）
  - [ ] 4.4.4 测试线程安全（多次运行无数据竞争）
  - [ ] 4.4.5 测试性能提升（4线程加速比 > 2.5x）

## 5. 性能优化和调优

- [ ] 5.1 性能基准测试
  - [ ] 5.1.1 创建性能测试文件 `tests/benchmark_ai.cpp`
  - [ ] 5.1.2 实现固定时间测深度测试（5秒内平均深度）
  - [ ] 5.1.3 实现固定深度测速度测试（深度7完成时间）
  - [ ] 5.1.4 实现置换表命中率统计
  - [ ] 5.1.5 实现多线程加速比测试（1/2/4线程对比）

- [ ] 5.2 性能调优
  - [ ] 5.2.1 调整置换表大小，测试最优配置（64MB/128MB/256MB）
  - [ ] 5.2.2 优化分段锁粒度（128/256/512 entries per lock）
  - [ ] 5.2.3 优化候选移动生成和排序
  - [ ] 5.2.4 验证性能指标达标（深度提升2-3层，加速比>2.5x）

- [ ] 5.3 文档和注释
  - [ ] 5.3.1 为新增的类和方法添加Doxygen注释
  - [ ] 5.3.2 更新README.md，说明新功能和性能提升
  - [ ] 5.3.3 更新docs/algorithm.md，补充置换表和多线程搜索说明
  - [ ] 5.3.4 添加配置说明（如何启用/禁用新功能）

## 6. CMake配置和构建

- [ ] 6.1 更新CMakeLists.txt
  - [ ] 6.1.1 添加新的源文件：zobrist.cpp, transposition_table.cpp
  - [ ] 6.1.2 链接C++线程库：`find_package(Threads REQUIRED)`, `target_link_libraries(... Threads::Threads)`
  - [ ] 6.1.3 确保C++17标准（已有，验证）
  - [ ] 6.1.4 添加编译选项（-O3优化，-pthread）

- [ ] 6.2 编译和测试
  - [ ] 6.2.1 清理构建目录：`rm -rf build && mkdir build`
  - [ ] 6.2.2 配置CMake：`cmake .. -G "Visual Studio 16 2019" -A x64`
  - [ ] 6.2.3 编译项目：`cmake --build . --config Release`
  - [ ] 6.2.4 运行所有单元测试：`ctest --build-config Release`
  - [ ] 6.2.5 运行性能基准测试，验证性能提升

## 7. 集成测试和验证

- [ ] 7.1 功能验证
  - [ ] 7.1.1 运行游戏，测试AI响应时间（应仍在5秒内）
  - [ ] 7.1.2 观察搜索深度提升（应从5-6提升到7-9）
  - [ ] 7.1.3 测试不同难度级别（初级/中级/高级）
  - [ ] 7.1.4 测试开启/关闭新功能的行为

- [ ] 7.2 稳定性测试
  - [ ] 7.2.1 进行100局AI vs AI对弈，确保无崩溃
  - [ ] 7.2.2 检查内存泄漏（使用valgrind或类似工具）
  - [ ] 7.2.3 检查线程安全（使用thread sanitizer）
  - [ ] 7.2.4 边界情况测试（空棋盘、满棋盘、极端深度）

- [ ] 7.3 性能验证
  - [ ] 7.3.1 验证搜索深度提升达标（+2-3层）
  - [ ] 7.3.2 验证多线程加速比达标（>2.5x on 4 cores）
  - [ ] 7.3.3 验证置换表命中率达标（>30%）
  - [ ] 7.3.4 验证内存占用在预期范围内（<200MB）

## 8. 清理和提交

- [ ] 8.1 代码审查
  - [ ] 8.1.1 检查代码风格（符合C++17规范）
  - [ ] 8.1.2 检查注释完整性
  - [ ] 8.1.3 移除调试代码和TODO注释
  - [ ] 8.1.4 确保所有测试通过

- [ ] 8.2 文档完善
  - [ ] 8.2.1 更新项目README
  - [ ] 8.2.2 更新算法文档
  - [ ] 8.2.3 编写变更日志（CHANGELOG.md）

- [ ] 8.3 Git提交
  - [ ] 8.3.1 创建feature分支：`git checkout -b feature/ai-search-optimization`
  - [ ] 8.3.2 分阶段提交（每个主要功能一个commit）
  - [ ] 8.3.3 编写清晰的commit message
  - [ ] 8.3.4 推送到远程仓库
