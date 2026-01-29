#pragma once
#include <string>

// 窗口与布局配置
static const float CELL_SIZE = 100.0f;
static const int BOARD_SIZE = 8;
static const float PANEL_WIDTH = 400.0f;
static const int WINDOW_WIDTH = (int)(CELL_SIZE * BOARD_SIZE + PANEL_WIDTH);
static const int WINDOW_HEIGHT = (int)(CELL_SIZE * BOARD_SIZE);

// 路径配置
static const std::string PATH_BOARD = "Source/board/blue.png";
static const std::string PATH_PIECE_ROOT = "Source/piece/mpchess/";
static const std::string PATH_SOUND_MOVE = "Source/sound/standard/Move.ogg";
static const std::string PATH_SOUND_CAPTURE = "Source/sound/standard/Capture.ogg";

// 字体路径
static const std::string PATH_FONT = "Source/fonts/times.ttf";

// [新增] 图标路径
static const std::string PATH_ICON = "Source/lichess-box-1024.png";