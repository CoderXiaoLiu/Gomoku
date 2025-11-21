/**
 * @file ui_graphics.h
 * @brief 五子棋AI对战系统 - EasyX图形界面
 * @version 1.0.0
 * @date 2025-11-19
 *
 * 使用EasyX图形库的用户界面
 */

#ifndef GOMOKU_UI_GRAPHICS_H
#define GOMOKU_UI_GRAPHICS_H

#define NOMINMAX  // 防止Windows min/max宏与std::numeric_limits冲突

// 禁用EasyX头文件中的C4201警告
#pragma warning(push)
#pragma warning(disable: 4201)

#include "types.h"
#include "board.h"
#include "game.h"
#include <graphics.h>  // EasyX图形库
#include <string>

#pragma warning(pop)

namespace gomoku {

/**
 * @brief EasyX图形用户界面
 *
 * 提供图形化界面，支持鼠标点击落子
 */
class GraphicsUI {
public:
    // ========================================================================
    // 构造函数
    // ========================================================================

    /**
     * @brief 构造函数
     * @param windowWidth 窗口宽度（像素）
     * @param windowHeight 窗口高度（像素）
     */
    GraphicsUI(int windowWidth = 900, int windowHeight = 850);

    /**
     * @brief 析构函数
     */
    ~GraphicsUI();

    // ========================================================================
    // 初始化
    // ========================================================================

    /**
     * @brief 初始化图形窗口
     * @return true如果初始化成功
     */
    bool initialize();

    /**
     * @brief 关闭图形窗口
     */
    void close();

    // ========================================================================
    // 显示方法
    // ========================================================================

    /**
     * @brief 渲染完整界面
     * @param game 游戏引用（用于获取棋盘、状态和计时器）
     * @param message 状态消息
     */
    void render(const Game& game, const std::string& message = "");

    /**
     * @brief 显示欢迎界面
     * @return true如果用户选择开始游戏
     */
    bool showWelcome();

    /**
     * @brief 显示游戏配置界面
     * @param config 输出参数：游戏配置
     * @return true如果用户确认配置
     */
    bool showGameConfig(GameConfig& config);

    /**
     * @brief 显示获胜动画
     * @param result 获胜结果
     */
    void showWinner(const WinResult& result);

    /**
     * @brief 显示AI思考提示
     * @param show 是否显示
     */
    void showThinking(bool show);

    /**
     * @brief 播放落子动画
     * @param game 游戏引用（用于绘制完整状态）
     * @param row 行坐标
     * @param col 列坐标
     * @param color 棋子颜色
     *
     * 播放缩放+淡入动画（约200ms），提升落子反馈体验
     */
    void playPlacementAnimation(const Game& game, int row, int col, StoneColor color);

    // ========================================================================
    // 输入方法
    // ========================================================================

    /**
     * @brief 获取用户鼠标点击的棋盘位置
     * @param game 游戏引用（用于实时更新计时器显示）
     * @param row 输出参数：行坐标
     * @param col 输出参数：列坐标
     * @param command 输出参数：按钮命令
     * @return true如果点击了棋盘，false如果点击了按钮
     */
    bool getUserClick(const Game& game, int& row, int& col, std::string& command);

    /**
     * @brief 等待用户按键或鼠标点击
     */
    void waitForInput();

private:
    // ========================================================================
    // 绘制方法
    // ========================================================================

    /**
     * @brief 绘制棋盘背景
     */
    void drawBoard();

    /**
     * @brief 绘制所有棋子
     * @param board 棋盘引用
     */
    void drawStones(const Board& board);

    /**
     * @brief 绘制单个棋子
     * @param row 行坐标
     * @param col 列坐标
     * @param color 棋子颜色
     * @param highlight 是否高亮
     * @param scale 缩放比例 (0.0-1.0)，默认1.0
     * @param alpha 透明度 (0-255)，默认255
     */
    void drawStone(int row, int col, StoneColor color, bool highlight = false,
                   double scale = 1.0, int alpha = 255);

    /**
     * @brief 绘制状态栏
     * @param status 游戏状态
     * @param currentPlayer 当前玩家
     * @param message 消息文本
     */
    void drawStatusBar(GameStatus status, StoneColor currentPlayer,
                       const std::string& message);

    /**
     * @brief 绘制计时器
     * @param game 游戏引用（用于获取计时器信息）
     *
     * 显示双方剩余时间，当前回合高亮，< 10秒红色预警
     */
    void drawTimer(const Game& game);

    /**
     * @brief 绘制按钮
     * @param x 按钮左上角X坐标
     * @param y 按钮左上角Y坐标
     * @param width 按钮宽度
     * @param height 按钮高度
     * @param text 按钮文本
     * @param pressed 是否按下状态
     */
    void drawButton(int x, int y, int width, int height,
                    const std::string& text, bool pressed = false);

    /**
     * @brief 绘制获胜线
     * @param winningLine 获胜位置列表
     */
    void drawWinningLine(const std::vector<Position>& winningLine);

    // ========================================================================
    // 坐标转换
    // ========================================================================

    /**
     * @brief 将棋盘坐标转换为屏幕坐标
     * @param row 行坐标
     * @param col 列坐标
     * @param x 输出参数：屏幕X坐标
     * @param y 输出参数：屏幕Y坐标
     */
    void boardToScreen(int row, int col, int& x, int& y) const;

    /**
     * @brief 将屏幕坐标转换为棋盘坐标
     * @param x 屏幕X坐标
     * @param y 屏幕Y坐标
     * @param row 输出参数：行坐标
     * @param col 输出参数：列坐标
     * @return true如果在棋盘范围内
     */
    bool screenToBoard(int x, int y, int& row, int& col) const;

    /**
     * @brief 检查点击是否在按钮范围内
     * @param mouseX 鼠标X坐标
     * @param mouseY 鼠标Y坐标
     * @param btnX 按钮X坐标
     * @param btnY 按钮Y坐标
     * @param btnWidth 按钮宽度
     * @param btnHeight 按钮高度
     * @return true如果在范围内
     */
    bool isInButton(int mouseX, int mouseY, int btnX, int btnY,
                    int btnWidth, int btnHeight) const;

    // ========================================================================
    // 成员变量
    // ========================================================================

    int windowWidth_;       ///< 窗口宽度
    int windowHeight_;      ///< 窗口高度
    int boardSize_;         ///< 棋盘显示大小（像素）
    int cellSize_;          ///< 单元格大小（像素）
    int margin_;            ///< 边距
    int boardOffsetX_;      ///< 棋盘X偏移
    int boardOffsetY_;      ///< 棋盘Y偏移
    int stoneRadius_;       ///< 棋子半径

    bool initialized_;      ///< 是否已初始化
    bool showThinking_;     ///< 是否显示思考提示
};

} // namespace gomoku

#endif // GOMOKU_UI_GRAPHICS_H
