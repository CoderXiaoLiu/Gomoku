/**
 * @file ui_graphics.cpp
 * @brief 五子棋AI对战系统 - EasyX图形界面实现
 */

#define NOMINMAX  // 防止Windows min/max宏与std::numeric_limits冲突

#include "ui_graphics.h"
#include <cmath>
#include <sstream>
#include <conio.h>  // for _kbhit, _getch
#include <algorithm>
#include <limits>
#include <chrono>  // for timer refresh rate control

// 取消Windows GDI定义的颜色宏，避免与StoneColor枚举冲突
#ifdef BLACK
#undef BLACK
#endif
#ifdef WHITE
#undef WHITE
#endif

namespace gomoku {

// ============================================================================
// 构造函数
// ============================================================================

GraphicsUI::GraphicsUI(int windowWidth, int windowHeight)
    : windowWidth_(windowWidth),
      windowHeight_(windowHeight),
      boardSize_(600),
      cellSize_(40),
      margin_(50),
      boardOffsetX_(50),   // 向左移动，为右侧按钮留出空间
      boardOffsetY_(100),
      stoneRadius_(18),
      initialized_(false),
      showThinking_(false) {

    // 计算实际参数
    cellSize_ = boardSize_ / (BOARD_SIZE - 1);
    stoneRadius_ = cellSize_ / 2 - 2;
}

GraphicsUI::~GraphicsUI() {
    if (initialized_) {
        close();
    }
}

// ============================================================================
// 初始化
// ============================================================================

bool GraphicsUI::initialize() {
    if (initialized_) {
        return true;
    }

    // 创建图形窗口
    initgraph(windowWidth_, windowHeight_);

    // 设置窗口标题
    HWND hwnd = GetHWnd();
    SetWindowTextW(hwnd, L"五子棋AI对战系统 - Gomoku AI Battle");

    // 设置背景色
    setbkcolor(RGB(220, 179, 92));  // 棋盘木色
    cleardevice();

    // 启用双缓冲，消除闪烁
    BeginBatchDraw();

    initialized_ = true;
    return true;
}

void GraphicsUI::close() {
    if (initialized_) {
        EndBatchDraw();
        closegraph();
        initialized_ = false;
    }
}

// ============================================================================
// 显示方法
// ============================================================================

void GraphicsUI::render(const Game& game, const std::string& message) {
    if (!initialized_) {
        return;
    }

    const Board& board = game.getBoard();
    GameStatus status = game.getStatus();
    StoneColor currentPlayer = game.getCurrentPlayer();

    // 清屏
    cleardevice();

    // 绘制棋盘
    drawBoard();

    // 绘制棋子
    drawStones(board);

    // 高亮最后一步
    auto lastMove = board.getLastMove();
    if (lastMove.has_value()) {
        Position pos = lastMove.value();
        StoneColor color = board.get(pos.row, pos.col);
        drawStone(pos.row, pos.col, color, true);
    }

    // 绘制状态栏
    drawStatusBar(status, currentPlayer, message);

    // 绘制计时器（如果启用）
    if (game.hasTimerEnabled()) {
        drawTimer(game);
    }

    // 绘制按钮（移到棋盘右侧，避免遮挡）
    drawButton(700, 200, 150, 40, "悔棋(U)");
    drawButton(700, 260, 150, 40, "新游戏(N)");
    drawButton(700, 320, 150, 40, "历史(H)");
    drawButton(700, 380, 150, 40, "退出(Q)");

    // AI思考提示
    if (showThinking_) {
        setfillcolor(RGB(255, 255, 200));
        fillrectangle(700, 500, 850, 540);
        settextcolor(RGB(255, 0, 0));
        settextstyle(18, 0, _T("微软雅黑"));
        outtextxy(710, 510, _T("AI思考中..."));
    }

    // 刷新双缓冲，显示绘制结果
    FlushBatchDraw();
}

bool GraphicsUI::showWelcome() {
    if (!initialized_) {
        return false;
    }

    cleardevice();

    // 绘制标题
    settextcolor(RGB(139, 69, 19));
    settextstyle(48, 0, _T("微软雅黑"));
    outtextxy(150, 200, _T("五子棋AI对战"));

    settextstyle(24, 0, _T("微软雅黑"));
    outtextxy(200, 280, _T("Gomoku AI Battle"));

    // 版本信息
    settextstyle(16, 0, _T("微软雅黑"));
    outtextxy(320, 340, _T("v2.0.0"));

    // 开始按钮
    drawButton(300, 400, 200, 50, "开始游戏");

    // 退出按钮
    drawButton(300, 470, 200, 50, "退出");

    // 刷新显示（双缓冲模式必需）
    FlushBatchDraw();

    // 等待用户点击
    while (true) {
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();
            if (msg.uMsg == WM_LBUTTONDOWN) {
                // 检查开始按钮
                if (isInButton(msg.x, msg.y, 300, 400, 200, 50)) {
                    return true;
                }
                // 检查退出按钮
                if (isInButton(msg.x, msg.y, 300, 470, 200, 50)) {
                    return false;
                }
            }
        }
        Sleep(10);
    }
}

