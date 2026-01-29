#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <vector>
#include "History.h"

class Board;

class ControlPanel {
public:
    ControlPanel(const sf::Font& font);

    // 接收 Board 以便访问状态
    void draw(sf::RenderWindow& window, const Board& board);
    bool handleEvent(const sf::Event& event, sf::RenderWindow& window, Board& board);

private:
    sf::RectangleShape bg;
    const sf::Font& font;

    float panelX;
    float panelW;
    float panelH;

    void updateLayout(const sf::Vector2u& windowSize);
    void drawHistoryTable(sf::RenderWindow& window, const Board& board);
    void drawVariations(sf::RenderWindow& window, const History& history);

    struct MenuItem { std::string label; std::function<void()> action; };
    struct ContextMenu {
        bool visible = false;
        sf::Vector2f pos;
        std::vector<MenuItem> items;
    } ctxMenu;

    void showContextMenu(sf::Vector2f pos, std::vector<MenuItem> items);

    // [修复 C2280] Button 必须显式构造 text
    struct Button {
        sf::RectangleShape shape;
        sf::Text text;

        Button(const sf::Font& f) : text(f) {
            shape.setFillColor(sf::Color(80, 80, 80));
            text.setFillColor(sf::Color::White);
            text.setCharacterSize(20);
        }

        void setPosition(float x, float y, float w, float h) {
            shape.setPosition({ x, y });
            shape.setSize({ w, h });

            // [修复 C2039] SFML 3.0 Rect API 变更
            sf::FloatRect bounds = text.getLocalBounds();
            // bounds.width -> bounds.size.x, bounds.top -> bounds.position.y
            text.setPosition({
                x + (w - bounds.size.x) / 2.0f,
                y + (h - bounds.size.y) / 2.0f - bounds.position.y
                });
        }
    };

    Button btnUndo;
    Button btnRedo;
};