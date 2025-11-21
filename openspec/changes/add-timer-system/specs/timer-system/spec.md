## ADDED Requirements

### Requirement: 计时器核心功能

系统必须(MUST)提供计时器组件,支持读秒制倒计时、暂停、重置等基本操作。

#### Scenario: 启动倒计时

**Given** 计时器已创建且配置为30秒时限
**When** 调用start()启动计时器
**Then** 计时器开始从30秒倒计时
**And** 剩余时间逐秒递减

**测试用例**:
```cpp
Timer timer(30);  // 30秒时限
timer.start();
sleep(1);
EXPECT_EQ(timer.getRemainingTime(), 29);
```

#### Scenario: 暂停和恢复计时

**Given** 计时器正在运行(剩余20秒)
**When** 调用pause()暂停计时器
**Then** 计时器停止倒计时,剩余时间冻结在20秒
**When** 调用resume()恢复计时
**Then** 计时器从20秒继续倒计时

**测试用例**:
```cpp
timer.start();
sleep(5);  // 剩余25秒
timer.pause();
sleep(3);
EXPECT_EQ(timer.getRemainingTime(), 25);  // 暂停期间不减少
timer.resume();
sleep(2);
EXPECT_EQ(timer.getRemainingTime(), 23);  // 恢复后继续倒计时
```

#### Scenario: 重置计时器

**Given** 计时器正在运行(剩余15秒)
**When** 调用reset()重置计时器
**Then** 剩余时间恢复为初始值30秒
**And** 计时器停止运行

**测试用例**:
```cpp
timer.start();
sleep(10);
timer.reset();
EXPECT_EQ(timer.getRemainingTime(), 30);
EXPECT_FALSE(timer.isRunning());
```

#### Scenario: 检测超时

**Given** 计时器配置为5秒时限且正在运行
**When** 经过5秒后
**Then** isTimeout()返回true
**And** getRemainingTime()返回0

**测试用例**:
```cpp
Timer timer(5);
timer.start();
sleep(6);
EXPECT_TRUE(timer.isTimeout());
EXPECT_EQ(timer.getRemainingTime(), 0);
```

---

### Requirement: 双方计时器管理

系统必须(MUST)在Game类中管理玩家和AI的独立计时器,自动切换当前计时器。

#### Scenario: 回合切换时自动切换计时器

**Given** 游戏进行中,当前是玩家回合(玩家计时器运行)
**When** 玩家落子后切换到AI回合
**Then** 玩家计时器暂停
**And** AI计时器启动

**测试用例**:
```cpp
game.startNewGame(config);  // 玩家BLACK先手
// 玩家计时器应运行
EXPECT_TRUE(game.getPlayerTimer().isRunning());
EXPECT_FALSE(game.getAITimer().isRunning());

game.playerMove(7, 7);  // 玩家落子
// 切换到AI回合
EXPECT_FALSE(game.getPlayerTimer().isRunning());
EXPECT_TRUE(game.getAITimer().isRunning());
```

#### Scenario: 超时自动判负

**Given** 玩家回合,玩家计时器剩余1秒
**When** 1秒后玩家仍未落子
**Then** 游戏状态变为TIMEOUT_BLACK(玩家超时判负)
**And** 游戏结束

**测试用例**:
```cpp
GameConfig config;
config.enableTimer = true;
config.timePerMove = 2;  // 2秒时限
game.startNewGame(config);

sleep(3);  // 超过2秒未落子
game.checkTimeout();  // 检查超时
EXPECT_EQ(game.getStatus(), GameStatus::TIMEOUT_BLACK);
```

#### Scenario: AI超时保护机制

**Given** AI回合,AI计时器剩余1秒
**When** AI思考时间达到时限
**Then** AI立即停止搜索,返回当前最佳走法
**And** AI不会因超时导致判负

**测试用例**:
```cpp
GameConfig config;
config.aiDifficulty = Difficulty::ADVANCED;
config.timePerMove = 3;  // 3秒时限
game.startNewGame(config);

auto start = now();
Move aiMove = game.getAIMove();
auto elapsed = now() - start;

EXPECT_LE(elapsed, 3.5);  // AI必须在时限内返回
EXPECT_NE(game.getStatus(), GameStatus::TIMEOUT_WHITE);
```

---

### Requirement: 计时器配置

系统必须(MUST)支持通过GameConfig配置计时器功能。

#### Scenario: 禁用计时器(默认)

