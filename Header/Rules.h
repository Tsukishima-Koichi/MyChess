#pragma once
#include <SFML/System/Vector2.hpp>
#include <vector>

class Board;

class Rules {
public:
    // 基础几何合法性 (不包含"是否送将"的判断)
    static bool isPseudoLegal(const Board& board, sf::Vector2i start, sf::Vector2i end);

    // 特殊走法检测
    static bool canCastle(const Board& board, sf::Vector2i start, sf::Vector2i end);
    static bool canEnPassant(const Board& board, sf::Vector2i start, sf::Vector2i end);

    // 攻击检测 (用于判断将军、王车易位路径安全)
    static bool isSquareAttacked(const Board& board, sf::Vector2i square, bool byWhite);

    // 辅助
    static bool isPathClear(const Board& board, sf::Vector2i start, sf::Vector2i end);
};