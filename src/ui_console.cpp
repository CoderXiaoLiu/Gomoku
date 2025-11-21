/**
 * @file ui_console.cpp
 * @brief 五子棋AI对战系统 - 控制台UI实现
 */

#include "ui_console.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cctype>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <cstdlib>
#endif

namespace gomoku {

// ============================================================================
// 构造函数
// ============================================================================

ConsoleUI::ConsoleUI() {
}

// ============================================================================
// 显示方法
// ============================================================================

void ConsoleUI::renderBoard(const Board& board, const Position* highlightPos) const {
    std::cout << "\n";

    // 显示列号
    std::cout << "    ";
    for (int col = 0; col < BOARD_SIZE; ++col) {
        std::cout << std::setw(2) << col << " ";
    }
    std::cout << "\n";

    // 显示上边框
    std::cout << "   +";
    for (int col = 0; col < BOARD_SIZE; ++col) {
        std::cout << "---";
    }
    std::cout << "+\n";

    // 显示每一行
    for (int row = 0; row < BOARD_SIZE; ++row) {
        // 行号
        std::cout << std::setw(2) << row << " |";

        // 每个格子
        for (int col = 0; col < BOARD_SIZE; ++col) {
            StoneColor color = board.get(row, col);
            char stoneChar = getStoneChar(color);

            // 高亮最后一步
            if (highlightPos && highlightPos->row == row && highlightPos->col == col) {
                std::cout << "[" << stoneChar << "]";
            } else {
                std::cout << " " << stoneChar << " ";
            }
        }

        std::cout << "|\n";
    }

    // 显示下边框
    std::cout << "   +";
    for (int col = 0; col < BOARD_SIZE; ++col) {
        std::cout << "---";
    }
    std::cout << "+\n";
}

void ConsoleUI::displayStatus(const Game& game) const {
    GameStatus status = game.getStatus();
    StoneColor currentPlayer = game.getCurrentPlayer();

    std::cout << "\n";
    std::cout << "========================================\n";
    std::cout << "游戏状态: " << toString(status) << "\n";

    if (status == GameStatus::ONGOING) {
        std::cout << "当前回合: " << toString(currentPlayer);
        if (currentPlayer == StoneColor::BLACK) {
            std::cout << " (黑棋/●)";
        } else {
            std::cout << " (白棋/○)";
        }
        std::cout << "\n";

        // 显示计时器信息（如果启用）
        if (game.hasTimerEnabled()) {
            const Timer& playerTimer = game.getPlayerTimer();
            const Timer& aiTimer = game.getAITimer();

            std::cout << "----------------------------------------\n";
            std::cout << "玩家剩余时间: " << playerTimer.getRemainingTime() << "秒";
            if (game.isPlayerTurn()) {
                std::cout << " [当前回合]";
            }
            std::cout << "\n";

            std::cout << "AI剩余时间: " << aiTimer.getRemainingTime() << "秒";
            if (game.isAITurn()) {
                std::cout << " [当前回合]";
            }
            std::cout << "\n";
        }
    }

    std::cout << "========================================\n";
}

void ConsoleUI::displayWinner(const WinResult& result) const {
    std::cout << "\n";
    std::cout << "****************************************\n";
    std::cout << "*                                      *\n";

    if (result.hasWinner) {
        std::cout << "*         " << toString(result.winner) << " 获胜！         *\n";
        std::cout << "*                                      *\n";

        if (!result.winningLine.empty()) {
            std::cout << "*   获胜线: ";
            for (size_t i = 0; i < result.winningLine.size(); ++i) {
                const auto& pos = result.winningLine[i];
                std::cout << "(" << pos.row << "," << pos.col << ")";
                if (i < result.winningLine.size() - 1) {
                    std::cout << "-";
                }
            }
            std::cout << "   *\n";
        }
    } else {
        std::cout << "*           游戏平局！               *\n";
    }

    std::cout << "*                                      *\n";
    std::cout << "****************************************\n";
}

void ConsoleUI::displayThinking(int thinkingTimeMs) const {
    std::cout << "\nAI正在思考";

    // 简单的思考动画
    for (int i = 0; i < 3; ++i) {
        std::cout << ".";
        std::cout.flush();
    }

    std::cout << " (用时: " << thinkingTimeMs << "ms)\n";
}

void ConsoleUI::displayHistory(const Board& board) const {
    const auto& history = board.getHistory();

    std::cout << "\n";
    std::cout << "========== 落子历史 ==========\n";

    if (history.empty()) {
        std::cout << "  还没有落子记录\n";
    } else {
        std::cout << "  序号 | 玩家  | 位置\n";
        std::cout << "  -----|-------|----------\n";

        for (const auto& move : history) {
            Position pos = move.getPosition();
            std::cout << "  " << std::setw(4) << move.getSequenceNumber() << " | ";
            std::cout << std::setw(5) << toString(move.getPlayer()) << " | ";
            std::cout << "(" << pos.row << ", " << pos.col << ")\n";
        }
    }

    std::cout << "==============================\n";
}

void ConsoleUI::displayWelcome() const {
    std::cout << "\n";
    std::cout << "****************************************\n";
    std::cout << "*                                      *\n";
    std::cout << "*      五子棋AI对战系统 v1.0.0        *\n";
    std::cout << "*      Gomoku AI Battle System         *\n";
    std::cout << "*                                      *\n";
    std::cout << "****************************************\n";
    std::cout << "\n";
}

void ConsoleUI::displayHelp() const {
    std::cout << "\n";
    std::cout << "========== 帮助信息 ==========\n";
    std::cout << "游戏规则:\n";
    std::cout << "  - 在15x15棋盘上对弈\n";
    std::cout << "  - 黑棋先手\n";
    std::cout << "  - 先形成横、竖、斜任意方向五连者获胜\n";
    std::cout << "\n";
    std::cout << "输入格式:\n";
    std::cout << "  <行> <列>   - 落子，例如: 7 7\n";
    std::cout << "  quit 或 q   - 退出游戏\n";
    std::cout << "  undo 或 u   - 悔棋（撤销玩家和AI各一步）\n";
    std::cout << "  history 或 h - 查看落子历史\n";
    std::cout << "  new 或 n    - 开始新游戏\n";
    std::cout << "  help 或 ?   - 显示此帮助\n";
    std::cout << "\n";
    std::cout << "棋子符号:\n";
    std::cout << "  ● - 黑棋\n";
    std::cout << "  ○ - 白棋\n";
    std::cout << "  · - 空位\n";
    std::cout << "  [●] 或 [○] - 最后一步（高亮）\n";
    std::cout << "==============================\n";
}

void ConsoleUI::displayError(const std::string& message) const {
    std::cout << "\n错误: " << message << "\n";
}

// ============================================================================
// 输入方法
// ============================================================================

bool ConsoleUI::getUserMove(int& row, int& col, std::string& command) const {
    std::cout << "\n请输入您的落子 (行 列) 或命令 (help/quit/undo/history): ";

    std::string input;
    std::getline(std::cin, input);

    // 去除前后空格
    size_t start = input.find_first_not_of(" \t\r\n");
    size_t end = input.find_last_not_of(" \t\r\n");

    if (start == std::string::npos) {
        command = "";
        return false;
    }

    input = input.substr(start, end - start + 1);

    // 检查是否是命令
    std::string lowerInput = input;
    for (char& c : lowerInput) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }

