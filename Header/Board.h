#pragma once
#include <SFML/System/Vector2.hpp>
#include <vector>
#include <string>
#include <optional>

enum class GameStatus {
    Playing,
    WhiteWins,
    BlackWins,
    Stalemate
};

struct MoveRecord {
    sf::Vector2i start;
    sf::Vector2i end;
    int pieceMoved;
    int pieceCaptured;
    std::string notation;
};

class Board {
public:
    Board();

    int getPieceAt(int x, int y) const;
    bool isWhiteTurn() const { return m_isWhiteTurn; }
    GameStatus getStatus() const { return m_status; }

    std::vector<sf::Vector2i> getValidMoves(sf::Vector2i start);
    bool tryMove(sf::Vector2i start, sf::Vector2i end);

    // Undo / Redo
    void undo();
    void redo();
    bool canUndo() const;
    bool canRedo() const;

    const std::vector<MoveRecord>& getHistory() const { return m_history; }
    int getCurrentMoveIndex() const { return m_currentMoveIndex; }

    sf::Vector2i findKing(bool isWhite);
    bool isInCheck(bool isWhite);

private:
    int m_grid[8][8];
    bool m_isWhiteTurn;
    GameStatus m_status;

    std::vector<MoveRecord> m_history;
    int m_currentMoveIndex;

    bool isValidGeometry(sf::Vector2i start, sf::Vector2i end);
    bool isPathClear(sf::Vector2i start, sf::Vector2i end);
    void updateGameStatus();
    std::string generateNotation(sf::Vector2i start, sf::Vector2i end, int piece);
    bool testMove(sf::Vector2i start, sf::Vector2i end);
};