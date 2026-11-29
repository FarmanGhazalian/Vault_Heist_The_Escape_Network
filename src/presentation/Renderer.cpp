#include "Renderer.h"
#include <iostream>

Renderer::Renderer() : fontLoaded(false) {
}

bool Renderer::init() {
    if (!font.openFromFile("assets/fonts/font.ttf")) {
        std::cerr << "Error: Failed to load font from assets/fonts/font.ttf\n";
        return false;
    }
    fontLoaded = true;
    window.create(sf::VideoMode({1280u, 720u}), "Vault Heist: The Escape Network");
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
        sf::Text text(font, label, 22u);
        text.setFillColor(sf::Color(235, 240, 248));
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
