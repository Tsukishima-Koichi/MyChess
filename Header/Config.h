#pragma once
#include <string>

// Window and Layout Configuration
const float CELL_SIZE = 100.0f;
const int BOARD_SIZE = 8;
const float PANEL_WIDTH = 400.0f; // Width of the right control panel
const int WINDOW_WIDTH = (int)(CELL_SIZE * BOARD_SIZE + PANEL_WIDTH);
const int WINDOW_HEIGHT = (int)(CELL_SIZE * BOARD_SIZE);

// Path Configuration
const std::string PATH_BOARD = "Source/board/blue.png";
const std::string PATH_PIECE_ROOT = "Source/piece/mpchess/";
const std::string PATH_SOUND_MOVE = "Source/sound/standard/Move.ogg";
const std::string PATH_SOUND_CAPTURE = "Source/sound/standard/Capture.ogg";

// [UPDATED] Font path for Times New Roman
const std::string PATH_FONT = "Source/fonts/times.ttf";