bool GraphicsUI::showGameConfig(GameConfig& config) {
    if (!initialized_) {
        return false;
    }

    cleardevice();

    // 标题
    settextcolor(RGB(0, 0, 0));
    settextstyle(32, 0, _T("微软雅黑"));
    outtextxy(280, 100, _T("游戏设置"));

    // 颜色选择
    settextstyle(24, 0, _T("微软雅黑"));
    outtextxy(200, 180, _T("选择您的棋子颜色:"));
    drawButton(200, 220, 150, 40, "黑棋(先手)");
    drawButton(400, 220, 150, 40, "白棋(后手)");

    // 难度选择
    outtextxy(200, 290, _T("选择AI难度:"));
    drawButton(200, 330, 120, 40, "初级");
    drawButton(350, 330, 120, 40, "中级");
    drawButton(500, 330, 120, 40, "高级");

    // 计时器设置
    outtextxy(200, 400, _T("计时器设置:"));
    drawButton(200, 440, 150, 40, "启用计时器");
    drawButton(380, 440, 100, 40, "10秒");
    drawButton(500, 440, 100, 40, "30秒");
    drawButton(620, 440, 100, 40, "60秒");

    // 确认按钮
    drawButton(300, 520, 200, 50, "确认");

    // 默认值
    StoneColor selectedColor = StoneColor::BLACK;
    Difficulty selectedDifficulty = Difficulty::INTERMEDIATE;
    bool enableTimer = false;
    int timePerMove = 30;  // 默认30秒

    // 等待用户选择
    while (true) {
        // 重绘界面（更新按钮状态）
        cleardevice();

        // 标题
        settextcolor(RGB(0, 0, 0));
        settextstyle(32, 0, _T("微软雅黑"));
        outtextxy(280, 100, _T("游戏设置"));

        // 颜色选择
        settextstyle(24, 0, _T("微软雅黑"));
        outtextxy(200, 180, _T("选择您的棋子颜色:"));
        drawButton(200, 220, 150, 40, "黑棋(先手)", selectedColor == StoneColor::BLACK);
        drawButton(400, 220, 150, 40, "白棋(后手)", selectedColor == StoneColor::WHITE);

        // 难度选择
        outtextxy(200, 290, _T("选择AI难度:"));
        drawButton(200, 330, 120, 40, "初级", selectedDifficulty == Difficulty::BEGINNER);
        drawButton(350, 330, 120, 40, "中级", selectedDifficulty == Difficulty::INTERMEDIATE);
        drawButton(500, 330, 120, 40, "高级", selectedDifficulty == Difficulty::ADVANCED);

        // 计时器设置
        outtextxy(200, 400, _T("计时器设置:"));
        drawButton(200, 440, 150, 40, enableTimer ? "已启用计时器" : "启动计时器", enableTimer);

        // 只有启用计时器时才显示时间选择
        if (enableTimer) {
            drawButton(380, 440, 100, 40, "10秒", timePerMove == 10);
            drawButton(500, 440, 100, 40, "30秒", timePerMove == 30);
            drawButton(620, 440, 100, 40, "60秒", timePerMove == 60);

            // 显示当前选择的时间
            wchar_t timeStr[64];
            swprintf(timeStr, 64, L"当前时限: %d秒/步", timePerMove);
            settextstyle(18, 0, _T("微软雅黑"));
            settextcolor(RGB(0, 128, 0));
            outtextxy(200, 490, timeStr);
        }

        // 确认按钮
        settextstyle(24, 0, _T("微软雅黑"));
        drawButton(300, 520, 200, 50, "确认");

        // 刷新显示（双缓冲模式必需）
        FlushBatchDraw();

        // 处理鼠标事件
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();
            if (msg.uMsg == WM_LBUTTONDOWN) {
                // 颜色选择
                if (isInButton(msg.x, msg.y, 200, 220, 150, 40)) {
                    selectedColor = StoneColor::BLACK;
                } else if (isInButton(msg.x, msg.y, 400, 220, 150, 40)) {
                    selectedColor = StoneColor::WHITE;
                }
                // 难度选择
                else if (isInButton(msg.x, msg.y, 200, 330, 120, 40)) {
                    selectedDifficulty = Difficulty::BEGINNER;
                } else if (isInButton(msg.x, msg.y, 350, 330, 120, 40)) {
                    selectedDifficulty = Difficulty::INTERMEDIATE;
                } else if (isInButton(msg.x, msg.y, 500, 330, 120, 40)) {
                    selectedDifficulty = Difficulty::ADVANCED;
                }
                // 计时器启用/禁用
                else if (isInButton(msg.x, msg.y, 200, 440, 150, 40)) {
                    enableTimer = !enableTimer;
                }
                // 时间选择（仅当计时器启用时）
                else if (enableTimer && isInButton(msg.x, msg.y, 380, 440, 100, 40)) {
                    timePerMove = 10;
                } else if (enableTimer && isInButton(msg.x, msg.y, 500, 440, 100, 40)) {
                    timePerMove = 30;
                } else if (enableTimer && isInButton(msg.x, msg.y, 620, 440, 100, 40)) {
                    timePerMove = 60;
                }
                // 确认按钮
                else if (isInButton(msg.x, msg.y, 300, 520, 200, 50)) {
                    // 验证时间限制（至少5秒）
                    if (enableTimer && timePerMove < MIN_TIME_PER_MOVE) {
                        timePerMove = MIN_TIME_PER_MOVE;
                    }

                    // 设置配置
                    config.playerColor = selectedColor;
                    config.aiDifficulty = selectedDifficulty;
                    config.maxTimePerMove = DEFAULT_MAX_TIME_MS;
                    config.enableTimer = enableTimer;
                    config.timePerMove = timePerMove;
                    return true;
                }
            }
        }
        Sleep(10);
    }
}

