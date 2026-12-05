#include "Renderer.h"
#include <iostream>
#include <cmath>
#include <cstdio>

Renderer::Renderer() : fontLoaded(false) {
}

bool Renderer::init() {
    if (!font.openFromFile("assets/fonts/font.ttf")) {
        std::cerr << "Error: Failed to load font from assets/fonts/font.ttf\n";
        return false;
    }
    fontLoaded = true;
    window.create(sf::VideoMode({1600u, 900u}), "Vault Heist: The Escape Network");
    window.setView(sf::View(sf::FloatRect({0.0f, 0.0f}, {1280.0f, 720.0f})));
    window.setFramerateLimit(60);
    return window.isOpen();
}

bool Renderer::isOpen() const {
    return window.isOpen();
}

void Renderer::close() {
    window.close();
}

sf::RenderWindow& Renderer::getWindow() {
    return window;
}

void Renderer::clear() {
    window.clear(sf::Color(18, 22, 30));
}

void Renderer::display() {
    window.display();
}

sf::Color Renderer::colorForState(int visualState) const {
    if (visualState == VS_CURRENT) {
        return sf::Color(218, 165, 32);
    }
    if (visualState == VS_FRONTIER) {
        return sf::Color(70, 130, 180);
    }
    if (visualState == VS_VISITED) {
        return sf::Color(95, 158, 160);
    }
    if (visualState == VS_ACCEPTED) {
        return sf::Color(34, 139, 34);
    }
    if (visualState == VS_REJECTED) {
        return sf::Color(220, 20, 60);
    }
    return sf::Color(128, 128, 128);
}

void Renderer::drawText(const char* str, float x, float y, int size, sf::Color color) {
    if (!fontLoaded || str == nullptr) {
        return;
    }
    sf::Text text(font, str, static_cast<unsigned int>(size));
    text.setFillColor(color);
    text.setPosition({x, y});
    window.draw(text);
}

void Renderer::drawButton(const char* label, float x, float y, float w, float h, bool hovered) {
    sf::RectangleShape rect({w, h});
    rect.setPosition({x, y});
    rect.setFillColor(hovered ? sf::Color(45, 58, 78) : sf::Color(32, 40, 54));
    rect.setOutlineThickness(hovered ? 3.0f : 2.0f);
    rect.setOutlineColor(hovered ? sf::Color(218, 165, 32) : sf::Color(70, 130, 180));
    window.draw(rect);

    if (fontLoaded && label != nullptr) {
        sf::Text text(font, label, 20u);
        text.setFillColor(sf::Color(235, 240, 248));
        sf::FloatRect bounds = text.getLocalBounds();
        float tx = x + (w - bounds.size.x) * 0.5f - bounds.position.x;
        float ty = y + (h - bounds.size.y) * 0.5f - bounds.position.y;
        text.setPosition({tx, ty});
        window.draw(text);
    }
}

void Renderer::drawDisabledButton(const char* label, float x, float y, float w, float h) {
    sf::RectangleShape rect({w, h});
    rect.setPosition({x, y});
    rect.setFillColor(sf::Color(55, 58, 64));
    rect.setOutlineThickness(1.5f);
    rect.setOutlineColor(sf::Color(95, 98, 105));
    window.draw(rect);

    if (fontLoaded && label != nullptr) {
        sf::Text text(font, label, 18u);
        text.setFillColor(sf::Color(150, 155, 162));
        sf::FloatRect bounds = text.getLocalBounds();
        float tx = x + (w - bounds.size.x) * 0.5f - bounds.position.x;
        float ty = y + (h - bounds.size.y) * 0.5f - bounds.position.y;
        text.setPosition({tx, ty});
        window.draw(text);
    }
}

