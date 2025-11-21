## ADDED Requirements

### Requirement: 优化棋子绘制质量

系统必须(MUST)使用抗锯齿和渐变效果绘制高质量棋子。

#### Scenario: 棋子边缘平滑(抗锯齿)

**Given** 棋子半径18像素
**When** 绘制黑棋或白棋
**Then** 使用EasyX的setlinestyle()启用平滑模式
**And** 棋子边缘无明显锯齿

**实现**:
```cpp
void GraphicsUI::drawStone(int row, int col, StoneColor color, bool highlight) {
    setlinestyle(PS_SOLID, 2, nullptr, true);  // 启用抗锯齿
    // 绘制棋子...
}
```

#### Scenario: 黑棋渐变效果

**Given** 绘制黑色棋子
**When** 填充棋子
**Then** 中心颜色RGB(30, 30, 30),边缘颜色RGB(0, 0, 0)
**And** 渐变从中心到边缘

**测试验证**:
- 视觉检查:黑棋有立体感
- 颜色对比:中心和边缘颜色区分明显

#### Scenario: 白棋渐变效果

**Given** 绘制白色棋子
**When** 填充棋子
**Then** 中心颜色RGB(255, 255, 255),边缘颜色RGB(200, 200, 200)
**And** 边缘有浅灰阴影

#### Scenario: 棋子高光效果(可选)

**Given** 绘制棋子
**When** 添加高光
**Then** 在棋子左上方绘制小白点(模拟光源反射)
**And** 增强3D立体感

**实现**:
```cpp
// 绘制主体棋子后
int highlightX = centerX - stoneRadius_ / 3;
int highlightY = centerY - stoneRadius_ / 3;
setfillcolor(RGB(255, 255, 255));
solidcircle(highlightX, highlightY, stoneRadius_ / 5);  // 小高光点
```

---

### Requirement: 优化棋盘绘制质量

系统必须(MUST)绘制清晰的棋盘线条和星位标记。

#### Scenario: 增加线条宽度

**Given** 原线条宽度1像素
**When** 绘制棋盘网格
**Then** 使用2像素宽度
**And** 颜色RGB(40, 40, 40)(深棕色)

**测试验证**:
- 视觉检查:线条清晰可见
- 对比:比1像素线条更清晰

#### Scenario: 绘制星位标记

**Given** 五子棋棋盘有5个星位:天元(7,7)和四角(3,3)(3,11)(11,3)(11,11)
**When** 绘制棋盘
**Then** 在每个星位绘制实心小圆点
**And** 半径4像素,颜色与线条相同

**测试用例**:
```cpp
// 星位坐标
std::vector<Position> starPoints = {
    {7, 7},   // 天元
    {3, 3}, {3, 11}, {11, 3}, {11, 11}  // 四角
};
for (auto& pos : starPoints) {
    int x, y;
    boardToScreen(pos.row, pos.col, x, y);
    solidcircle(x, y, 4);
}
```

#### Scenario: 优化棋盘背景色

**Given** 原背景色RGB(220, 179, 92)
**When** 调整色调
**Then** 使用更柔和的木色RGB(218, 184, 115)
**And** 提升视觉舒适度

#### Scenario: 添加棋盘边框

**Given** 棋盘绘制完成
**When** 绘制外边框
**Then** 在棋盘外围绘制3像素宽矩形边框
**And** 颜色RGB(80, 60, 40)(深棕色)

---

### Requirement: 落子动画

系统必须(MUST)在落子时播放平滑的放大动画。

#### Scenario: 棋子放大动画

**Given** 玩家或AI在位置(7,7)落子
**When** 执行落子动画
**Then** 棋子从半径0逐渐放大到18像素
**And** 动画时长0.2秒(200毫秒)
**And** 帧数至少10帧(20ms/帧)

**实现**:
```cpp
void GraphicsUI::animatePlacement(int row, int col, StoneColor color) {
    int targetRadius = stoneRadius_;  // 18
    int frames = 10;
    int delayMs = 20;  // 200ms / 10帧

    for (int i = 1; i <= frames; ++i) {
        int currentRadius = (targetRadius * i) / frames;
        cleardevice();
        drawBoard();
        drawStones(board);  // 绘制其他棋子
        drawStone(row, col, color, false, currentRadius);  // 绘制动画棋子
        Sleep(delayMs);
    }
}
```

