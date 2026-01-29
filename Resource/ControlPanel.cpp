#include "ControlPanel.h"
#include "Config.h"
#include "Board.h"
#include <iostream>

// UI 配置
const int FONT_SIZE_TITLE = 28;
const int FONT_SIZE_TEXT = 24;
const int FONT_SIZE_SMALL = 20;
const float ROW_HEIGHT = 38.0f;
const float BUTTON_H = 50.0f;

// [修复] 在初始化列表中构造成员 Button
ControlPanel::ControlPanel(const sf::Font& f)
    : font(f), btnUndo(f), btnRedo(f)
{
    bg.setFillColor(sf::Color(50, 50, 50));
    btnUndo.text.setString("Undo");
    btnRedo.text.setString("Redo");
    btnUndo.text.setCharacterSize(FONT_SIZE_TEXT);
    btnRedo.text.setCharacterSize(FONT_SIZE_TEXT);
}

void ControlPanel::updateLayout(const sf::Vector2u& windowSize) {
    float w = static_cast<float>(windowSize.x);
    float h = static_cast<float>(windowSize.y);

    panelW = 400.0f;
    if (w < 600.0f) panelW = 300.0f;

    panelX = w - panelW;
    panelH = h;

    bg.setPosition({ panelX, 0.f });
    bg.setSize({ panelW, panelH });

    float btnW = 100.f;
    float margin = 20.f;
    float startY = panelH - BUTTON_H - margin;

    btnUndo.setPosition(panelX + margin, startY, btnW, BUTTON_H);
    btnRedo.setPosition(panelX + panelW - btnW - margin, startY, btnW, BUTTON_H);
}

void ControlPanel::draw(sf::RenderWindow& window, const Board& board) {
    updateLayout(window.getSize());

    window.draw(bg);
    drawHistoryTable(window, board);
    drawVariations(window, board.history);

    auto drawBtn = [&](Button& b) {
        sf::Vector2i mouse = sf::Mouse::getPosition(window);
        sf::Vector2f mPos(static_cast<float>(mouse.x), static_cast<float>(mouse.y));

        // [修复] contains 需要 Vector2f
        if (b.shape.getGlobalBounds().contains(mPos))
            b.shape.setFillColor(sf::Color(100, 100, 100));
        else
            b.shape.setFillColor(sf::Color(80, 80, 80));

        window.draw(b.shape);
        window.draw(b.text);
        };
    drawBtn(btnUndo);
    drawBtn(btnRedo);

    if (ctxMenu.visible) {
        float mw = 220.f;
        float itemH = 40.f;
        float mh = static_cast<float>(ctxMenu.items.size()) * itemH;

        sf::RectangleShape mBg({ mw, mh });
        mBg.setPosition(ctxMenu.pos);
        mBg.setFillColor(sf::Color(40, 40, 40));
        mBg.setOutlineThickness(1.f);
        mBg.setOutlineColor(sf::Color::White);
        window.draw(mBg);

        sf::Vector2i mouse = sf::Mouse::getPosition(window);
        sf::Vector2f mPos(static_cast<float>(mouse.x), static_cast<float>(mouse.y));

        for (size_t i = 0; i < ctxMenu.items.size(); ++i) {
            float yPos = ctxMenu.pos.y + static_cast<float>(i) * itemH;
            // [修复] FloatRect 构造函数 (pos, size)
            sf::FloatRect itemRect({ ctxMenu.pos.x, yPos }, { mw, itemH });

            if (itemRect.contains(mPos)) {
                sf::RectangleShape hover({ mw, itemH });
                // [修复] left/top -> position.x/position.y
                hover.setPosition({ itemRect.position.x, itemRect.position.y });
                hover.setFillColor(sf::Color(60, 60, 60));
                window.draw(hover);
            }

            sf::Text t(font);
            t.setString(ctxMenu.items[i].label);
            t.setCharacterSize(20);
            t.setFillColor(sf::Color::White);
            t.setPosition({ ctxMenu.pos.x + 15.f, yPos + 8.f });
            window.draw(t);
        }
    }
}

