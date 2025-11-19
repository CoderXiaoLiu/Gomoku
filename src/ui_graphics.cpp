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
      boardOffsetX_(100),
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

    initialized_ = true;
    return true;
}

void GraphicsUI::close() {
    if (initialized_) {
        closegraph();
        initialized_ = false;
    }
}

// ============================================================================
// 显示方法
// ============================================================================

void GraphicsUI::render(const Board& board, GameStatus status,
                        StoneColor currentPlayer, const std::string& message) {
    if (!initialized_) {
        return;
    }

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

    // 绘制按钮
    drawButton(650, 200, 120, 40, "悔棋(U)");
    drawButton(650, 260, 120, 40, "新游戏(N)");
    drawButton(650, 320, 120, 40, "历史(H)");
    drawButton(650, 380, 120, 40, "退出(Q)");

    // AI思考提示
    if (showThinking_) {
        setfillcolor(RGB(255, 255, 200));
        fillrectangle(650, 500, 770, 540);
        settextcolor(RGB(255, 0, 0));
        settextstyle(18, 0, _T("微软雅黑"));
        outtextxy(660, 510, _T("AI思考中..."));
    }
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
    outtextxy(320, 340, _T("v1.0.0"));

    // 开始按钮
    drawButton(300, 400, 200, 50, "开始游戏");

    // 退出按钮
    drawButton(300, 470, 200, 50, "退出");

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
    outtextxy(200, 200, _T("选择您的棋子颜色:"));
    drawButton(200, 250, 150, 40, "黑棋(先手)");
    drawButton(400, 250, 150, 40, "白棋(后手)");

    // 难度选择
    outtextxy(200, 350, _T("选择AI难度:"));
    drawButton(200, 400, 120, 40, "初级");
    drawButton(350, 400, 120, 40, "中级");
    drawButton(500, 400, 120, 40, "高级");

    // 确认按钮
    drawButton(300, 500, 200, 50, "确认");

    // 默认值
    StoneColor selectedColor = StoneColor::BLACK;
    Difficulty selectedDifficulty = Difficulty::INTERMEDIATE;

    // 等待用户选择
    while (true) {
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();
            if (msg.uMsg == WM_LBUTTONDOWN) {
                // 颜色选择
                if (isInButton(msg.x, msg.y, 200, 250, 150, 40)) {
                    selectedColor = StoneColor::BLACK;
                    drawButton(200, 250, 150, 40, "黑棋(先手)", true);
                } else if (isInButton(msg.x, msg.y, 400, 250, 150, 40)) {
                    selectedColor = StoneColor::WHITE;
                    drawButton(400, 250, 150, 40, "白棋(后手)", true);
                }
                // 难度选择
                else if (isInButton(msg.x, msg.y, 200, 400, 120, 40)) {
                    selectedDifficulty = Difficulty::BEGINNER;
                    drawButton(200, 400, 120, 40, "初级", true);
                } else if (isInButton(msg.x, msg.y, 350, 400, 120, 40)) {
                    selectedDifficulty = Difficulty::INTERMEDIATE;
                    drawButton(350, 400, 120, 40, "中级", true);
                } else if (isInButton(msg.x, msg.y, 500, 400, 120, 40)) {
                    selectedDifficulty = Difficulty::ADVANCED;
                    drawButton(500, 400, 120, 40, "高级", true);
                }
                // 确认按钮
                else if (isInButton(msg.x, msg.y, 300, 500, 200, 50)) {
                    config.playerColor = selectedColor;
                    config.aiDifficulty = selectedDifficulty;
                    config.maxTimePerMove = DEFAULT_MAX_TIME_MS;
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
}

void GraphicsUI::showThinking(bool show) {
    showThinking_ = show;
}

// ============================================================================
// 输入方法
// ============================================================================

bool GraphicsUI::getUserClick(int& row, int& col, std::string& command) {
    if (!initialized_) {
        return false;
    }

    while (true) {
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();

            if (msg.uMsg == WM_LBUTTONDOWN) {
                // 检查按钮
                if (isInButton(msg.x, msg.y, 650, 200, 120, 40)) {
                    command = "undo";
                    return false;
                } else if (isInButton(msg.x, msg.y, 650, 260, 120, 40)) {
                    command = "new";
                    return false;
                } else if (isInButton(msg.x, msg.y, 650, 320, 120, 40)) {
                    command = "history";
                    return false;
                } else if (isInButton(msg.x, msg.y, 650, 380, 120, 40)) {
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

void GraphicsUI::drawStone(int row, int col, StoneColor color, bool highlight) {
    int x, y;
    boardToScreen(row, col, x, y);

    if (color == StoneColor::BLACK) {
        // 黑棋：黑色实心圆
        setfillcolor(RGB(20, 20, 20));
        setlinecolor(RGB(0, 0, 0));
        fillcircle(x, y, stoneRadius_);

        // 高光效果
        setfillcolor(RGB(80, 80, 80));
        fillcircle(x - 5, y - 5, 5);

    } else if (color == StoneColor::WHITE) {
        // 白棋：白色实心圆
        setfillcolor(RGB(250, 250, 250));
        setlinecolor(RGB(0, 0, 0));
        fillcircle(x, y, stoneRadius_);

        // 高光效果
        setfillcolor(RGB(255, 255, 255));
        fillcircle(x - 5, y - 5, 5);
    }

    // 高亮标记
    if (highlight) {
        setlinecolor(RGB(255, 0, 0));
        setlinestyle(PS_SOLID, 3);
        circle(x, y, stoneRadius_ + 3);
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

} // namespace gomoku