    if (lowerInput == "quit" || lowerInput == "q") {
        command = "quit";
        return false;
    } else if (lowerInput == "undo" || lowerInput == "u") {
        command = "undo";
        return false;
    } else if (lowerInput == "history" || lowerInput == "h") {
        command = "history";
        return false;
    } else if (lowerInput == "new" || lowerInput == "n") {
        command = "new";
        return false;
    } else if (lowerInput == "help" || lowerInput == "?") {
        command = "help";
        return false;
    }

    // 尝试解析坐标
    std::istringstream iss(input);
    if (iss >> row >> col) {
        return true;
    }

    // 无效输入
    command = "invalid";
    return false;
}

StoneColor ConsoleUI::getColorSelection() const {
    std::cout << "\n请选择您的棋子颜色:\n";
    std::cout << "  1 - 黑棋 (●) 先手\n";
    std::cout << "  2 - 白棋 (○) 后手\n";
    std::cout << "请输入 (1/2): ";

    int choice;
    std::cin >> choice;
    std::cin.ignore(10000, '\n');  // 清除输入缓冲

    if (choice == 2) {
        return StoneColor::WHITE;
    } else {
        return StoneColor::BLACK;
    }
}

Difficulty ConsoleUI::getDifficultySelection() const {
    std::cout << "\n请选择AI难度:\n";
    std::cout << "  1 - 初级 (Beginner)   - 贪心算法\n";
    std::cout << "  2 - 中级 (Intermediate) - Minimax深度3\n";
    std::cout << "  3 - 高级 (Advanced)    - 迭代加深深度5\n";
    std::cout << "请输入 (1/2/3): ";

    int choice;
    std::cin >> choice;
    std::cin.ignore(10000, '\n');  // 清除输入缓冲

    switch (choice) {
        case 1:
            return Difficulty::BEGINNER;
        case 3:
            return Difficulty::ADVANCED;
        default:
            return Difficulty::INTERMEDIATE;
    }
}

void ConsoleUI::clearScreen() const {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// ============================================================================
// 私有辅助方法
// ============================================================================

char ConsoleUI::getStoneChar(StoneColor color) const {
    switch (color) {
        case StoneColor::BLACK:
            return 'O';  // 使用O代表黑棋（●）
        case StoneColor::WHITE:
            return 'X';  // 使用X代表白棋（○）
        case StoneColor::EMPTY:
        default:
            return '.';  // 使用.代表空位（·）
    }
}

void ConsoleUI::pause() const {
    std::cout << "\n按回车键继续...";
    std::cin.ignore(10000, '\n');
}

} // namespace gomoku
