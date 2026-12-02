#ifndef RENDERER_H
#define RENDERER_H

#include <SFML/Graphics.hpp>

const int VS_UNVISITED = 0;
const int VS_CURRENT = 1;
const int VS_FRONTIER = 2;
const int VS_VISITED = 3;
const int VS_ACCEPTED = 4;
const int VS_REJECTED = 5;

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
    void drawDisabledButton(const char* label, float x, float y, float w, float h);
    void drawMissionTile(const char* label, float x, float y, float w, float h, int starState, bool hovered);

    void drawPanel(float x, float y, float w, float h, const char* title);
    void drawVertex(float x, float y, float radius, const char* label, int visualState);
    void drawEdge(float x1, float y1, float x2, float y2, int visualState, const char* weightLabel, bool directed = false);
    void drawHeatBar(float x, float y, float w, float h, int heat, int capacity);
    void drawLegend(float x, float y);

private:
    sf::RenderWindow window;
    sf::Font font;
    bool fontLoaded;

    sf::Color colorForState(int visualState) const;
};

#endif
