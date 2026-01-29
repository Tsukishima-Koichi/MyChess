#include <SFML/Graphics.hpp>
#include "Config.h"
#include "ResourceManager.h"
#include "Board.h"
#include <vector>
#include <iostream>
#include <functional>
#include <optional>

// Colors
const sf::Color HIGHLIGHT_COLOR = sf::Color(20, 200, 50, 150);
const sf::Color CHECK_COLOR = sf::Color(255, 50, 50, 180);
const sf::Color PANEL_BG_COLOR = sf::Color(50, 50, 50);
const sf::Color TEXT_COLOR = sf::Color::White;
const sf::Color BUTTON_COLOR = sf::Color(80, 80, 80);
const sf::Color BUTTON_HOVER_COLOR = sf::Color(100, 100, 100);

// [修复 1] Button 结构体增加构造函数，因为 sf::Text 在 SFML 3.0 必须初始化 Font
struct Button {
    sf::RectangleShape shape;
    sf::Text text;
    std::function<void()> onClick;

    // 构造函数：必须传入 font 来初始化 sf::Text
    Button(const sf::Font& font) : text(font) {
        shape.setFillColor(BUTTON_COLOR);
        text.setFillColor(sf::Color::White);
        text.setCharacterSize(20);
    }

    void draw(sf::RenderWindow& window) {
        window.draw(shape);
        window.draw(text);
    }

    bool handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
        if (event.is<sf::Event::MouseButtonPressed>()) {
            if (event.getIf<sf::Event::MouseButtonPressed>()->button == sf::Mouse::Button::Left) {
                sf::Vector2i mouse = sf::Mouse::getPosition(window);
                // [修复 2] 使用 Vector2f 传参
                if (shape.getGlobalBounds().contains(sf::Vector2f((float)mouse.x, (float)mouse.y))) {
                    if (onClick) onClick();
                    return true;
                }
            }
        }
        return false;
    }

    void update(const sf::RenderWindow& window) {
        sf::Vector2i mouse = sf::Mouse::getPosition(window);
        if (shape.getGlobalBounds().contains(sf::Vector2f((float)mouse.x, (float)mouse.y))) {
            shape.setFillColor(BUTTON_HOVER_COLOR);
        }
        else {
            shape.setFillColor(BUTTON_COLOR);
        }
    }
};

