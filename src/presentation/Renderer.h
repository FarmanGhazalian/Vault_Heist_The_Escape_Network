#ifndef RENDERER_H
#define RENDERER_H

#include <SFML/Graphics.hpp>

class Renderer {
public:
    Renderer();

    bool init();
    bool isOpen() const;
    void close();
    sf::RenderWindow& getWindow();

    void clear();
    void display();

    void drawText(const char* str, float x, float y, int size, sf::Color color);
    void drawButton(const char* label, float x, float y, float w, float h, bool hovered);
    void drawMissionTile(const char* label, float x, float y, float w, float h, int starState, bool hovered);

private:
    sf::RenderWindow window;
    sf::Font font;
    bool fontLoaded;
};

#endif