void GraphicsUI::showWinner(const WinResult& result) {
    if (!initialized_) {
        return;
    }

    // 绘制获胜线（如果有）
    if (result.hasWinner && !result.winningLine.empty()) {
        drawWinningLine(result.winningLine);
    }

    // 显示获胜消息框
    setfillcolor(RGB(255, 255, 255));
    fillrectangle(200, 300, 600, 450);

    setlinecolor(RGB(255, 0, 0));
    setlinestyle(PS_SOLID, 3);
    rectangle(200, 300, 600, 450);

    settextcolor(RGB(255, 0, 0));
    settextstyle(36, 0, _T("微软雅黑"));

    if (result.hasWinner) {
        if (result.winner == StoneColor::BLACK) {
            outtextxy(300, 340, _T("黑棋获胜!"));
        } else {
            outtextxy(300, 340, _T("白棋获胜!"));
        }
    } else {
        outtextxy(320, 340, _T("平局!"));
    }

    settextstyle(20, 0, _T("微软雅黑"));
    settextcolor(RGB(0, 0, 0));
    outtextxy(250, 390, _T("点击任意处继续..."));

    // 刷新显示（双缓冲模式必需）
    FlushBatchDraw();
}

void GraphicsUI::showThinking(bool show) {
    showThinking_ = show;
}

// ============================================================================
// 输入方法
// ============================================================================