void Renderer::drawMissionTile(const char* label, float x, float y, float w, float h, int starState, bool hovered) {
    bool locked = (starState < 0);
    sf::RectangleShape rect({w, h});
    rect.setPosition({x, y});

    if (locked) {
        rect.setFillColor(sf::Color(128, 128, 128));
        rect.setOutlineThickness(2.0f);
        rect.setOutlineColor(sf::Color(90, 90, 90));
    } else if (starState == 0) {
        rect.setFillColor(hovered ? sf::Color(40, 55, 76) : sf::Color(28, 36, 50));
        rect.setOutlineThickness(hovered ? 3.0f : 2.0f);
        rect.setOutlineColor(hovered ? sf::Color(218, 165, 32) : sf::Color(70, 130, 180));
    } else {
        rect.setFillColor(hovered ? sf::Color(38, 72, 54) : sf::Color(28, 56, 42));
        rect.setOutlineThickness(hovered ? 3.0f : 2.0f);
        rect.setOutlineColor(hovered ? sf::Color(218, 165, 32) : sf::Color(34, 139, 34));
    }
    window.draw(rect);

    if (!fontLoaded) {
        return;
    }

    if (label != nullptr) {
        sf::Text titleText(font, label, 20u);
        titleText.setFillColor(locked ? sf::Color(220, 220, 220) : sf::Color(240, 245, 250));
        titleText.setPosition({x + 16.0f, y + 14.0f});
        window.draw(titleText);
    }

    const char* statusStr = "LOCKED";
    sf::Color statusColor(210, 210, 210);
    if (starState == 0) {
        statusStr = "PLAY";
        statusColor = sf::Color(120, 185, 240);
    } else if (starState == 1) {
        statusStr = "*..";
        statusColor = sf::Color(218, 165, 32);
    } else if (starState == 2) {
        statusStr = "**.";
        statusColor = sf::Color(218, 165, 32);
    } else if (starState >= 3) {
        statusStr = "***";
        statusColor = sf::Color(218, 165, 32);
    }

    sf::Text statusText(font, statusStr, 20u);
    statusText.setFillColor(statusColor);
    sf::FloatRect sb = statusText.getLocalBounds();
    statusText.setPosition({x + w - sb.size.x - 18.0f - sb.position.x, y + 48.0f});
    window.draw(statusText);
}

void Renderer::drawPanel(float x, float y, float w, float h, const char* title) {
    sf::RectangleShape panel({w, h});
    panel.setPosition({x, y});
    panel.setFillColor(sf::Color(24, 30, 42));
    panel.setOutlineThickness(2.0f);
    panel.setOutlineColor(sf::Color(60, 82, 110));
    window.draw(panel);

    if (fontLoaded && title != nullptr && title[0] != '\0') {
        sf::Text t(font, title, 20u);
        t.setFillColor(sf::Color(218, 165, 32));
        t.setPosition({x + 14.0f, y + 10.0f});
        window.draw(t);
    }
}

