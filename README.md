# 五子棋AI对战系统 (Gomoku AI Battle System)

一个智能人机五子棋对战系统，使用C++17实现，支持多种AI难度级别和控制台界面。

## 功能特性

- ✅ **人机对战**: 与智能AI进行五子棋对弈
- ✅ **多难度级别**: 初级、中级、高级三种AI难度
- ✅ **执棋选择**: 可选择执黑（先手）或执白（后手）
- ✅ **计时系统**: Byoyomi读秒制，可配置每步时限（10秒/30秒/60秒）
- ✅ **历史回放**: 查看落子历史和悔棋功能
- ✅ **双界面支持**:
  - 控制台界面：简洁的ASCII字符界面
  - 图形界面：基于EasyX的精美图形界面（可选）

## 技术栈

- **语言**: C++17
- **平台**: Windows (MSVC/MinGW)
- **构建系统**: CMake 3.15+
- **测试框架**: GoogleTest
- **AI算法**: 五元组评估 + Minimax搜索 + Alpha-Beta剪枝

## 快速开始

### 环境要求

- Windows 10/11
- CMake 3.15 或更高版本
- C++编译器：
  - Visual Studio 2019/2022 (MSVC)
  - 或 MinGW-w64

### 构建项目

```bash
# 1. 创建构建目录
mkdir build
cd build

# 2. 配置CMake (MSVC)
cmake .. -G "Visual Studio 17 2022" -A x64

# 或配置CMake (MinGW)
cmake .. -G "MinGW Makefiles"

# 3. 编译项目
cmake --build . --config Release
```

### 运行游戏

```bash
# Windows (MSVC) - 控制台版本
.\bin\Release\gomoku.exe

# Windows (MinGW) - 控制台版本
.\bin\gomoku.exe

# Windows - 图形版本（需要先安装EasyX）
.\bin\Release\gomoku_graphics.exe
```

