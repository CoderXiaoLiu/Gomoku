## ADDED Requirements

### Requirement: 提示计算

系统必须(MUST)提供计算当前局面最佳落子提示的功能。

#### Scenario: 计算单个提示

**Given** 游戏进行中,当前是玩家回合
**When** 玩家请求提示
**Then** 系统计算并返回评分最高的落子位置
**And** 计算时间 < 1秒

#### Scenario: 返回多个候选提示

**Given** 玩家请求提示
**When** 系统计算提示
**Then** 返回评分最高的3个候选位置
**And** 按评分降序排列

#### Scenario: 提示质量验证

**Given** 玩家请求提示
**When** 系统返回推荐位置A
**And** AI在相同局面实际选择位置B
**Then** A和B的评分差距 < 10%

#### Scenario: AI回合不提供提示

**Given** 当前是AI回合
**When** 玩家请求提示
**Then** 返回空提示或抛出异常

---

### Requirement: 提示原因说明

系统必须(MUST)为提示提供简短的原因说明,帮助玩家理解。

#### Scenario: 显示推荐原因

**Given** 推荐位置(7,7)
**When** 系统计算提示
**Then** 返回原因说明,如"形成活三"或"阻挡对手活四"

#### Scenario: 根据棋型生成原因

**Given** 推荐位置落子后形成活四
**When** 系统生成提示
**Then** 原因为"形成活四"

---

### Requirement: UI提示显示

系统必须(MUST)在图形界面显示提示按钮和推荐位置高亮。

#### Scenario: 显示提示按钮

**Given** 游戏进行中,玩家回合
**When** 渲染UI
**Then** 显示"提示"按钮
**And** 按钮可点击

#### Scenario: 点击提示按钮高亮推荐位置

**Given** 玩家点击"提示"按钮
**When** 系统计算提示
**Then** 推荐位置显示绿色高亮标记
**And** 显示提示气泡

#### Scenario: 落子后清除提示标记

**Given** 提示标记显示中
**When** 玩家落子
**Then** 提示标记自动清除

---

### Requirement: 提示限制

系统必须(MUST)支持配置每局提示使用次数限制。

#### Scenario: 限制提示次数

**Given** GameConfig设置maxHints=3
**When** 玩家第3次使用提示后
**Then** 再次请求提示时显示"提示次数已用完"

#### Scenario: 无限提示模式

**Given** GameConfig设置maxHints=0
**When** 玩家多次请求提示
**Then** 始终可获取提示,无次数限制

---

### Requirement: 性能要求

系统必须(MUST)确保提示计算不影响游戏流畅性。

#### Scenario: 提示计算时间限制

**Given** 中局棋盘(30子)
**When** 请求提示
**Then** 计算时间 < 1秒

#### Scenario: 提示计算不阻塞UI

**Given** 玩家点击提示按钮
**When** 系统计算提示
**Then** UI不冻结,玩家可继续交互

---

### Requirement: 配置选项

系统必须(MUST)支持通过配置启用或禁用提示功能。

#### Scenario: 禁用提示功能

**Given** GameConfig设置enableHint=false
**When** 游戏开始
**Then** UI不显示提示按钮

#### Scenario: 默认启用提示

**Given** GameConfig未显式设置enableHint
**When** 使用默认配置
**Then** 提示功能启用,无次数限制

---

### Requirement: 提示与计时器交互

系统必须(MUST)支持在使用提示后增加时间惩罚选项。

#### Scenario: 使用提示增加时间惩罚

**Given** 启用计时器和提示惩罚(hintTimePenalty=5秒)
**When** 玩家使用提示
**Then** 当前计时器减少5秒
**And** 显示"使用提示 -5秒"
