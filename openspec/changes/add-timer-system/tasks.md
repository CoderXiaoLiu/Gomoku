# 实施任务清单

按依赖顺序排列的实施任务。

## 阶段1: 核心组件实现

- [ ] **任务1.1**: 扩展types.h类型定义
  - 在GameConfig中添加enableTimer和timePerMove字段
  - 在GameStatus枚举中添加TIMEOUT_BLACK和TIMEOUT_WHITE
  - 添加计时器相关常量(MIN_TIME_PER_MOVE = 5)
  - **验证**: 编译通过,类型定义正确
  - **文件**: include/types.h

- [ ] **任务1.2**: 实现Timer类
  - 创建include/timer.h声明Timer类
  - 实现src/timer.cpp:构造函数、start()、pause()、resume()、reset()
  - 实现getRemainingTime()和isTimeout()方法
  - 使用std::chrono::steady_clock实现高精度计时
  - **验证**: Timer单元测试通过
  - **文件**: include/timer.h, src/timer.cpp
  - **依赖**: 任务1.1

- [ ] **任务1.3**: 编写Timer单元测试
  - 创建tests/test_timer.cpp
  - 测试用例:启动倒计时、暂停恢复、重置、超时检测、时间精度
  - 至少8个测试用例覆盖所有场景
  - **验证**: 所有测试通过,覆盖率 > 90%
  - **文件**: tests/test_timer.cpp
  - **依赖**: 任务1.2

## 阶段2: 游戏逻辑集成

- [ ] **任务2.1**: Game类集成计时器
  - 在Game类添加playerTimer_和aiTimer_成员(unique_ptr<Timer>)
  - 实现getCurrentTimer()、switchTimer()、checkTimeout()方法
  - startNewGame()中根据config.enableTimer创建计时器
  - playerMove()和getAIMove()中调用switchTimer()
  - **验证**: 回合切换时计时器正确切换
  - **文件**: include/game.h, src/game.cpp
  - **依赖**: 任务1.2

- [ ] **任务2.2**: 超时检测和判负逻辑
  - 实现Game::checkTimeout()方法
  - 超时时设置GameStatus为TIMEOUT_BLACK或TIMEOUT_WHITE
  - 调用statusCallback_通知UI
  - endGame()时停止所有计时器
  - **验证**: 超时后游戏正确结束
  - **文件**: src/game.cpp
  - **依赖**: 任务2.1

- [ ] **任务2.3**: AI时间控制
  - AIPlayer::calculateMove()中获取时间限制
  - 在迭代加深循环中检查isTimeOut(timeLimit * 0.9)
  - 超时时立即返回当前最佳走法
  - **验证**: AI在时限前返回,不触发超时判负
  - **文件**: src/ai_player.cpp
  - **依赖**: 任务2.1

- [ ] **任务2.4**: Game集成测试
  - 在tests/test_game.cpp添加计时器测试
  - 测试:计时器切换、超时判负、AI时间控制
  - 至少5个集成测试用例
  - **验证**: 所有集成测试通过
  - **文件**: tests/test_game.cpp
  - **依赖**: 任务2.3

## 阶段3: UI显示

- [ ] **任务3.1**: GraphicsUI计时器显示
  - 在GraphicsUI添加drawTimer()方法
  - render()中调用drawTimer()显示双方剩余时间
  - 实现当前回合高亮显示
  - 实现红色预警(< 10秒)
  - **验证**: 计时器在UI正确显示,颜色正确
  - **文件**: src/ui_graphics.cpp
  - **依赖**: 任务2.1

- [ ] **任务3.2**: UI布局调整
  - 调整状态栏布局,为计时器预留显示区域
  - 优化文本对齐和间距
  - 测试不同窗口大小下的显示效果
  - **验证**: 计时器显示清晰,不遮挡其他UI元素
  - **文件**: src/ui_graphics.cpp
  - **依赖**: 任务3.1

- [ ] **任务3.3**: 超时UI反馈
  - 超时时显示"玩家超时!AI获胜"或"AI超时!玩家获胜"
  - 集成showWinner()方法显示超时判负结果
  - **验证**: 超时后UI显示正确判负信息
  - **文件**: src/ui_graphics.cpp
  - **依赖**: 任务3.1, 任务2.2

## 阶段4: 配置和文档

- [ ] **任务4.1**: 游戏配置界面
  - showGameConfig()中添加计时器选项(启用/禁用、时限设置)
  - UI按钮或输入框供用户配置
  - 验证配置合法性(时限 >= 5秒)
  - **验证**: 用户可通过UI配置计时器
  - **文件**: src/ui_graphics.cpp
  - **依赖**: 任务3.2

- [ ] **任务4.2**: 默认配置调整
  - GameConfig::defaultConfig()保持enableTimer=false(向后兼容)
  - 添加快棋配置预设(30秒/步)
  - 文档说明配置参数
  - **验证**: 默认配置不启用计时器,现有代码无影响
  - **文件**: include/types.h, README.md
  - **依赖**: 任务4.1

- [ ] **任务4.3**: 更新CMakeLists.txt
  - 添加timer.cpp到源文件列表
  - 添加test_timer.cpp到测试目标
  - 确保链接std::chrono(C++11标准,通常无需显式链接)
  - **验证**: 项目编译通过,测试可执行
  - **文件**: CMakeLists.txt
  - **依赖**: 任务1.2, 任务1.3

## 阶段5: 测试和验收

- [ ] **任务5.1**: 端到端测试
  - 启动游戏,启用计时器(30秒)
  - 手动测试:正常对局、超时判负、AI时间控制
  - 测试边界情况:最小时限(5秒)、快速连续落子
  - **验证**: 所有功能正常,无崩溃或异常
  - **依赖**: 任务4.2

- [ ] **任务5.2**: 性能测试
  - 测试计时器精度:30秒倒计时误差 < 0.5秒
  - 测试UI帧率:启用计时器后帧率无明显下降
  - 测试AI响应:AI在时限前返回,缓冲时间充足
  - **验证**: 性能指标满足设计要求
  - **依赖**: 任务5.1

- [ ] **任务5.3**: 代码审查和清理
  - 检查代码风格一致性
  - 添加必要的注释和文档字符串
  - 移除调试代码和TODO注释
  - **验证**: 代码通过Lint检查,注释完整
  - **依赖**: 任务5.2

---

## 任务统计
- **总任务数**: 17
- **预估工作量**: 8-12小时
- **关键路径**: 任务1.2 → 任务2.1 → 任务3.1 → 任务5.1

## 并行任务机会
- 任务1.3(Timer测试)和任务2.1(Game集成)可并行
- 任务3.1(UI显示)和任务2.4(集成测试)可并行