**图形版本说明**: 要使用图形界面版本，需要：
1. 安装 EasyX 图形库 (https://easyx.cn/)
2. 使用 `-DBUILD_GRAPHICS=ON` 选项编译
3. 详细说明请参考 [README_GRAPHICS.md](README_GRAPHICS.md)

### 运行测试

```bash
# 编译测试
cmake --build . --target gomoku_tests --config Release

# 运行测试
.\bin\Release\gomoku_tests.exe  # MSVC
.\bin\gomoku_tests.exe          # MinGW
```

## 游戏玩法

### 控制命令

- **落子**: 输入行列坐标，如 `7 7`（第7行第7列）
- **悔棋**: 输入 `undo` 或 `u`
- **查看历史**: 输入 `history` 或 `h`
- **新游戏**: 输入 `new` 或 `n`
- **退出**: 输入 `quit` 或 `q`

### 游戏规则

- 棋盘大小：15×15
- 获胜条件：横、竖、斜任意方向五连
- 黑棋先手，具有先手优势
- 棋盘填满无胜者则为平局

## 计时系统

本项目采用**Byoyomi（读秒制）**计时模式，每步棋有固定时限。

### 功能特性

- ✅ **可配置时限**: 支持10秒、30秒、60秒三种预设时限
- ✅ **实时显示**: 图形界面显示双方剩余时间
- ✅ **视觉提示**: 当前回合绿色高亮，小于10秒红色预警
- ✅ **超时判负**: 超时方自动判负，对手获胜
- ✅ **AI时间管理**: AI自动在时限90%内完成思考，避免超时
- ✅ **悔棋重置**: 悔棋后双方计时器重置为初始时间

### 使用方法

#### 图形界面

1. **启用计时器**:
   - 在游戏配置界面点击"启用计时器"按钮
   - 选择时间预设（10秒/30秒/60秒）
   - 点击"确认"开始游戏

2. **游戏中**:
   - 右侧面板显示双方剩余时间
   - 当前回合玩家计时器显示为浅绿色
   - 剩余时间小于10秒时显示红色警告
   - 超时后游戏结束，显示超时判负信息

#### 控制台界面

1. **启用计时器**: 在游戏配置时输入 `y` 启用计时器
2. **设置时限**: 输入每步时限（秒），建议10-60秒
3. **游戏中**: 状态栏实时显示双方剩余时间和当前回合标记

### 技术细节

- **计时精度**: 使用 `std::chrono::steady_clock` 提供毫秒级精度
- **线程安全**: 计时器操作使用互斥锁保护
- **AI安全边界**: AI在时限的90%时停止思考，留出10%缓冲时间
- **测试覆盖**: 10个单元测试 + 8个集成测试，覆盖率100%

## 项目结构

```
gomoku/
├── CMakeLists.txt          # CMake配置
├── README.md               # 项目说明
├── .gitignore              # Git忽略规则
├── include/                # 头文件
│   ├── types.h            # 基础类型定义
│   ├── move.h             # 落子类
│   ├── board.h            # 棋盘类
│   ├── timer.h            # 计时器类
│   ├── evaluator.h        # 评估器（五元组算法）
│   ├── ai_player.h        # AI玩家
│   ├── game.h             # 游戏控制器
│   ├── ui_console.h       # 控制台UI
│   └── ui_graphics.h      # 图形UI (EasyX)
├── src/                    # 源文件
│   ├── move.cpp
│   ├── board.cpp
│   ├── timer.cpp
│   ├── evaluator.cpp
│   ├── ai_player.cpp
│   ├── game.cpp
│   ├── ui_console.cpp
│   ├── ui_graphics.cpp
│   ├── main.cpp            # 控制台程序入口
│   └── main_graphics.cpp   # 图形程序入口
├── tests/                  # 测试文件
│   ├── test_types.cpp
│   ├── test_move.cpp
│   ├── test_board.cpp
│   ├── test_timer.cpp
│   ├── test_evaluator.cpp
│   ├── test_ai_player.cpp
│   └── test_game.cpp
└── docs/                   # 文档
    ├── algorithm.md        # 算法说明
    └── timer.md            # 计时系统说明
```

## AI算法说明

本项目使用**五元组算法**进行局面评估：

- **核心思想**: 评估每个位置周围四个方向的五元组模式
- **搜索策略**:
  - 初级：贪心算法，深度1
  - 中级：Minimax搜索，深度3-4，Alpha-Beta剪枝
  - 高级：迭代加深，深度5-6，移动排序优化

详细算法说明请参考 [docs/algorithm.md](docs/algorithm.md)

## 开发指南

### 编码规范

- 使用C++17标准特性
- 遵循RAII原则
- 优先使用智能指针
- 保持接口简洁清晰

### 运行测试

```bash
# 运行所有测试
ctest --build-config Release

# 运行特定测试
.\bin\Release\gomoku_tests.exe --gtest_filter=BoardTest.*
```

### 调试模式

```bash
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build . --config Debug
```

## 性能指标

- AI响应时间: < 5秒 (95%情况)
- 获胜检测准确度: 100%
- 游戏启动时间: < 3秒
- 落子反馈延迟: < 200ms

## 贡献指南

1. Fork本项目
2. 创建功能分支
3. 编写测试用例
4. 提交代码审查
5. 合并到主分支

## 许可证

MIT License

## 联系方式

如有问题或建议，请创建Issue。

---

**版本**: 2.0.0
**最后更新**: 2025-11-21

## 更新日志

### v2.0.0 (2025-11-21)
- ✅ 新增计时系统：支持Byoyomi读秒制
- ✅ 新增三种时间预设：10秒/30秒/60秒
- ✅ 图形界面实时显示剩余时间
- ✅ AI时间管理优化：90%安全边界
- ✅ 完整测试覆盖：18个计时器相关测试

### v1.0.0 (2025-11-19)
- ✅ 基础五子棋游戏功能
- ✅ 三种AI难度级别
- ✅ 双界面支持（控制台/图形）
- ✅ 历史记录和悔棋功能
