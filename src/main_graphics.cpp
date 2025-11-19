/**
 * @file main_graphics.cpp
 * @brief 五子棋AI对战系统 - 图形界面主程序
 */

#include "game.h"
#include "ui_graphics.h"
#include <iostream>
#include <exception>

using namespace gomoku;

/**
 * @brief 主游戏循环（图形版本）
 */
bool gameLoopGraphics(Game& game, GraphicsUI& ui) {
    const Board& board = game.getBoard();
    GameStatus status = game.getStatus();

    // 渲染界面
    ui.render(board, status, game.getCurrentPlayer());

    // 检查游戏是否结束
    if (status == GameStatus::BLACK_WIN ||
        status == GameStatus::WHITE_WIN ||
        status == GameStatus::DRAW) {
        WinResult result = board.checkWin();
        ui.showWinner(result);
        ui.waitForInput();
        return false;
    }

    // 获取用户输入
    int row, col;
    std::string command;

    bool isClick = ui.getUserClick(row, col, command);

    if (isClick) {
        // 显示玩家落子位置
        std::string msg = "玩家落子: (" + std::to_string(row) + ", " + std::to_string(col) + ")";
        ui.render(board, status, game.getCurrentPlayer(), msg);
        Sleep(200);

        // 玩家落子（内部会自动触发AI落子）
        if (!game.playerMove(row, col)) {
            ui.render(board, status, game.getCurrentPlayer(), "落子失败！位置无效或已被占据");
            Sleep(1500);
        } else {
            // 玩家落子成功，AI正在思考中...
            // 注意：game.playerMove() 已经包含了AI的落子
            ui.render(board, status, game.getCurrentPlayer(), "AI已落子");
            Sleep(500);
        }
    } else {
        // 处理命令
        if (command == "quit") {
            return false;
        } else if (command == "undo") {
            if (game.canUndo()) {
                game.undo();
                ui.render(board, status, game.getCurrentPlayer(), "已悔棋");
                Sleep(500);
            } else {
                ui.render(board, status, game.getCurrentPlayer(), "无法悔棋");
                Sleep(1000);
            }
        } else if (command == "history") {
            // TODO: 显示历史记录窗口
            ui.render(board, status, game.getCurrentPlayer(), "历史记录功能");
            Sleep(1000);
        } else if (command == "new") {
            return false;
        }
    }

    return true;
}

/**
 * @brief 主函数
 */
int main(int argc, char* argv[]) {
    // 标记未使用的参数
    (void)argc;
    (void)argv;

    try {
        GraphicsUI ui;

        // 初始化图形界面
        if (!ui.initialize()) {
            std::cerr << "图形界面初始化失败！\n";
            return 1;
        }

        // 显示欢迎界面
        if (!ui.showWelcome()) {
            ui.close();
            return 0;
        }

        Game game;
        bool continueProgram = true;

        while (continueProgram) {
            // 显示游戏配置界面
            GameConfig config;
            if (!ui.showGameConfig(config)) {
                break;
            }

            // 开始新游戏
            game.startNewGame(config);

            // 游戏循环
            bool continueGame = true;
            while (continueGame) {
                try {
                    continueGame = gameLoopGraphics(game, ui);
                } catch (const std::exception& e) {
                    std::cerr << "游戏错误: " << e.what() << "\n";
                    break;
                }
            }

            // 继续或退出
            // 这里可以添加一个对话框询问是否再来一局
        }

        ui.close();
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "致命错误: " << e.what() << "\n";
        return 1;
    }
}
