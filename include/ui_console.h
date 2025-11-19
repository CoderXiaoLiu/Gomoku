/**
 * @file ui_console.h
 * @brief 五子棋AI对战系统 - 控制台UI接口
 * @version 1.0.0
 * @date 2025-11-19
 *
 * 定义控制台用户界面
 */

#ifndef GOMOKU_UI_CONSOLE_H
#define GOMOKU_UI_CONSOLE_H

#include "types.h"
#include "board.h"
#include "game.h"
#include <string>
#include <iostream>

namespace gomoku {

/**
 * @brief 控制台用户界面
 *
 * 提供ASCII字符界面，显示棋盘、状态和处理用户输入
 */
class ConsoleUI {
public:
    // ========================================================================
    // 构造函数
    // ========================================================================

    /**
     * @brief 构造函数
     */
    ConsoleUI();

    // ========================================================================
    // 显示方法
    // ========================================================================

    /**
     * @brief 渲染棋盘
     * @param board 棋盘引用
     * @param highlightPos 高亮位置（可选，用于显示最后一步）
     *
     * ASCII显示格式:
     *     0  1  2  3  4  5  6  7  8  9 10 11 12 13 14
     *   ┌──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┐
     *  0│ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │
     *   ├──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┤
     *  1│ · │ ● │ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │ · │
     */
    void renderBoard(const Board& board, const Position* highlightPos = nullptr) const;

    /**
     * @brief 显示游戏状态
     * @param status 游戏状态
     * @param currentPlayer 当前玩家
     */
    void displayStatus(GameStatus status, StoneColor currentPlayer) const;

    /**
     * @brief 显示获胜信息
     * @param result 获胜结果
     */
    void displayWinner(const WinResult& result) const;

    /**
     * @brief 显示AI思考指示器
     * @param thinkingTimeMs AI思考时间（毫秒）
     */
    void displayThinking(int thinkingTimeMs) const;

    /**
     * @brief 显示历史记录
     * @param board 棋盘引用（包含历史）
     */
    void displayHistory(const Board& board) const;

    /**
     * @brief 显示欢迎信息
     */
    void displayWelcome() const;

    /**
     * @brief 显示帮助信息
     */
    void displayHelp() const;

    /**
     * @brief 显示错误消息
     * @param message 错误信息
     */
    void displayError(const std::string& message) const;

    // ========================================================================
    // 输入方法
    // ========================================================================

    /**
     * @brief 获取用户落子输入
     * @param row 输出参数：行坐标
     * @param col 输出参数：列坐标
     * @param command 输出参数：命令（如"quit", "undo", "history"）
     * @return true如果是坐标输入，false如果是命令输入
     *
     * 支持的输入格式:
     * - "7 7" -> (row=7, col=7)
     * - "quit" 或 "q" -> 退出
     * - "undo" 或 "u" -> 悔棋
     * - "history" 或 "h" -> 查看历史
     * - "new" 或 "n" -> 新游戏
     * - "help" 或 "?" -> 帮助
     */
    bool getUserMove(int& row, int& col, std::string& command) const;

    /**
     * @brief 获取玩家颜色选择
     * @return 玩家选择的颜色
     */
    StoneColor getColorSelection() const;

    /**
     * @brief 获取AI难度选择
     * @return 玩家选择的难度
     */
    Difficulty getDifficultySelection() const;

    /**
     * @brief 清屏
     */
    void clearScreen() const;

private:
    // ========================================================================
    // 私有辅助方法
    // ========================================================================

    /**
     * @brief 获取棋子的显示字符
     * @param color 棋子颜色
     * @return 显示字符（●/○/·）
     */
    char getStoneChar(StoneColor color) const;

    /**
     * @brief 暂停等待用户按键
     */
    void pause() const;
};

} // namespace gomoku

#endif // GOMOKU_UI_CONSOLE_H