bool GraphicsUI::getUserClick(const Game& game, int& row, int& col, std::string& command) {
    if (!initialized_) {
        return false;
    }

    // 记录上次渲染时间，用于定期更新计时器显示
    auto lastRenderTime = std::chrono::steady_clock::now();
    const int renderInterval = 50;  // 每50ms重绘一次（每秒20帧），确保倒计时流畅

    while (true) {
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();

            if (msg.uMsg == WM_LBUTTONDOWN) {
                // 检查按钮（更新后的位置）
                if (isInButton(msg.x, msg.y, 700, 200, 150, 40)) {
                    command = "undo";
                    return false;
                } else if (isInButton(msg.x, msg.y, 700, 260, 150, 40)) {
                    command = "new";
                    return false;
                } else if (isInButton(msg.x, msg.y, 700, 320, 150, 40)) {
                    command = "history";
                    return false;
                } else if (isInButton(msg.x, msg.y, 700, 380, 150, 40)) {
                    command = "quit";
                    return false;
                }

                // 检查棋盘点击
                if (screenToBoard(msg.x, msg.y, row, col)) {
                    return true;
                }
            }
        }

        // 检查键盘快捷键
        if (_kbhit()) {
            char key = static_cast<char>(_getch());
            if (key == 'u' || key == 'U') {
                command = "undo";
                return false;
            } else if (key == 'n' || key == 'N') {
                command = "new";
                return false;
            } else if (key == 'h' || key == 'H') {
                command = "history";
                return false;
            } else if (key == 'q' || key == 'Q') {
                command = "quit";
                return false;
            }
        }

        // 定期重绘以更新计时器显示，并检查超时
        auto now = std::chrono::steady_clock::now();
        int elapsed = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(now - lastRenderTime).count()
        );

        if (elapsed >= renderInterval) {
            // 检查超时（关键修复！）
            const_cast<Game&>(game).checkTimeout();

            // 检查游戏状态是否因超时而改变
            if (game.wasLastMoveAutoTimeout()) {
                // 超时自动落子发生了，退出输入循环返回主循环
                command = "";
                return false;
            }

            render(game);  // 重绘界面以更新计时器
            lastRenderTime = now;
        }

        Sleep(10);
    }
}

void GraphicsUI::waitForInput() {
    if (!initialized_) {
        return;
    }

    while (true) {
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();
            if (msg.uMsg == WM_LBUTTONDOWN) {
                return;
            }
        }
        if (_kbhit()) {
            _getch();
            return;
        }
        Sleep(10);
    }
}

// ============================================================================
// 绘制方法
// ============================================================================

void GraphicsUI::drawBoard() {
    // 绘制棋盘背景
    setfillcolor(RGB(220, 179, 92));
    fillrectangle(0, 0, windowWidth_, windowHeight_);

    // 绘制棋盘边框
    setlinecolor(RGB(0, 0, 0));
    setlinestyle(PS_SOLID, 2);

    // 绘制网格线
    for (int i = 0; i < BOARD_SIZE; ++i) {
        int x, y;
        boardToScreen(i, 0, x, y);
        int x2, y2;
        boardToScreen(i, BOARD_SIZE - 1, x2, y2);
        line(x, y, x2, y2);

        boardToScreen(0, i, x, y);
        boardToScreen(BOARD_SIZE - 1, i, x2, y2);
        line(x, y, x2, y2);
    }

    // 绘制天元和星位
    setfillcolor(RGB(0, 0, 0));
    int centerX, centerY;
    boardToScreen(7, 7, centerX, centerY);
    fillcircle(centerX, centerY, 5);

    // 四个角的星位
    int starPositions[][2] = {{3, 3}, {3, 11}, {11, 3}, {11, 11}};
    for (int i = 0; i < 4; ++i) {
        int x, y;
        boardToScreen(starPositions[i][0], starPositions[i][1], x, y);
        fillcircle(x, y, 4);
    }

    // 绘制坐标标签
    settextcolor(RGB(0, 0, 0));
    settextstyle(16, 0, _T("Arial"));

    for (int i = 0; i < BOARD_SIZE; ++i) {
        int x, y;
        boardToScreen(i, 0, x, y);

        TCHAR buf[4];
        _stprintf_s(buf, 4, _T("%d"), i);
        outtextxy(x - 8, boardOffsetY_ - 25, buf);
        outtextxy(boardOffsetX_ - 30, y - 8, buf);
    }
}

void GraphicsUI::drawStones(const Board& board) {
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            StoneColor color = board.get(row, col);
            if (color != StoneColor::EMPTY) {
                drawStone(row, col, color, false);
            }
        }
    }
}