int main() {
    sf::RenderWindow window(sf::VideoMode({ (unsigned int)WINDOW_WIDTH, (unsigned int)WINDOW_HEIGHT }), "MyChess - Lichess Style", sf::Style::Close);
    window.setFramerateLimit(60);

    // [修复 3] SFML 3.0 必须通过构造函数加载 Font，没有 loadFromFile 了
    // 这里的 try-catch 是为了防止路径错误直接崩溃
    std::optional<sf::Font> fontOpt;
    try {
        fontOpt.emplace(PATH_FONT);
    }
    catch (...) {
        std::cerr << "Error: Could not load font from " << PATH_FONT << std::endl;
        return -1;
    }
    const sf::Font& font = *fontOpt;

    ResourceManager res;
    Board gameBoard;

    // --- UI Init ---
    sf::RectangleShape panelBg({ PANEL_WIDTH, (float)WINDOW_HEIGHT });
    // [修复 4] setPosition 使用 {x, y}
    panelBg.setPosition({ CELL_SIZE * 8, 0.f });
    panelBg.setFillColor(PANEL_BG_COLOR);

    // Status Text
    sf::Text statusText(font);
    statusText.setCharacterSize(24);
    statusText.setFillColor(sf::Color::White);
    statusText.setPosition({ CELL_SIZE * 8 + 20, 20.f });

    // History Text
    sf::Text historyText(font);
    historyText.setCharacterSize(18);
    historyText.setFillColor(sf::Color(200, 200, 200));
    historyText.setPosition({ CELL_SIZE * 8 + 20, 80.f });

    // Buttons (使用 font 初始化)
    Button btnUndo(font), btnRedo(font);

    btnUndo.shape.setSize({ 80.f, 40.f });
    btnUndo.shape.setPosition({ CELL_SIZE * 8 + 20, (float)WINDOW_HEIGHT - 60 });
    btnUndo.text.setString("Undo");
    // 居中计算
    btnUndo.text.setPosition({ btnUndo.shape.getPosition().x + 18, btnUndo.shape.getPosition().y + 8 });
    btnUndo.onClick = [&]() { gameBoard.undo(); };

    btnRedo.shape.setSize({ 80.f, 40.f });
    btnRedo.shape.setPosition({ CELL_SIZE * 8 + 120, (float)WINDOW_HEIGHT - 60 });
    btnRedo.text.setString("Redo");
    btnRedo.text.setPosition({ btnRedo.shape.getPosition().x + 18, btnRedo.shape.getPosition().y + 8 });
    btnRedo.onClick = [&]() { gameBoard.redo(); };

    // Game Logic Variables
    sf::Vector2i selectedSquare = { -1, -1 };
    std::vector<sf::Vector2i> validMoves;
    sf::RectangleShape highlightRect({ CELL_SIZE, CELL_SIZE });
    sf::CircleShape hintDot(CELL_SIZE / 8.0f);
    hintDot.setFillColor(HIGHLIGHT_COLOR);
    // [修复 5] setOrigin 使用 {x, y}
    hintDot.setOrigin({ hintDot.getRadius(), hintDot.getRadius() });

    sf::Sprite sBoard(res.getBoardTexture());
    sf::Vector2u boardSize = res.getBoardTexture().getSize();
    if (boardSize.x > 0) {
        // [修复 6] setScale 使用 {x, y}
        sBoard.setScale({ 800.0f / boardSize.x, 800.0f / boardSize.y });
    }

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (btnUndo.handleEvent(*event, window) || btnRedo.handleEvent(*event, window)) {
                selectedSquare = { -1, -1 };
                validMoves.clear();
            }

            if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseEvent->button == sf::Mouse::Button::Left) {
                    sf::Vector2i mousePos = sf::Mouse::getPosition(window);

                    if (mousePos.x < CELL_SIZE * 8) {
                        int x = mousePos.x / (int)CELL_SIZE;
                        int y = mousePos.y / (int)CELL_SIZE;

                        if (x >= 0 && x < 8 && y >= 0 && y < 8) {
                            if (selectedSquare.x == -1) {
                                int piece = gameBoard.getPieceAt(x, y);
                                if (piece != 0 && (piece > 0) == gameBoard.isWhiteTurn()) {
                                    selectedSquare = { x, y };
                                    validMoves = gameBoard.getValidMoves(selectedSquare);
                                }
                            }
                            else {
                                int targetPiece = gameBoard.getPieceAt(x, y);
                                bool isSelf = (targetPiece != 0) && ((targetPiece > 0) == gameBoard.isWhiteTurn());

                                if (isSelf) {
                                    selectedSquare = { x, y };
                                    validMoves = gameBoard.getValidMoves(selectedSquare);
                                }
                                else {
                                    bool moved = gameBoard.tryMove(selectedSquare, { x, y });
                                    if (moved) {
                                        const auto& hist = gameBoard.getHistory();
                                        if (!hist.empty()) {
                                            bool isCapture = (hist.back().pieceCaptured != 0);
                                            res.playSound(isCapture);
                                        }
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
            }
        }

        btnUndo.update(window);
        btnRedo.update(window);

        // Update Text
        GameStatus status = gameBoard.getStatus();
        std::string statusStr;
        if (status == GameStatus::Playing) {
            statusStr = gameBoard.isWhiteTurn() ? "Turn: White" : "Turn: Black";
            if (gameBoard.isInCheck(gameBoard.isWhiteTurn())) {
                statusStr += " (Check!)";
            }
        }
        else if (status == GameStatus::WhiteWins) {
            statusStr = "Game Over: White Wins!";
        }
        else if (status == GameStatus::BlackWins) {
            statusStr = "Game Over: Black Wins!";
        }
        else {
            statusStr = "Game Over: Stalemate!";
        }
        statusText.setString(statusStr);

        std::string histStr = "History:\n";
        const auto& history = gameBoard.getHistory();
        int startIdx = std::max(0, (int)history.size() - 20);
        for (int i = startIdx; i < history.size(); ++i) {
            std::string s = std::to_string(i + 1) + ". " + history[i].notation + "\n";
            if (i == gameBoard.getCurrentMoveIndex() - 1) s += " <";
            histStr += s;
        }
        if (gameBoard.getCurrentMoveIndex() < history.size()) {
            histStr += "\n[Rolling back...]\n(New move will overwrite)";
        }
        historyText.setString(histStr);

        // Draw
        window.clear();
        window.draw(sBoard);

        if (selectedSquare.x != -1) {
            highlightRect.setFillColor(HIGHLIGHT_COLOR);
            highlightRect.setPosition({ (float)selectedSquare.x * CELL_SIZE, (float)selectedSquare.y * CELL_SIZE });
            window.draw(highlightRect);

            for (const auto& move : validMoves) {
                float px = move.x * CELL_SIZE;
                float py = move.y * CELL_SIZE;
                if (gameBoard.getPieceAt(move.x, move.y) != 0) {
                    highlightRect.setPosition({ px, py });
                    window.draw(highlightRect);
                }
                else {
                    hintDot.setPosition({ px + CELL_SIZE / 2, py + CELL_SIZE / 2 });
                    window.draw(hintDot);
                }
            }
        }

        if (status == GameStatus::Playing && gameBoard.isInCheck(gameBoard.isWhiteTurn())) {
            sf::Vector2i kingPos = gameBoard.findKing(gameBoard.isWhiteTurn());
            highlightRect.setFillColor(CHECK_COLOR);
            highlightRect.setPosition({ (float)kingPos.x * CELL_SIZE, (float)kingPos.y * CELL_SIZE });
            window.draw(highlightRect);
        }

        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                int code = gameBoard.getPieceAt(j, i);
                if (code != 0) {
                    const sf::Texture& t = res.getTexture(code);
                    if (t.getSize().x > 0) {
                        sf::Sprite sPiece(t);
                        float scale = 90.0f / (float)t.getSize().x;
                        sPiece.setScale({ scale, scale });
                        sPiece.setPosition({ j * CELL_SIZE + 5.0f, i * CELL_SIZE + 5.0f });
                        window.draw(sPiece);
                    }
                }
            }
        }

        window.draw(panelBg);
        window.draw(statusText);
        window.draw(historyText);
        btnUndo.draw(window);
        btnRedo.draw(window);

        window.display();
    }
    return 0;
}