void ControlPanel::drawHistoryTable(sf::RenderWindow& window, const Board& board) {
    const History& history = board.history;
    float x = panelX;
    float y = 20.f;

    sf::Text t(font);
    t.setCharacterSize(FONT_SIZE_TEXT);

    bool inMain = (history.activeVariation == -1);
    const std::vector<MoveRecord>* currentList = &history.mainLine;
    int startIndex = 0;

    if (!inMain) {
        currentList = &history.variations[history.activeVariation].moves;
        startIndex = history.variations[history.activeVariation].startMoveIndex;
    }

    t.setString(inMain ? "Main History" : "Variation History");
    t.setStyle(sf::Text::Bold);
    t.setFillColor(sf::Color::White);
    t.setCharacterSize(FONT_SIZE_TITLE);
    t.setPosition({ x + 20.f, y });
    window.draw(t);

    t.setStyle(sf::Text::Regular);
    t.setCharacterSize(FONT_SIZE_TEXT);
    y += 40.f;

    bool isGameEnd = (board.status == GameStatus::WhiteWins || board.status == GameStatus::BlackWins);
    int lastMoveIndex = static_cast<int>(currentList->size()) - 1;

    for (size_t i = 0; i < currentList->size(); i += 2) {
        int absMoveNum = startIndex + static_cast<int>(i);

        t.setFillColor(sf::Color(150, 150, 150));
        t.setString(std::to_string(absMoveNum / 2 + 1) + ".");
        t.setPosition({ x + 10.f, y });
        window.draw(t);

        auto drawMove = [&](int idx, bool isWhite) {
            const auto& m = (*currentList)[idx];
            float drawX = isWhite ? (x + 60.f) : (x + 230.f);
            t.setString(m.san);
            t.setPosition({ drawX, y });

            int absIdx = startIndex + idx + 1;
            bool isActive = (history.playbackIndex == absIdx);

            t.setFillColor(isActive ? sf::Color(50, 200, 255) : sf::Color::White);
            if (isActive) t.setStyle(sf::Text::Bold); else t.setStyle(sf::Text::Regular);
            window.draw(t);

            if (idx == lastMoveIndex && isGameEnd) {
                sf::Text tag = t;
                tag.setStyle(sf::Text::Bold);
                tag.setFillColor(sf::Color::Green);
                tag.setCharacterSize(FONT_SIZE_SMALL);
                std::string s = (board.status == GameStatus::WhiteWins) ? " WCM" : " BCM";
                if (board.status == GameStatus::BlackWins && isWhite) s = "";
                if (board.status == GameStatus::WhiteWins && !isWhite) s = "";

                if (!s.empty()) {
                    tag.setString(s);
                    // [修复] width -> size.x
                    tag.setPosition({ drawX + t.getLocalBounds().size.x + 5.f, y + 2.f });
                    window.draw(tag);
                }
            }
            };

        drawMove(static_cast<int>(i), true);
        if (i + 1 < currentList->size()) drawMove(static_cast<int>(i) + 1, false);

        y += ROW_HEIGHT;
        if (y > panelH - 220.f) break;
    }
}

void ControlPanel::drawVariations(sf::RenderWindow& window, const History& history) {
    if (history.variations.empty()) return;

    float x = panelX;
    float y = panelH - 280.f;

    sf::RectangleShape line({ panelW, 2.f });
    line.setPosition({ x, y });
    line.setFillColor(sf::Color(80, 80, 80));
    window.draw(line);
    y += 15.f;

    sf::Text t(font);
    t.setCharacterSize(22);
    t.setString("Variations (Click to switch):");
    t.setPosition({ x + 10.f, y });
    t.setFillColor(sf::Color(255, 255, 100));
    window.draw(t);
    y += 35.f;

    for (size_t i = 0; i < history.variations.size(); ++i) {
        const auto& var = history.variations[i];
        std::string s = "#" + std::to_string(i + 1) + " ";
        for (size_t k = 0; k < var.moves.size() && k < 4; ++k) s += var.moves[k].san + " ";
        if (var.moves.size() > 4) s += "...";

        t.setString(s);
        t.setPosition({ x + 10.f, y });
        t.setCharacterSize(FONT_SIZE_SMALL);

        if (history.activeVariation == static_cast<int>(i)) {
            t.setFillColor(sf::Color(50, 200, 255));
            t.setStyle(sf::Text::Bold);
        }
        else {
            t.setFillColor(sf::Color(200, 200, 200));
            t.setStyle(sf::Text::Regular);
        }
        window.draw(t);
        y += 30.f;
    }
}