void GraphicsUI::drawStone(int row, int col, StoneColor color, bool highlight,
                            double scale, int alpha) {
    int x, y;
    boardToScreen(row, col, x, y);

    // 计算缩放后的半径
    int scaledRadius = static_cast<int>(stoneRadius_ * scale);
    if (scaledRadius <= 0) return;

    if (color == StoneColor::BLACK) {
        // 黑棋：黑色实心圆（支持透明度）
        // EasyX不直接支持alpha，使用颜色混合模拟
        int bgR = 220, bgG = 179, bgB = 92;  // 棋盘背景色
        int stoneR = 20, stoneG = 20, stoneB = 20;
        // 简单线性混合: finalColor = stone * alpha + bg * (1 - alpha)
        double a = alpha / 255.0;
        int finalR = static_cast<int>(stoneR * a + bgR * (1 - a));
        int finalG = static_cast<int>(stoneG * a + bgG * (1 - a));
        int finalB = static_cast<int>(stoneB * a + bgB * (1 - a));

        setfillcolor(RGB(finalR, finalG, finalB));
        setlinecolor(RGB(finalR, finalG, finalB));
        fillcircle(x, y, scaledRadius);

        // 高光效果（根据缩放调整）
        if (scale > 0.5) {
            int hlR = static_cast<int>(80 * a + bgR * (1 - a));
            int hlG = static_cast<int>(80 * a + bgG * (1 - a));
            int hlB = static_cast<int>(80 * a + bgB * (1 - a));
            setfillcolor(RGB(hlR, hlG, hlB));
            fillcircle(x - static_cast<int>(5 * scale), y - static_cast<int>(5 * scale),
                      static_cast<int>(5 * scale));
        }

    } else if (color == StoneColor::WHITE) {
        // 白棋：白色实心圆（支持透明度）
        int bgR = 220, bgG = 179, bgB = 92;
        int stoneR = 250, stoneG = 250, stoneB = 250;
        double a = alpha / 255.0;
        int finalR = static_cast<int>(stoneR * a + bgR * (1 - a));
        int finalG = static_cast<int>(stoneG * a + bgG * (1 - a));
        int finalB = static_cast<int>(stoneB * a + bgB * (1 - a));

        setfillcolor(RGB(finalR, finalG, finalB));
        setlinecolor(RGB(0, 0, 0));
        fillcircle(x, y, scaledRadius);

        // 高光效果
        if (scale > 0.5) {
            int hlR = static_cast<int>(255 * a + bgR * (1 - a));
            int hlG = static_cast<int>(255 * a + bgG * (1 - a));
            int hlB = static_cast<int>(255 * a + bgB * (1 - a));
            setfillcolor(RGB(hlR, hlG, hlB));
            fillcircle(x - static_cast<int>(5 * scale), y - static_cast<int>(5 * scale),
                      static_cast<int>(5 * scale));
        }
    }

    // 高亮标记
    if (highlight) {
        setlinecolor(RGB(255, 0, 0));
        setlinestyle(PS_SOLID, 3);
        circle(x, y, scaledRadius + 3);
    }
}

void GraphicsUI::drawStatusBar(GameStatus status, StoneColor currentPlayer,
                                const std::string& message) {
    // 状态栏背景
    setfillcolor(RGB(240, 240, 240));
    fillrectangle(0, 0, windowWidth_, 80);

    // 游戏状态
    settextcolor(RGB(0, 0, 0));
    settextstyle(24, 0, _T("微软雅黑"));

    if (status == GameStatus::ONGOING) {
        outtextxy(20, 20, _T("游戏状态: 进行中"));
    } else if (status == GameStatus::BLACK_WIN) {
        outtextxy(20, 20, _T("游戏状态: 黑棋获胜"));
    } else if (status == GameStatus::WHITE_WIN) {
        outtextxy(20, 20, _T("游戏状态: 白棋获胜"));
    } else if (status == GameStatus::DRAW) {
        outtextxy(20, 20, _T("游戏状态: 平局"));
    } else if (status == GameStatus::TIMEOUT_BLACK) {
        settextcolor(RGB(255, 0, 0));
        outtextxy(20, 20, _T("游戏状态: 黑棋超时，白棋获胜"));
    } else if (status == GameStatus::TIMEOUT_WHITE) {
        settextcolor(RGB(255, 0, 0));
        outtextxy(20, 20, _T("游戏状态: 白棋超时，黑棋获胜"));
    } else {
        outtextxy(20, 20, _T("游戏状态: 未开始"));
    }

    // 当前回合
    if (status == GameStatus::ONGOING) {
        if (currentPlayer == StoneColor::BLACK) {
            outtextxy(20, 50, _T("当前回合: 黑棋(●)"));
        } else {
            outtextxy(20, 50, _T("当前回合: 白棋(○)"));
        }
    }

    // 消息
    if (!message.empty()) {
        settextstyle(18, 0, _T("微软雅黑"));
        settextcolor(RGB(255, 0, 0));

        // 转换为宽字符
        int len = MultiByteToWideChar(CP_UTF8, 0, message.c_str(), -1, NULL, 0);
        if (len > 0) {
            wchar_t* wstr = new wchar_t[len];
            MultiByteToWideChar(CP_UTF8, 0, message.c_str(), -1, wstr, len);
            outtextxy(400, 30, wstr);
            delete[] wstr;
        }
    }
}

