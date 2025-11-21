/**
 * @file main_graphics.cpp
 * @brief 五子棋AI对战系统 - 图形界面主程序
 */

#include "game.h"
#include "ui_graphics.h"
#include <iostream>
#include <exception>
#include <thread>
#include <atomic>
#include <chrono>

using namespace gomoku;

/**
 * @brief 主游戏循环（图形版本）
 */
bool gameLoopGraphics(Game& game, GraphicsUI& ui) {
    // 检查超时（如果启用计时器）
    game.checkTimeout();

    GameStatus status = game.getStatus();

    // 检查游戏是否结束
    if (status == GameStatus::BLACK_WIN ||
        status == GameStatus::WHITE_WIN ||
        status == GameStatus::DRAW ||
        status == GameStatus::TIMEOUT_BLACK ||
        status == GameStatus::TIMEOUT_WHITE) {
        const Board& board = game.getBoard();
        WinResult result = board.checkWin();
        ui.showWinner(result);
        ui.waitForInput();
        return false;
    }

    // 检查是否发生了超时自动落子
    if (game.wasLastMoveAutoTimeout()) {
        ui.render(game, "超时！系统自动落子");
        Sleep(1500);  // 显示提示1.5秒
    } else {
        // 渲染当前状态（只渲染一次，避免闪烁）
        ui.render(game);
    }

    // 如果是玩家回合，启动AI预计算（在后台计算，万一超时可立即使用）
    if (game.isPlayerTurn()) {
        game.startPrecomputeForPlayer();
    }

    // 获取用户输入（内部已有循环，会阻塞直到用户操作，并定期更新计时器）
    int row, col;
    std::string command;
    bool isClick = ui.getUserClick(game, row, col, command);

    if (isClick) {
        // 取消预计算（玩家正常落子）
        game.cancelPrecompute();

        // 获取游戏配置（在这里声明一次，供整个if块使用）
        const GameConfig& config = game.getConfig();

        // 玩家落子（不触发AI）
        if (!game.playerMoveOnly(row, col)) {
            ui.render(game, "落子失败！位置无效或已被占据");
            Sleep(1000);
            return true;
        }

        // 播放玩家落子动画
        ui.playPlacementAnimation(game, row, col, config.playerColor);

        // 如果游戏继续且轮到AI，显示思考提示并让AI落子
        if (game.getStatus() == GameStatus::ONGOING && game.isAITurn()) {
            ui.showThinking(true);

            // AI落子（异步计算，同时更新UI）
            // 创建棋盘副本供AI线程使用（避免线程安全问题）
            Board boardCopy = game.getBoard().clone();
            std::atomic<bool> aiFinished(false);
            Move aiMove;

            // 启动AI计算线程（使用棋盘副本）
            std::thread aiThread([&boardCopy, &aiMove, &aiFinished, &game]() {
                aiMove = game.getAIMove();
                aiFinished = true;
            });

            // 等待AI完成的同时，持续更新UI以显示倒计时
            auto lastUIUpdate = std::chrono::steady_clock::now();
            const int uiUpdateInterval = 50;  // 每50ms更新一次UI（每秒20帧）

            while (!aiFinished) {
                auto now = std::chrono::steady_clock::now();
                int elapsed = static_cast<int>(
                    std::chrono::duration_cast<std::chrono::milliseconds>(now - lastUIUpdate).count()
                );

                if (elapsed >= uiUpdateInterval) {
                    ui.render(game);      // 更新UI显示倒计时
                    lastUIUpdate = now;
                }

                Sleep(10);
            }

            // 等待AI线程完成
            aiThread.join();

            // 关闭思考提示
            ui.showThinking(false);

            // AI计算完成，在主线程执行落子并播放动画
            if (aiMove.isValid()) {
                Position pos = aiMove.getPosition();
                const_cast<Game&>(game).makeAIMoveIfNeeded();

                // 播放AI落子动画（AI颜色是玩家颜色的对手）
                StoneColor aiColor = opponent(config.playerColor);
                ui.playPlacementAnimation(game, pos.row, pos.col, aiColor);
            }
        }

        // AI落子完成，将在下次循环渲染最终结果
    } else {
        // 处理命令
        if (command == "quit") {
            return false;
        } else if (command == "undo") {
            if (game.canUndo()) {
                game.undo();
                ui.render(game, "已悔棋");
                Sleep(500);
            } else {
                ui.render(game, "无法悔棋");
                Sleep(1000);
            }
        } else if (command == "history") {
            // TODO: 显示历史记录窗口
            ui.render(game, "历史记录功能");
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