bool ControlPanel::handleEvent(const sf::Event& event, sf::RenderWindow& window, Board& board) {
    // [修复] 使用 getIf 获取事件
    if (ctxMenu.visible) {
        if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (mouse->button == sf::Mouse::Button::Left) {
                // [修复] mouse->position.y
                float ry = static_cast<float>(mouse->position.y) - ctxMenu.pos.y;
                float rx = static_cast<float>(mouse->position.x) - ctxMenu.pos.x;

                if (rx >= 0 && rx <= 220.f && ry >= 0) {
                    int idx = static_cast<int>(ry / 40.f);
                    if (idx >= 0 && idx < ctxMenu.items.size()) {
                        ctxMenu.items[idx].action();
                        ctxMenu.visible = false;
                        return true;
                    }
                }
            }
            ctxMenu.visible = false;
            return true;
        }
    }

    if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) {
        float mx = static_cast<float>(mouse->position.x);
        float my = static_cast<float>(mouse->position.y);
        sf::Vector2f mPos(mx, my);

        if (mouse->button == sf::Mouse::Button::Left) {
            if (btnUndo.shape.getGlobalBounds().contains(mPos)) { board.stepBackward(); return true; }
            if (btnRedo.shape.getGlobalBounds().contains(mPos)) { board.stepForward(); return true; }
        }

        if (mx > panelX) {
            // Main History Clicks
            float listY = 60.f;
            for (int i = 0; i < board.history.mainLine.size(); i += 2) {
                float rowTop = listY + static_cast<float>(i / 2) * ROW_HEIGHT;
                if (my >= rowTop && my < rowTop + ROW_HEIGHT) {
                    if (mx > panelX + 60 && mx < panelX + 220) {
                        if (mouse->button == sf::Mouse::Button::Left) board.history.jumpToMain(i + 1);
                        else if (mouse->button == sf::Mouse::Button::Right) {
                            showContextMenu(mPos, {
                                {"Delete from here", [=, &board]() { board.history.deleteHistoryFrom(i); board.rebuild(); }},
                                {"Force variation", [=, &board]() { board.history.createVariationFrom(i); board.rebuild(); }}
                                });
                        }
                        board.rebuild(); return true;
                    }
                    if (i + 1 < board.history.mainLine.size()) {
                        if (mx > panelX + 230) {
                            if (mouse->button == sf::Mouse::Button::Left) board.history.jumpToMain(i + 2);
                            else if (mouse->button == sf::Mouse::Button::Right) {
                                showContextMenu(mPos, {
                                    {"Delete from here", [=, &board]() { board.history.deleteHistoryFrom(i + 1); board.rebuild(); }},
                                    {"Force variation", [=, &board]() { board.history.createVariationFrom(i + 1); board.rebuild(); }}
                                    });
                            }
                            board.rebuild(); return true;
                        }
                    }
                }
            }

            // Variation Clicks
            float varY = panelH - 280.f + 50.f;
            for (int i = 0; i < board.history.variations.size(); ++i) {
                if (my >= varY && my < varY + 30.f) {
                    if (mouse->button == sf::Mouse::Button::Left) {
                        board.history.activeVariation = static_cast<int>(i);
                        board.history.playbackIndex = board.history.variations[i].startMoveIndex + static_cast<int>(board.history.variations[i].moves.size());
                        board.rebuild();
                        return true;
                    }
                    else if (mouse->button == sf::Mouse::Button::Right) {
                        showContextMenu(mPos, {
                            {"Make Mainline", [=, &board]() { board.history.promoteVariation(static_cast<int>(i)); board.rebuild(); }},
                            {"Delete Variation", [=, &board]() { board.history.deleteVariation(static_cast<int>(i)); board.rebuild(); }}
                            });
                        return true;
                    }
                }
                varY += 30.f;
            }
        }
    }
    return false;
}

void ControlPanel::showContextMenu(sf::Vector2f pos, std::vector<MenuItem> items) {
    ctxMenu.pos = pos;
    ctxMenu.items = items;
    ctxMenu.visible = true;
}