**Given** GameConfig未启用计时器(enableTimer = false)
**When** 开始新游戏
**Then** 计时器不创建,游戏无时间限制
**And** 玩家可无限思考

**测试用例**:
```cpp
GameConfig config = GameConfig::defaultConfig();
EXPECT_FALSE(config.enableTimer);  // 默认禁用

game.startNewGame(config);
// 计时器为空指针
EXPECT_FALSE(game.hasTimerEnabled());
```

#### Scenario: 启用计时器并配置时限

**Given** GameConfig设置enableTimer=true, timePerMove=30
**When** 开始新游戏
**Then** 创建玩家和AI计时器,时限均为30秒
**And** 玩家计时器启动(BLACK先手)

**测试用例**:
```cpp
GameConfig config;
config.enableTimer = true;
config.timePerMove = 30;
game.startNewGame(config);

EXPECT_TRUE(game.hasTimerEnabled());
EXPECT_EQ(game.getPlayerTimer().getTimeLimit(), 30);
EXPECT_EQ(game.getAITimer().getTimeLimit(), 30);
```

#### Scenario: 配置非法时限(< 5秒)

**Given** GameConfig设置timePerMove=2(< 最小值5秒)
**When** 开始新游戏
**Then** 自动调整为最小时限5秒
**Or** 抛出配置异常

**测试用例**:
```cpp
GameConfig config;
config.enableTimer = true;
config.timePerMove = 2;  // 非法值

// 方案1: 自动调整
game.startNewGame(config);
EXPECT_GE(game.getPlayerTimer().getTimeLimit(), 5);

// 方案2: 抛出异常
EXPECT_THROW(game.startNewGame(config), std::invalid_argument);
```

---

### Requirement: 计时器UI显示

系统必须(MUST)在图形界面显示双方剩余时间,并在时间不足时预警。

#### Scenario: 显示双方剩余时间

**Given** 游戏进行中,启用计时器
**When** 渲染界面
**Then** 状态栏显示玩家剩余时间(如"玩家时间: 25s")
**And** 显示AI剩余时间(如"AI时间: 30s")
**And** 当前回合方的计时器高亮显示

**UI布局**:
```
┌─────────────────────────────────┐
│ 玩家时间: 25s  [当前回合高亮]    │
│ AI时间: 30s                      │
│ 状态: 玩家回合                   │
└─────────────────────────────────┘
```

#### Scenario: 时间不足红色预警

**Given** 玩家剩余时间 < 10秒
**When** 渲染界面
**Then** 玩家计时器显示为红色
**And** 可选:添加闪烁效果提醒

**测试用例**:
```cpp
// 模拟玩家剩余8秒
playerTimer.setRemainingTime(8);
ui.render(board, status, currentPlayer);

// 验证渲染时使用红色
EXPECT_EQ(ui.getTimerColor(StoneColor::BLACK), RED);
```

#### Scenario: 超时后显示判负信息

**Given** 玩家超时,游戏状态为TIMEOUT_BLACK
**When** 渲染界面
**Then** 显示"玩家超时!AI获胜"消息
**And** 计时器显示为0s

---

### Requirement: 性能要求

系统必须(MUST)确保计时器精度和性能不影响游戏流畅性。

#### Scenario: 计时器精度

**Given** 计时器配置为30秒
**When** 实际运行30秒
**Then** 计时器剩余时间误差 < 0.5秒

**测试用例**:
```cpp
Timer timer(30);
auto start = highResolutionClock::now();
timer.start();
while (!timer.isTimeout()) {
    sleep(0.1);
}
auto elapsed = highResolutionClock::now() - start;
EXPECT_NEAR(elapsed.seconds(), 30.0, 0.5);
```

#### Scenario: 计时器不阻塞主线程

**Given** 计时器在后台运行
**When** 主线程渲染UI或处理输入
**Then** 计时器更新不阻塞主线程
**And** UI渲染帧率保持 > 30 FPS

---

### Requirement: 接口兼容性

系统必须(MUST)保持现有Game和UI接口的向后兼容性。

#### Scenario: 未启用计时器时,现有代码无变化

**Given** 旧代码未设置enableTimer
**When** 运行现有游戏流程
**Then** 游戏正常运行,无计时器逻辑
**And** 不抛出异常或错误

**测试用例**:
```cpp
// 旧代码
GameConfig config = GameConfig::defaultConfig();
game.startNewGame(config);
game.playerMove(7, 7);
// 应正常运行,不受计时器影响
EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);
```