void Renderer::drawVertex(float x, float y, float radius, const char* label, int visualState) {
    sf::Color fill = colorForState(visualState);
    if (visualState == VS_CURRENT) {
        sf::CircleShape halo(radius + 6.0f);
        halo.setOrigin({radius + 6.0f, radius + 6.0f});
        halo.setPosition({x, y});
        halo.setFillColor(sf::Color::Transparent);
        halo.setOutlineThickness(2.0f);
        halo.setOutlineColor(sf::Color(218, 165, 32));
        window.draw(halo);
    } else if (visualState == VS_FRONTIER) {
        for (int i = 0; i < 12; ++i) {
            float ang = static_cast<float>(i) * (6.283185f / 12.0f);
            float dx = std::cos(ang) * (radius + 4.0f);
            float dy = std::sin(ang) * (radius + 4.0f);
            sf::CircleShape dot(2.2f);
            dot.setOrigin({2.2f, 2.2f});
            dot.setPosition({x + dx, y + dy});
            dot.setFillColor(sf::Color(150, 210, 255));
            window.draw(dot);
        }
    }

    sf::CircleShape circle(radius);
    circle.setOrigin({radius, radius});
    circle.setPosition({x, y});
    circle.setFillColor(fill);

    if (visualState == VS_CURRENT) {
        circle.setOutlineThickness(5.0f);
        circle.setOutlineColor(sf::Color(255, 235, 150));
    } else if (visualState == VS_FRONTIER) {
        circle.setOutlineThickness(2.5f);
        circle.setOutlineColor(sf::Color(150, 210, 255));
    } else if (visualState == VS_ACCEPTED) {
        circle.setOutlineThickness(4.0f);
        circle.setOutlineColor(sf::Color(140, 240, 140));
    } else if (visualState == VS_REJECTED) {
        circle.setOutlineThickness(4.0f);
        circle.setOutlineColor(sf::Color(255, 130, 150));
    } else if (visualState == VS_VISITED) {
        circle.setOutlineThickness(2.5f);
        circle.setOutlineColor(sf::Color(175, 225, 225));
    } else {
        circle.setOutlineThickness(2.0f);
        circle.setOutlineColor(sf::Color(220, 225, 235));
    }
    window.draw(circle);

    if (!fontLoaded) {
        return;
    }

    if (label != nullptr) {
        sf::Text text(font, label, 18u);
        text.setFillColor(sf::Color(255, 255, 255));
        sf::FloatRect b = text.getLocalBounds();
        text.setPosition({x - b.size.x * 0.5f - b.position.x, y - b.size.y * 0.5f - b.position.y});
        window.draw(text);
    }

    const char* badge = nullptr;
    if (visualState == VS_FRONTIER) {
        badge = "?";
    } else if (visualState == VS_VISITED) {
        badge = "v";
    } else if (visualState == VS_ACCEPTED) {
        badge = "OK";
    } else if (visualState == VS_REJECTED) {
        badge = "X";
    } else if (visualState == VS_CURRENT) {
        badge = "*";
    }
    if (badge != nullptr) {
        sf::Text bt(font, badge, 14u);
        bt.setFillColor(sf::Color(255, 255, 255));
        bt.setPosition({x + radius + 5.0f, y - radius - 2.0f});
        window.draw(bt);
    }
}

void Renderer::drawEdge(float x1, float y1, float x2, float y2, int visualState, const char* weightLabel, bool directed) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) {
        return;
    }
    float angle = std::atan2(dy, dx);
    float ux = dx / len;
    float uy = dy / len;
    sf::Color col = colorForState(visualState);
    float thickness = 3.0f;
    if (visualState == VS_ACCEPTED) {
        thickness = 5.5f;
    } else if (visualState == VS_CURRENT) {
        thickness = 5.0f;
    } else if (visualState == VS_VISITED) {
        thickness = 3.5f;
    }

    if (visualState == VS_FRONTIER || visualState == VS_REJECTED) {
        float dashLen = 10.0f;
        float gapLen = 8.0f;
        float pos = 0.0f;
        while (pos < len) {
            float seg = (pos + dashLen < len) ? dashLen : (len - pos);
            sf::RectangleShape dash({seg, thickness});
            dash.setOrigin({0.0f, thickness * 0.5f});
            dash.setPosition({x1 + ux * pos, y1 + uy * pos});
            dash.setRotation(sf::radians(angle));
            dash.setFillColor(col);
            window.draw(dash);
            pos += dashLen + gapLen;
        }
    } else {
        sf::RectangleShape line({len, thickness});
        line.setOrigin({0.0f, thickness * 0.5f});
        line.setPosition({x1, y1});
        line.setRotation(sf::radians(angle));
        line.setFillColor(col);
        window.draw(line);
    }

    if (directed && len > 32.0f) {
        float tipX = x2 - ux * 25.0f;
        float tipY = y2 - uy * 25.0f;
        float backX = tipX - ux * 12.0f;
        float backY = tipY - uy * 12.0f;
        float px = -uy * 6.0f;
        float py = ux * 6.0f;

        sf::ConvexShape arrow(3);
        arrow.setPoint(0, {tipX, tipY});
        arrow.setPoint(1, {backX + px, backY + py});
        arrow.setPoint(2, {backX - px, backY - py});
        arrow.setFillColor(col);
        window.draw(arrow);
    }

    if (!fontLoaded) {
        return;
    }

    float mx = (x1 + x2) * 0.5f;
    float my = (y1 + y2) * 0.5f;
    if (weightLabel != nullptr && weightLabel[0] != '\0') {
        sf::Text wt(font, weightLabel, 16u);
        wt.setFillColor(sf::Color(255, 240, 180));
        wt.setPosition({mx + 6.0f, my - 20.0f});
        window.draw(wt);
    }
    if (visualState == VS_ACCEPTED) {
        sf::Text tag(font, "OK", 14u);
        tag.setFillColor(sf::Color(140, 240, 140));
        tag.setPosition({mx - 10.0f, my + 2.0f});
        window.draw(tag);
    } else if (visualState == VS_REJECTED) {
        sf::Text tag(font, "X", 14u);
        tag.setFillColor(sf::Color(255, 130, 150));
        tag.setPosition({mx - 6.0f, my + 2.0f});
        window.draw(tag);
    } else if (visualState == VS_CURRENT) {
        sf::Text tag(font, "*", 14u);
        tag.setFillColor(sf::Color(255, 235, 150));
        tag.setPosition({mx - 6.0f, my + 2.0f});
        window.draw(tag);
    }
}

