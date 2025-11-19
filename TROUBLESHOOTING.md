# 图形版本故障排查指南

## 问题：鼠标点击没有反应

如果您遇到鼠标点击没有反应的问题，请按以下步骤排查：

### 1. 确认图形版本已正确编译

```powershell
# 检查是否存在图形版本可执行文件
ls .\bin\Release\gomoku_graphics.exe

# 如果不存在，需要重新编译
cd D:\test\test-spec\gomoku\build
cmake .. -G "Visual Studio 16 2019" -A x64 -DBUILD_GRAPHICS=ON
cmake --build . --config Release
```

### 2. 检查EasyX是否正确安装

打开 Visual Studio，创建测试项目：

```cpp
#include <graphics.h>
#include <conio.h>

int main() {
    initgraph(640, 480);
    outtextxy(100, 100, "Hello EasyX!");
    _getch();
    closegraph();
    return 0;
}
```

如果这个能运行，说明EasyX安装正确。

### 3. 运行图形版本并观察

运行游戏时，请注意：

**正常流程应该是：**
1. 显示欢迎界面
2. 点击"开始游戏"按钮
3. 选择颜色和难度
4. 点击"确认"进入游戏
5. 在棋盘上点击交叉点落子

**如果卡在某一步：**
- **卡在欢迎界面**: 检查是否点击了按钮区域
- **卡在配置界面**: 需要先选择颜色和难度，然后点击"确认"
- **进入游戏后无法落子**:
  - 确认点击的是棋盘交叉点附近（不是空白区域）
  - 确认现在是玩家回合（查看状态栏）
  - 如果选择了白棋，AI会先手，等待AI落子后才能点击

### 4. 常见问题

#### 问题A: 程序启动后窗口一闪而过

**原因**: 可能是编译配置问题

**解决**:
```powershell
# 确保使用Release配置
cmake --build . --config Release
```

#### 问题B: 点击后程序卡死

**原因**: AI计算时间过长（特别是高级难度）

**解决**:
1. 先选择"初级"难度测试
2. 观察控制台输出（如果有的话）
3. 等待几秒，AI应该会落子

#### 问题C: 点击棋盘没有反应

**可能原因**:
1. 点击位置不对（需要点击交叉点附近）
2. 不是玩家回合
3. 位置已经被占据

**调试方法**:
在 `ui_graphics.cpp` 的 `getUserClick()` 方法中添加调试输出：

```cpp
bool GraphicsUI::getUserClick(int& row, int& col, std::string& command) {
    while (true) {
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();
            if (msg.uMsg == WM_LBUTTONDOWN) {
                // 添加调试输出
                char debug[100];
                sprintf_s(debug, "鼠标点击: (%d, %d)", msg.x, msg.y);
                outtextxy(10, 10, debug);

                // 检查棋盘点击
                if (screenToBoard(msg.x, msg.y, row, col)) {
                    sprintf_s(debug, "转换为棋盘坐标: (%d, %d)", row, col);
                    outtextxy(10, 30, debug);
                    return true;
                }
                // ... 其他代码
            }
        }
        Sleep(10);
    }
}
```

### 5. 简化测试

如果图形版本问题复杂，建议：

**临时解决方案 - 使用控制台版本**:
```powershell
.\bin\Release\gomoku.exe
```

控制台版本功能完全相同，只是使用键盘输入坐标而不是鼠标点击。

### 6. 代码修复说明

我已经修复了主要的逻辑错误：

**之前的问题**:
```cpp
// 错误：AI会落子两次
game.playerMove(row, col);  // 这里已经触发AI落子
Move aiMove = game.getAIMove();
game.playerMove(aiMove.getPosition().row, aiMove.getPosition().col);  // 又落一次
```

**修复后**:
```cpp
// 正确：只调用一次playerMove，内部自动处理AI落子
game.playerMove(row, col);
```

### 7. 重新编译

修复代码后，需要重新编译：

```powershell
cd D:\test\test-spec\gomoku\build

# 清理旧的编译文件
Remove-Item -Recurse -Force .\*

# 重新配置和编译
cmake .. -G "Visual Studio 16 2019" -A x64 -DBUILD_GRAPHICS=ON
cmake --build . --config Release

# 运行
.\bin\Release\gomoku_graphics.exe
```

### 8. 测试步骤

1. **启动程序**
   - 应该看到欢迎界面

2. **点击"开始游戏"**
   - 鼠标移到按钮上，点击

3. **选择配置**
   - 点击"黑棋(先手)"或"白棋(后手)"
   - 点击难度级别
   - 点击"确认"

4. **游戏界面**
   - 如果选黑棋，直接点击棋盘落子
   - 如果选白棋，等待AI先手后再点击

5. **点击棋盘**
   - 鼠标悬停在交叉点上
   - 点击鼠标左键
   - 应该看到黑色或白色棋子出现

### 9. 如果仍然有问题

请提供以下信息：

1. 运行到哪一步出现问题？
2. 有没有错误提示或程序崩溃？
3. 控制台版本能否正常运行？
4. Visual Studio版本？
5. EasyX版本？

### 10. 快速验证测试

创建一个最小测试程序验证鼠标点击：

```cpp
#include <graphics.h>
#include <conio.h>
#include <stdio.h>

int main() {
    initgraph(640, 480);

    outtextxy(200, 200, "请点击窗口任意位置");

    while (true) {
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();
            if (msg.uMsg == WM_LBUTTONDOWN) {
                char text[100];
                sprintf_s(text, "点击位置: (%d, %d)", msg.x, msg.y);
                cleardevice();
                outtextxy(200, 200, text);
            }
        }
        if (_kbhit()) {
            char c = _getch();
            if (c == 'q') break;
        }
        Sleep(10);
    }

    closegraph();
    return 0;
}
```

如果这个程序能正常响应鼠标点击，说明EasyX鼠标功能正常，问题在游戏代码中。

---

**需要更多帮助？**
请告诉我具体在哪一步遇到问题，我会进一步协助您解决！