#### Scenario: 动画不阻塞游戏

**Given** 落子动画播放中(200ms)
**When** 动画完成前
**Then** 用户不能点击棋盘(防止快速连击)
**And** 动画完成后恢复交互

#### Scenario: 可禁用动画

**Given** GameConfig设置enableAnimation=false
**When** 落子
**Then** 直接显示棋子,无动画
**And** 提升低配置设备性能

**测试用例**:
```cpp
config.enableAnimation = false;
game.startNewGame(config);
auto start = now();
game.playerMove(7, 7);
ui.render(board, status, currentPlayer);
auto elapsed = now() - start;
EXPECT_LT(elapsed, 0.05);  // 无动画时 < 50ms
```

---

### Requirement: 最后落子标记

系统必须(MUST)标记最后一步落子位置,帮助玩家识别。

#### Scenario: 显示最后落子标记

**Given** AI在位置(8,8)落子
**When** 渲染界面
**Then** 在(8,8)棋子上叠加小红点
**And** 红点半径6像素,颜色RGB(255, 0, 0)
**And** 红点位于棋子右上角

**实现**:
```cpp
void GraphicsUI::drawLastMoveMarker(int row, int col) {
    int x, y;
    boardToScreen(row, col, x, y);
    setfillcolor(RGB(255, 0, 0));
    solidcircle(x + stoneRadius_/2, y - stoneRadius_/2, 6);
}
```

#### Scenario: 更新最后落子标记

**Given** 上一步标记在(8,8)
**When** 玩家在(9,9)落子
**Then** (8,8)的标记消失
**And** (9,9)显示新标记

**测试用例**:
```cpp
game.playerMove(8, 8);
ui.render(board, status, currentPlayer);
EXPECT_EQ(ui.getLastMovePos(), Position(8, 8));

Move aiMove = game.getAIMove();  // AI落子
ui.render(board, status, currentPlayer);
EXPECT_EQ(ui.getLastMovePos(), aiMove.position);
```

#### Scenario: 标记样式可配置

**Given** 用户偏好方框标记而非圆点
**When** 配置lastMoveMarkerStyle = SQUARE
**Then** 显示红色方框而非圆点

---

### Requirement: 性能要求

系统必须(MUST)确保视觉优化不降低渲染性能。

#### Scenario: 渲染帧率 > 30 FPS

**Given** 中局棋盘(30子)
**When** 连续渲染界面
**Then** 帧率保持 > 30 FPS
**And** 动画流畅不卡顿

**测试用例**:
```cpp
Board midGame = loadMidGameBoard();
auto start = highResolutionClock::now();
int frames = 100;
for (int i = 0; i < frames; ++i) {
    ui.render(midGame, status, currentPlayer);
}
auto elapsed = duration(highResolutionClock::now() - start).count();
double fps = frames / elapsed;
EXPECT_GT(fps, 30.0);
```

#### Scenario: 动画不影响响应时间

**Given** 启用落子动画
**When** 玩家连续落子10次
**Then** 平均每步总时间(落子+动画) < 0.5秒

---

### Requirement: 配置选项

系统必须(MUST)允许用户配置视觉效果。

#### Scenario: 禁用动画(性能模式)

**Given** GameConfig设置enableAnimation=false
**When** 游戏运行
**Then** 所有动画禁用,直接显示结果

#### Scenario: 自定义棋子样式(扩展)

**Given** 用户偏好纯色棋子(无渐变)
**When** 配置stoneStyle = FLAT
**Then** 棋子使用纯色填充,无渐变无高光

---

## MODIFIED Requirements

### Requirement: 棋子绘制(修改)

系统必须(MUST)在指定位置绘制高质量棋子,包含抗锯齿、渐变效果和可选高光,取代原有的基础绘制。

**原需求**:
- 系统必须在指定位置绘制黑色或白色棋子

**修改后**:
- 启用抗锯齿平滑边缘
- 添加渐变效果增强立体感
- 可选添加高光模拟3D效果

#### Scenario: 兼容旧绘制接口

**Given** 旧代码调用drawStone(row, col, color)
**When** 执行绘制
**Then** 使用新的优化绘制逻辑
**And** 接口签名保持不变(可选参数扩展)
