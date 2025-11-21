/**
 * @file main.cpp
 * @brief 五子棋AI对战系统 - 主程序入口
 */

#include "game.h"
#include "ui_console.h"
#include <iostream>
#include <exception>

using namespace gomoku;

/**
 * @brief 主游戏循环
 * @param game 游戏控制器
 * @param ui 用户界面
 * @return true继续游戏，false退出
 */
bool gameLoop(Game& game, ConsoleUI& ui) {
    // 检查超时（如果启用计时器）
    game.checkTimeout();

    // 显示当前棋盘
    const Board& board = game.getBoard();
    auto lastMove = board.getLastMove();
    Position* highlightPos = lastMove.has_value() ? new Position(lastMove.value()) : nullptr;

    ui.clearScreen();
    ui.renderBoard(board, highlightPos);
    ui.displayStatus(game);

    if (highlightPos) {
        delete highlightPos;
        highlightPos = nullptr;
    }

    // 检查游戏是否结束
    GameStatus status = game.getStatus();
    if (status == GameStatus::BLACK_WIN || status == GameStatus::WHITE_WIN ||
        status == GameStatus::DRAW || status == GameStatus::TIMEOUT_BLACK ||
        status == GameStatus::TIMEOUT_WHITE) {
        WinResult result = board.checkWin();
        ui.displayWinner(result);

        // 显示超时信息
        if (status == GameStatus::TIMEOUT_BLACK) {
            std::cout << "\n黑棋超时，白棋获胜！\n";
        } else if (status == GameStatus::TIMEOUT_WHITE) {
            std::cout << "\n白棋超时，黑棋获胜！\n";
        }

        return false;
    }

    // 获取用户输入
    int row, col;
    std::string command;

    bool isCoordinate = ui.getUserMove(row, col, command);

    if (isCoordinate) {
        // 尝试落子
        if (!game.playerMove(row, col)) {
            ui.displayError("落子失败！位置无效或已被占据。");
        }
    } else {
        // 处理命令
        if (command == "quit") {
            std::cout << "\n感谢游玩！再见！\n";
            return false;
        } else if (command == "undo") {
            if (game.canUndo()) {
                if (game.undo()) {
                    std::cout << "\n已悔棋（撤销玩家和AI各一步）\n";
                } else {
                    ui.displayError("悔棋失败");
                }
            } else {
                ui.displayError("无法悔棋，至少需要两步棋");
            }
        } else if (command == "history") {
            ui.displayHistory(board);
            std::cout << "\n按回车键继续...";
            std::cin.get();
        } else if (command == "new") {
            return false;  // 退出当前游戏循环，重新开始
        } else if (command == "help") {
            ui.displayHelp();
            std::cout << "\n按回车键继续...";
            std::cin.get();
        } else if (command == "invalid") {
            ui.displayError("无效的输入格式，请输入 '行 列' 或命令（help查看帮助）");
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
        ConsoleUI ui;
        Game game;

        // 显示欢迎信息
        ui.clearScreen();
        ui.displayWelcome();
        ui.displayHelp();

        bool continueProgram = true;

        while (continueProgram) {
            // 获取游戏配置
            GameConfig config;

            // 选择颜色
            config.playerColor = ui.getColorSelection();

            // 选择难度
            config.aiDifficulty = ui.getDifficultySelection();

            // 设置最大思考时间
            config.maxTimePerMove = DEFAULT_MAX_TIME_MS;

            // 开始新游戏
            game.startNewGame(config);

            std::cout << "\n游戏开始！\n";
            if (config.playerColor == StoneColor::WHITE) {
                std::cout << "您选择了白棋，AI先手...\n";
                std::cout << "按回车键继续...";
                std::cin.get();
            }

            // 游戏循环
            bool continueGame = true;
            while (continueGame) {
                try {
                    continueGame = gameLoop(game, ui);
                } catch (const std::exception& e) {
                    ui.displayError(std::string("游戏错误: ") + e.what());
                    std::cout << "按回车键继续...";
                    std::cin.get();
                    break;
                }
            }

            // 询问是否再来一局
            std::cout << "\n是否再来一局? (y/n): ";
            std::string answer;
            std::getline(std::cin, answer);

            if (answer.empty() || (answer[0] != 'y' && answer[0] != 'Y')) {
                continueProgram = false;
            }
        }

        std::cout << "\n感谢游玩！再见！\n\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "\n致命错误: " << e.what() << "\n";
        std::cerr << "程序异常退出。\n";
        return 1;
    } catch (...) {
        std::cerr << "\n未知错误发生！\n";
        std::cerr << "程序异常退出。\n";
        return 1;
    }
}
