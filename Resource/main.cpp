#include <SFML/Graphics.hpp>
#include <iostream>
#include <optional>
#include "Config.h"
#include "ResourceManager.h"
#include "Board.h"
#include "ControlPanel.h"

// Colors
const sf::Color HIGHLIGHT_COLOR = sf::Color(20, 200, 50, 150);
const sf::Color CHECK_COLOR = sf::Color(255, 50, 50, 180);
const sf::Color PROMO_BG_COLOR = sf::Color(200, 200, 200, 230);

int main() {
    sf::RenderWindow window(sf::VideoMode({ (unsigned int)WINDOW_WIDTH, (unsigned int)WINDOW_HEIGHT }), "MyChess - Pro Edition", sf::Style::Default);
    window.setFramerateLimit(60);

    // [新增] 设置窗口图标 (Logo)
    sf::Image icon;
    if (icon.loadFromFile(PATH_ICON)) {
        // SFML 3.0: setIcon(size, pixels)
        window.setIcon(icon.getSize(), icon.getPixelsPtr());
    }
    else {
        std::cerr << "Warning: Could not load icon from " << PATH_ICON << std::endl;
    }

    std::optional<sf::Font> fontOpt;
    try {
        fontOpt.emplace(PATH_FONT);
    }
    catch (...) {
        return -1;
    }
    const sf::Font& font = *fontOpt;

    ResourceManager res;
    Board gameBoard;
    ControlPanel panel(font);

    sf::Vector2i selectedSquare = { -1, -1 };
    std::vector<sf::Vector2i> validMoves;
    sf::RectangleShape highlightRect({ CELL_SIZE, CELL_SIZE });
    sf::CircleShape hintDot(CELL_SIZE / 8.0f);
    hintDot.setFillColor(HIGHLIGHT_COLOR);
    hintDot.setOrigin({ hintDot.getRadius(), hintDot.getRadius() });

    sf::Sprite sBoard(res.getBoardTexture());

    float boardScale = 1.0f;
    float boardOffsetX = 0.0f;
    float boardOffsetY = 0.0f;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();

            if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                sf::FloatRect visibleArea({ 0.f, 0.f }, { static_cast<float>(resized->size.x), static_cast<float>(resized->size.y) });
                window.setView(sf::View(visibleArea));
            }

            if (panel.handleEvent(*event, window, gameBoard)) {
                selectedSquare = { -1, -1 };
                validMoves.clear();
                continue;
            }

            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button == sf::Mouse::Button::Left) {
                    float mx = static_cast<float>(mouse->position.x);
                    float my = static_cast<float>(mouse->position.y);

                    float localX = (mx - boardOffsetX) / boardScale;
                    float localY = (my - boardOffsetY) / boardScale;

                    if (localX >= 0 && localX < CELL_SIZE * 8 && localY >= 0 && localY < CELL_SIZE * 8) {
                        int x = static_cast<int>(localX / CELL_SIZE);
                        int y = static_cast<int>(localY / CELL_SIZE);

                        if (gameBoard.status == GameStatus::Promoting) {
                            int promoX = gameBoard.promotionEnd.x;
                            if (x == promoX) {
                                bool white = gameBoard.isWhiteTurn;
                                int type = 0;
                                if (white) {
                                    if (y == 0) type = 5; else if (y == 1) type = 4;
                                    else if (y == 2) type = 3; else if (y == 3) type = 2;
                                }
                                else {
                                    if (y == 7) type = -5; else if (y == 6) type = -4;
                                    else if (y == 5) type = -3; else if (y == 4) type = -2;
                                }
                                if (type != 0) {
                                    gameBoard.finalizePromotion(type);
                                    res.playSound(false);
                                }
                            }
                        }
                        else {
                            if (selectedSquare.x == -1) {
                                int p = gameBoard.getPieceAt(x, y);
                                if (p != 0 && (p > 0) == gameBoard.isWhiteTurn) {
                                    selectedSquare = { x, y };
                                    validMoves = gameBoard.getValidMoves(selectedSquare);
                                }
                            }
                            else {
                                int target = gameBoard.getPieceAt(x, y);
                                bool self = (target != 0) && ((target > 0) == gameBoard.isWhiteTurn);
                                if (self) {
                                    selectedSquare = { x, y };
                                    validMoves = gameBoard.getValidMoves(selectedSquare);
                                }
                                else {
                                    bool moved = gameBoard.tryMove(selectedSquare, { x, y });
                                    if (moved) {
                                        if (auto last = gameBoard.getLastMove()) res.playSound(last->pieceCaptured != 0);
                                        selectedSquare = { -1, -1 };
                                        validMoves.clear();
                                    }
                                }
                            }
                        }
                    }
                    else {
                        selectedSquare = { -1, -1 };
                        validMoves.clear();
                    }
                }
                else if (mouse->button == sf::Mouse::Button::Right) {
                    selectedSquare = { -1, -1 };
                    validMoves.clear();
                }
            }
        }

        sf::Vector2u winSize = window.getSize();
        float panelW = (winSize.x < 600) ? 300.f : 400.f;
        float boardAreaW = static_cast<float>(winSize.x) - panelW;
        float boardAreaH = static_cast<float>(winSize.y);

        float rawBoardSize = CELL_SIZE * 8;
        float scaleX = boardAreaW / rawBoardSize;
        float scaleY = boardAreaH / rawBoardSize;
        boardScale = std::min(scaleX, scaleY);
        boardScale *= 0.95f;

        boardOffsetX = (boardAreaW - rawBoardSize * boardScale) / 2.0f;
        boardOffsetY = (boardAreaH - rawBoardSize * boardScale) / 2.0f;

        window.clear();

        sf::Vector2u texSize = res.getBoardTexture().getSize();
        if (texSize.x > 0) {
            sBoard.setScale({
                (rawBoardSize / static_cast<float>(texSize.x)) * boardScale,
                (rawBoardSize / static_cast<float>(texSize.y)) * boardScale
                });
            sBoard.setPosition({ boardOffsetX, boardOffsetY });
            window.draw(sBoard);
        }

        auto drawOnBoard = [&](sf::Shape& shape, int x, int y) {
            shape.setScale({ boardScale, boardScale });
            shape.setPosition({
                boardOffsetX + static_cast<float>(x) * CELL_SIZE * boardScale,
                boardOffsetY + static_cast<float>(y) * CELL_SIZE * boardScale
                });
            window.draw(shape);
            };

        if (selectedSquare.x != -1) {
            highlightRect.setFillColor(HIGHLIGHT_COLOR);
            drawOnBoard(highlightRect, selectedSquare.x, selectedSquare.y);

            for (auto& m : validMoves) {
                if (gameBoard.getPieceAt(m.x, m.y) != 0) {
                    highlightRect.setPosition({
                        boardOffsetX + static_cast<float>(m.x) * CELL_SIZE * boardScale,
                        boardOffsetY + static_cast<float>(m.y) * CELL_SIZE * boardScale
                        });
                    highlightRect.setScale({ boardScale, boardScale });
                    window.draw(highlightRect);
                }
                else {
                    hintDot.setPosition({
                        boardOffsetX + (static_cast<float>(m.x) + 0.5f) * CELL_SIZE * boardScale,
                        boardOffsetY + (static_cast<float>(m.y) + 0.5f) * CELL_SIZE * boardScale
                        });
                    hintDot.setScale({ boardScale, boardScale });
                    window.draw(hintDot);
                }
            }
        }

        if (gameBoard.status == GameStatus::Playing) {
            sf::Vector2i kPos = gameBoard.findKing(gameBoard.isWhiteTurn);
            if (kPos.x != -1 && Rules::isSquareAttacked(gameBoard, kPos, !gameBoard.isWhiteTurn)) {
                highlightRect.setFillColor(CHECK_COLOR);
                drawOnBoard(highlightRect, kPos.x, kPos.y);
            }
        }

        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                int code = gameBoard.getPieceAt(j, i);
                if (code != 0) {
                    const sf::Texture& t = res.getTexture(code);
                    sf::Sprite s(t);
                    if (t.getSize().x > 0) {
                        float baseScale = 90.0f / static_cast<float>(t.getSize().x);
                        s.setScale({ baseScale * boardScale, baseScale * boardScale });
                        s.setPosition({
                            boardOffsetX + (static_cast<float>(j) * CELL_SIZE + 5.0f) * boardScale,
                            boardOffsetY + (static_cast<float>(i) * CELL_SIZE + 5.0f) * boardScale
                            });
                        window.draw(s);
                    }
                }
            }
        }

        if (gameBoard.status == GameStatus::Promoting) {
            int x = gameBoard.promotionEnd.x;
            bool white = gameBoard.isWhiteTurn;
            sf::RectangleShape bgRect({ CELL_SIZE, CELL_SIZE * 4 });
            bgRect.setFillColor(PROMO_BG_COLOR);

            float startY = white ? 0.f : (CELL_SIZE * 4);
            bgRect.setSize({ CELL_SIZE * boardScale, CELL_SIZE * 4 * boardScale });
            bgRect.setPosition({
                boardOffsetX + static_cast<float>(x) * CELL_SIZE * boardScale,
                boardOffsetY + startY * boardScale
                });
            window.draw(bgRect);

            int pieces[] = { 5, 4, 3, 2 };
            for (int i = 0; i < 4; ++i) {
                int pCode = white ? pieces[i] : -pieces[i];
                float dy = white ? (static_cast<float>(i) * CELL_SIZE) : ((7.f - static_cast<float>(i)) * CELL_SIZE);

                const sf::Texture& t = res.getTexture(pCode);
                sf::Sprite s(t);
                if (t.getSize().x > 0) {
                    float sc = 90.0f / static_cast<float>(t.getSize().x);
                    s.setScale({ sc * boardScale, sc * boardScale });
                    s.setPosition({
                        boardOffsetX + (static_cast<float>(x) * CELL_SIZE + 5.f) * boardScale,
                        boardOffsetY + (dy + 5.f) * boardScale
                        });
                    window.draw(s);
                }
            }
        }

        // [修改] 传递 board 而不是 board.history
        panel.draw(window, gameBoard);
        window.display();
    }
    return 0;
}