void Renderer::drawLegend(float x, float y) {
    const int states[6] = {VS_UNVISITED, VS_CURRENT, VS_FRONTIER, VS_VISITED, VS_ACCEPTED, VS_REJECTED};
    const char* labels[6] = {"Idle", "Curr *", "Open ?", "Done v", "OK", "Rej X"};
    float curX = x;
    for (int i = 0; i < 6; ++i) {
        sf::CircleShape dot(6.0f);
        dot.setPosition({curX, y + 3.0f});
        dot.setFillColor(colorForState(states[i]));
        dot.setOutlineThickness(1.5f);
        dot.setOutlineColor(sf::Color(230, 235, 245));
        window.draw(dot);
        if (fontLoaded) {
            sf::Text t(font, labels[i], 13u);
            t.setFillColor(sf::Color(200, 212, 228));
            t.setPosition({curX + 16.0f, y});
            window.draw(t);
        }
        curX += 84.0f;
    }
}

void Renderer::drawHeatBar(float x, float y, float w, float h, int heat, int capacity) {
    sf::RectangleShape bg({w, h});
    bg.setPosition({x, y});
    bg.setFillColor(sf::Color(30, 34, 44));
    bg.setOutlineThickness(2.0f);
    bg.setOutlineColor(sf::Color(90, 105, 125));
    window.draw(bg);

    float ratio = 0.0f;
    if (capacity > 0) {
        ratio = static_cast<float>(heat) / static_cast<float>(capacity);
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }
        if (ratio < 0.0f) {
            ratio = 0.0f;
        }
    }

    bool danger = (capacity > 0 && heat * 5 >= capacity * 4);
    sf::RectangleShape fill({(w - 4.0f) * ratio, h - 4.0f});
    fill.setPosition({x + 2.0f, y + 2.0f});
    fill.setFillColor(danger ? sf::Color(220, 20, 60) : sf::Color(218, 165, 32));
    window.draw(fill);

    if (!fontLoaded) {
        return;
    }

    char buf[64];
    if (danger) {
        std::snprintf(buf, sizeof(buf), "Heat: %d / %d  DANGER", heat, capacity);
    } else {
        std::snprintf(buf, sizeof(buf), "Heat: %d / %d", heat, capacity);
    }
    sf::Text text(font, buf, 16u);
    text.setFillColor(sf::Color(255, 255, 255));
    text.setPosition({x + 10.0f, y + 6.0f});
    window.draw(text);
}