void GraphicsUI::drawTimer(const Game& game) {
    if (!game.hasTimerEnabled()) {
        return;
    }

    const Timer& playerTimer = game.getPlayerTimer();
    const Timer& aiTimer = game.getAITimer();
    bool isPlayerTurn = game.isPlayerTurn();

    // 计时器显示位置（右侧面板，移到棋盘外）
    int timerX = 700;
    int timerY = 450;
    int timerWidth = 150;
    int timerHeight = 80;

    // 玩家计时器
    {
        int playerRemaining = playerTimer.getRemainingTime();
        bool isPlayerActive = isPlayerTurn;

        // 背景色（当前回合高亮）
        if (isPlayerActive) {
            setfillcolor(RGB(200, 255, 200));  // 浅绿色高亮
        } else {
            setfillcolor(RGB(240, 240, 240));  // 灰色
        }
        setlinecolor(RGB(100, 100, 100));
        fillrectangle(timerX, timerY, timerX + timerWidth, timerY + timerHeight);

        // 标题
        settextstyle(16, 0, _T("微软雅黑"));
        settextcolor(RGB(0, 0, 0));
        outtextxy(timerX + 10, timerY + 10, _T("玩家时间"));

        // 剩余时间（红色预警 < 10秒）
        if (playerRemaining < 10) {
            settextcolor(RGB(255, 0, 0));  // 红色预警
        } else {
            settextcolor(RGB(0, 0, 0));
        }
        settextstyle(24, 0, _T("微软雅黑"));

        wchar_t timeStr[32];
        swprintf(timeStr, 32, L"%d 秒", playerRemaining);
        outtextxy(timerX + 20, timerY + 40, timeStr);
    }

    // AI计时器
    {
        int aiRemaining = aiTimer.getRemainingTime();
        bool isAIActive = !isPlayerTurn;

        // 背景色（当前回合高亮）
        if (isAIActive) {
            setfillcolor(RGB(200, 255, 200));  // 浅绿色高亮
        } else {
            setfillcolor(RGB(240, 240, 240));  // 灰色
        }
        setlinecolor(RGB(100, 100, 100));
        fillrectangle(timerX, timerY + timerHeight + 10,
                      timerX + timerWidth, timerY + 2 * timerHeight + 10);

        // 标题
        settextstyle(16, 0, _T("微软雅黑"));
        settextcolor(RGB(0, 0, 0));
        outtextxy(timerX + 10, timerY + timerHeight + 20, _T("AI时间"));

        // 剩余时间（红色预警 < 10秒）
        if (aiRemaining < 10) {
            settextcolor(RGB(255, 0, 0));  // 红色预警
        } else {
            settextcolor(RGB(0, 0, 0));
        }
        settextstyle(24, 0, _T("微软雅黑"));

        wchar_t timeStr[32];
        swprintf(timeStr, 32, L"%d 秒", aiRemaining);
        outtextxy(timerX + 20, timerY + timerHeight + 50, timeStr);
    }
}

void GraphicsUI::drawButton(int x, int y, int width, int height,
                            const std::string& text, bool pressed) {
    // 按钮背景
    if (pressed) {
        setfillcolor(RGB(180, 180, 180));
    } else {
        setfillcolor(RGB(200, 200, 200));
    }

    setlinecolor(RGB(100, 100, 100));
    fillrectangle(x, y, x + width, y + height);

    // 按钮文字
    settextcolor(RGB(0, 0, 0));
    settextstyle(18, 0, _T("微软雅黑"));

    // 转换文本
    int len = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, NULL, 0);
    if (len > 0) {
        wchar_t* wtext = new wchar_t[len];
        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wtext, len);

        int textWidth = textwidth(wtext);
        int textHeight = textheight(wtext);
        outtextxy(x + (width - textWidth) / 2, y + (height - textHeight) / 2, wtext);

        delete[] wtext;
    }
}

