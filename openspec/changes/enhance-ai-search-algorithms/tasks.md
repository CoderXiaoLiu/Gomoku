# 实施任务清单

按依赖顺序排列的实施任务。

## 阶段1: 历史启发表实现

- [ ] **任务1.1**: 创建HistoryTable类
  - 创建include/history_table.h声明HistoryTable类
  - 定义二维数组存储权重(15x15)
  - 声明update()、getScore()、clear()、decay()方法
  - **验证**: 编译通过,接口定义正确
  - **文件**: include/history_table.h

- [ ] **任务1.2**: 实现HistoryTable核心方法
  - 实现src/history_table.cpp
  - update(): 权重增加depth²,检测溢出触发衰减
  - getScore(): 返回指定位置权重
  - clear(): 重置所有权重为0
  - decay(): 所有权重除以2
  - **验证**: 单元测试通过
  - **文件**: src/history_table.cpp
  - **依赖**: 任务1.1

- [ ] **任务1.3**: HistoryTable单元测试
  - 创建tests/test_history_table.cpp
  - 测试用例:更新、查询、清空、累积、衰减
  - 至少6个测试用例
  - **验证**: 覆盖率 > 95%
  - **文件**: tests/test_history_table.cpp
  - **依赖**: 任务1.2

## 阶段2: Negamax算法实现

- [ ] **任务2.1**: 在AIPlayer中声明negamax()
  - include/ai_player.h添加negamax()方法声明
  - 参数:Board&, depth, alpha, beta, StoneColor
  - 添加useNegamax_标志(默认true)
  - 添加history_成员(unique_ptr<HistoryTable>)
  - **验证**: 编译通过
  - **文件**: include/ai_player.h

- [ ] **任务2.2**: 实现Negamax搜索逻辑
  - 在src/ai_player.cpp实现negamax()
  - 递归搜索,取反切换视角(-negamax(..., opponent))
  - 集成Alpha-Beta剪枝
  - Beta剪枝时更新历史表
  - 集成置换表查询和存储
  - **验证**: 基本搜索功能正常
  - **文件**: src/ai_player.cpp
  - **依赖**: 任务2.1, 任务1.2

- [ ] **任务2.3**: calculateMove()集成Negamax
  - 修改calculateMove()根据useNegamax_选择算法
  - 默认使用negamax(),可选切换回minimax()
  - 确保迭代加深和多线程逻辑兼容
  - **验证**: AI正常落子,不崩溃
  - **文件**: src/ai_player.cpp
  - **依赖**: 任务2.2

- [ ] **任务2.4**: Negamax单元测试
  - 在tests/test_ai_player.cpp添加Negamax测试
  - 测试用例:基本搜索、视角对称性、Alpha-Beta剪枝、置换表集成
  - 等价性测试:Negamax vs Minimax结果一致
  - 至少5个测试用例
  - **验证**: 所有测试通过
  - **文件**: tests/test_ai_player.cpp
  - **依赖**: 任务2.3

## 阶段3: 移动排序优化

- [ ] **任务3.1**: 重构sortMoves()集成历史启发
  - 修改AIPlayer::sortMoves()
  - 综合评分 = 静态评估 + 历史权重
  - 置换表走法优先级最高
  - **验证**: 排序逻辑正确
  - **文件**: src/ai_player.cpp
  - **依赖**: 任务1.2, 任务2.2

- [ ] **任务3.2**: 移动排序单元测试
  - 测试历史权重影响排序
  - 测试置换表走法优先级
  - 测试综合评分排序
  - 至少3个测试用例
  - **验证**: 排序符合预期
  - **文件**: tests/test_ai_player.cpp
  - **依赖**: 任务3.1

## 阶段4: 性能测试和优化

- [ ] **任务4.1**: 搜索节点数统计
  - 添加搜索节点计数器(调试用)
  - 在negamax()和minimax()中统计节点数
  - 提供getSearchedNodes()接口
  - **验证**: 可统计搜索节点数
  - **文件**: src/ai_player.cpp

- [ ] **任务4.2**: 性能对比测试
  - 准备标准测试集(10个中局棋盘)
  - 对比Minimax(无历史) vs Negamax(有历史)
  - 测试指标:搜索节点数、响应时间
  - **验证**: 节点数减少 > 20%,时间不增加
  - **文件**: tests/test_performance.cpp(新增)
  - **依赖**: 任务4.1, 任务3.1

- [ ] **任务4.3**: 棋力对战测试
  - Negamax AI vs Minimax AI对战100局
  - 统计胜率、平局率
  - **验证**: 胜率 ~50%(算法等价)
  - **文件**: tests/test_ai_vs_ai.cpp
  - **依赖**: 任务2.3

## 阶段5: 配置和文档

- [ ] **任务5.1**: 添加配置选项
  - AIPlayer添加setUseNegamax()方法
  - 添加setEnableHistory()方法(可选禁用历史启发)
  - 默认值:useNegamax_=true, enableHistory_=true
  - **验证**: 可通过配置切换算法
  - **文件**: include/ai_player.h, src/ai_player.cpp
  - **依赖**: 任务2.3

- [ ] **任务5.2**: 更新CMakeLists.txt
  - 添加history_table.cpp到源文件列表
  - 添加test_history_table.cpp到测试目标
  - **验证**: 项目编译通过
  - **文件**: CMakeLists.txt
  - **依赖**: 任务1.2, 任务1.3

- [ ] **任务5.3**: 代码清理和注释
  - 为Negamax和HistoryTable添加详细注释
  - 说明算法原理和优化效果
  - 移除调试代码
  - **验证**: 代码可读性良好
  - **文件**: src/ai_player.cpp, include/history_table.h
  - **依赖**: 任务2.2, 任务1.2

## 阶段6: 回归测试

- [ ] **任务6.1**: 运行所有现有测试
  - 确保Negamax不破坏现有功能
  - 测试置换表和多线程兼容性
  - **验证**: 所有测试通过(100%)
  - **依赖**: 任务5.2

- [ ] **任务6.2**: 端到端测试
  - 完整对局测试(人vs AI,AI vs AI)
  - 测试不同难度级别
  - 测试切换Minimax/Negamax模式
  - **验证**: 游戏流程正常,无崩溃
  - **依赖**: 任务6.1

- [ ] **任务6.3**: 性能验收测试
  - 验证搜索节点数减少 > 20%
  - 验证响应时间 < 5秒
  - 验证代码行数减少 ~30%
  - **验证**: 所有性能指标达标
  - **依赖**: 任务4.2, 任务6.2

---

## 任务统计
- **总任务数**: 18
- **预估工作量**: 10-14小时
- **关键路径**: 任务1.2 → 任务2.2 → 任务3.1 → 任务4.2 → 任务6.3

## 并行任务机会
- 任务1.3(HistoryTable测试)和任务2.1(Negamax声明)可并行
- 任务2.4(Negamax测试)和任务3.1(排序重构)可并行
- 任务4.2(性能测试)和任务4.3(对战测试)可并行
