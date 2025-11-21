# 设计文档:计时器系统

## 技术决策

### 1. 计时器实现方式

**选择: 基于std::chrono的独立Timer类**

**备选方案**:
- A. 集成在Game类中(紧耦合)
- B. 使用操作系统定时器API(平台依赖)
- C. **std::chrono + 独立Timer类(选中)**

**理由**:
- **跨平台**: std::chrono是C++11标准,跨平台兼容
- **高精度**: steady_clock提供单调时钟,不受系统时间调整影响
- **可测试**: 独立类易于单元测试
- **可复用**: Timer类可在其他模块复用

---

### 2. 计时器更新机制

**选择: 主动查询模式(Polling)**

**备选方案**:
- A. **主动查询:UI循环中定期检查剩余时间(选中)**
- B. 回调通知:计时器超时时触发回调
- C. 独立线程:计时器在单独线程中运行

**理由**:
- **简单**: 与现有UI循环集成,无需额外线程
- **可控**: 避免线程同步问题
- **性能**: 查询操作轻量,不影响帧率

**实现**:
```cpp
// 在GraphicsUI::render()中
void GraphicsUI::render(...) {
    // 更新计时器显示
    if (game.hasTimerEnabled()) {
        drawTimer(game.getPlayerTimer(), game.getAITimer());

        // 检查超时
        if (game.isPlayerTurn() && game.getPlayerTimer().isTimeout()) {
            game.handleTimeout(StoneColor::BLACK);
        }
    }
}
```

---

### 3. AI时间控制策略

**选择: 软时限 + 紧急停止**

**实现**:
```cpp
Move AIPlayer::calculateMove(const Board& board) {
    startTime_ = steady_clock::now();
    int timeLimit = getTimeLimit();  // 从Game获取

    // 迭代加深搜索,随时可中断
    Move bestMove;
    for (int depth = 1; depth <= maxDepth; ++depth) {
        if (isTimeOut(timeLimit * 0.9)) break;  // 留10%缓冲
        bestMove = searchAtDepth(board, depth);
    }
    return bestMove;
}
```

**理由**:
- **保证返回**: AI必须在时限前返回走法
- **深度优化**: 在允许时间内尽可能搜索更深
- **安全缓冲**: 留10%缓冲避免临界超时

---

### 4. 计时器状态管理

**类图**:
```
┌─────────────┐
│   Timer     │
├─────────────┤
│-timeLimit_  │  // 时限(秒)
│-startTime_  │  // 开始时刻
│-pausedTime_ │  // 暂停时刻
│-isPaused_   │  // 是否暂停
├─────────────┤
│+start()     │
│+pause()     │
│+resume()    │
│+reset()     │
│+getRemainingTime() │
│+isTimeout() │
└─────────────┘

┌─────────────┐
│    Game     │
├─────────────┤
│+playerTimer_│
│+aiTimer_    │
├─────────────┤
│+getCurrentTimer() │
│+switchTimer() │
│+checkTimeout() │
└─────────────┘
```

---

### 5. UI布局设计

**计时器显示位置**: 状态栏顶部

```
┌───────────────────────────────────┐
│ ⏱ 玩家时间: 30s  [绿色/红色]      │
│ ⏱ AI时间: 30s                     │
│ 当前状态: 玩家回合                 │
├───────────────────────────────────┤
│                                   │
│         [棋盘区域]                 │
│                                   │
├───────────────────────────────────┤
│ [新游戏] [悔棋] [提示]             │
└───────────────────────────────────┘
```

**颜色方案**:
- 剩余时间 >= 10s: 绿色 `RGB(0, 150, 0)`
- 剩余时间 < 10s: 红色 `RGB(200, 0, 0)` + 粗体

---

### 6. 数据结构扩展

**types.h新增**:
```cpp
// GameConfig扩展
struct GameConfig {
    // ... 现有字段
    bool enableTimer = false;       // 默认禁用
    int timePerMove = 30;           // 默认30秒/步
};

// GameStatus扩展
enum class GameStatus {
    // ... 现有状态
    TIMEOUT_BLACK,  // 黑方超时
    TIMEOUT_WHITE   // 白方超时
};
```

---

## 性能考量

### 计时器更新频率
- **UI刷新**: 30-60 FPS
- **计时器查询开销**: O(1),仅调用chrono::now()
- **预期影响**: < 1% CPU占用

### 内存占用
- **Timer对象**: ~64字节/实例
- **双方计时器**: 128字节
- **可忽略影响**

---

## 测试策略

### 单元测试(test_timer.cpp)
- 启动/暂停/重置功能
- 超时检测
- 时间精度测试

### 集成测试(test_game.cpp)
- 回合切换时计时器切换
- 超时自动判负
- AI时间控制

### 性能测试
- 计时器精度误差 < 0.5秒
- UI帧率不受计时器影响

---

## 风险与缓解

### 风险1: 计时器精度误差
**缓解**: 使用steady_clock,避免系统时间调整影响

### 风险2: AI思考超时导致判负
**缓解**: AI在时限90%时强制停止搜索,留缓冲时间

### 风险3: UI冻结导致计时器不更新
**缓解**: 计时器基于绝对时间,不依赖UI刷新频率