void GraphicsUI::drawWinningLine(const std::vector<Position>& winningLine) {
    if (winningLine.size() < 2) {
        return;
    }

    setlinecolor(RGB(255, 0, 0));
    setlinestyle(PS_SOLID, 4);

    int x1, y1, x2, y2;
    boardToScreen(winningLine[0].row, winningLine[0].col, x1, y1);
    boardToScreen(winningLine[4].row, winningLine[4].col, x2, y2);

    line(x1, y1, x2, y2);
}

// ============================================================================
// 坐标转换
// ============================================================================

void GraphicsUI::boardToScreen(int row, int col, int& x, int& y) const {
    x = boardOffsetX_ + col * cellSize_;
    y = boardOffsetY_ + row * cellSize_;
}

bool GraphicsUI::screenToBoard(int x, int y, int& row, int& col) const {
    // 检查是否在棋盘范围内
    if (x < boardOffsetX_ - cellSize_ / 2 || x > boardOffsetX_ + (BOARD_SIZE - 1) * cellSize_ + cellSize_ / 2) {
        return false;
    }
    if (y < boardOffsetY_ - cellSize_ / 2 || y > boardOffsetY_ + (BOARD_SIZE - 1) * cellSize_ + cellSize_ / 2) {
        return false;
    }

    // 转换为棋盘坐标
    col = (x - boardOffsetX_ + cellSize_ / 2) / cellSize_;
    row = (y - boardOffsetY_ + cellSize_ / 2) / cellSize_;

    // 范围检查
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return false;
    }

    return true;
}

bool GraphicsUI::isInButton(int mouseX, int mouseY, int btnX, int btnY,
                            int btnWidth, int btnHeight) const {
    return mouseX >= btnX && mouseX <= btnX + btnWidth &&
           mouseY >= btnY && mouseY <= btnY + btnHeight;
}

// ============================================================================
// 动画效果
// ============================================================================

void GraphicsUI::playPlacementAnimation(const Game& game, int row, int col, StoneColor color) {
    if (!initialized_) {
        return;
    }

    const Board& board = game.getBoard();
    const int animationDurationMs = 100;  // 优化：动画时长从200ms降到100ms
    const int frameIntervalMs = 20;       // 每帧20ms（约50fps，减少重绘次数）
    const int totalFrames = animationDurationMs / frameIntervalMs;

    auto startTime = std::chrono::steady_clock::now();

    for (int frame = 0; frame < totalFrames; ++frame) {
        auto frameStart = std::chrono::steady_clock::now();

        // 计算当前帧的进度 (0.0 -> 1.0)
        double progress = static_cast<double>(frame) / totalFrames;

        // 缓动函数：easeOutCubic，让动画结尾更自然
        double easedProgress = 1.0 - std::pow(1.0 - progress, 3.0);

        // 缩放：从30%到100%
        double scale = 0.3 + easedProgress * 0.7;

        // 透明度：从50到255
        int alpha = static_cast<int>(50 + easedProgress * 205);

        // 重绘完整界面
        cleardevice();
        drawBoard();

        // 绘制所有已存在的棋子（除了当前动画的棋子）
        for (int r = 0; r < BOARD_SIZE; ++r) {
            for (int c = 0; c < BOARD_SIZE; ++c) {
                if (r == row && c == col) {
                    continue;  // 跳过当前动画的棋子
                }
                StoneColor stoneColor = board.get(r, c);
                if (stoneColor != StoneColor::EMPTY) {
                    drawStone(r, c, stoneColor, false);
                }
            }
        }

        // 绘制动画中的棋子（带缩放和淡入效果）
        drawStone(row, col, color, false, scale, alpha);

        // 绘制状态栏和计时器
        GameStatus status = game.getStatus();
        StoneColor currentPlayer = game.getCurrentPlayer();
        drawStatusBar(status, currentPlayer, "");
        if (game.hasTimerEnabled()) {
            drawTimer(game);
        }

        // 刷新显示
        FlushBatchDraw();

        // 控制帧率
        auto frameEnd = std::chrono::steady_clock::now();
        int elapsed = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(frameEnd - frameStart).count()
        );
        int sleepTime = frameIntervalMs - elapsed;
        if (sleepTime > 0) {
            Sleep(sleepTime);
        }
    }

    // 动画结束，渲染最终完整状态
    render(game);
}

} // namespace gomoku
