#pragma once
#include <SFML/Graphics.hpp>
#include "History.h"
#include "Rules.h" 
#include <optional>
#include <vector>
#include <string>

enum class GameStatus { Playing, Promoting, WhiteWins, BlackWins, Stalemate };

class Board {
public:
    Board();

    int grid[8][8];
    bool isWhiteTurn;
    GameStatus status;
    History history;

    bool wKingMoved = false;
    bool bKingMoved = false;
    bool wRookLMoved = false;
    bool wRookRMoved = false;
    bool bRookLMoved = false;
    bool bRookRMoved = false;

    sf::Vector2i promotionStart;
    sf::Vector2i promotionEnd;

    int getPieceAt(int x, int y) const;
    std::optional<MoveRecord> getLastMove() const;
    bool hasKingMoved(bool white) const;
    bool hasRookMoved(bool white, bool right) const;

    // [ÐÞ¸´ C3861] ÉùÃ÷ findKing
    sf::Vector2i findKing(bool isWhite) const;

    void reset();
    void rebuild();

    std::vector<sf::Vector2i> getValidMoves(sf::Vector2i start);
    bool tryMove(sf::Vector2i start, sf::Vector2i end);
    void finalizePromotion(int pieceCode);

    void stepForward() { history.stepForward(); rebuild(); }
    void stepBackward() { history.stepBackward(); rebuild(); }

private:
    void applyMoveInternal(const MoveRecord& move);
    std::string generateSAN(sf::Vector2i start, sf::Vector2i end, int piece, bool capture, bool isCastleS, bool isCastleL);
};