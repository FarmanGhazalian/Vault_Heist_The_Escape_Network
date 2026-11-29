#ifndef UI_CONTROLLER_H
#define UI_CONTROLLER_H

#include <SFML/Graphics.hpp>
#include "Renderer.h"
#include "../application/ScoreManager.h"

const int SCREEN_MENU = 0;
const int SCREEN_CAMPAIGN = 1;
const int SCREEN_INSTRUCTIONS = 2;

class UIController {
public:
    UIController(Renderer* renderer, ScoreManager* scoreManager);
    void run();

private:
    Renderer* renderer;
    ScoreManager* scoreManager;
    int currentScreen;

    void drawMenu(sf::Vector2f mousePos);
    void handleMenuClick(sf::Vector2f pos);
    void drawCampaign(sf::Vector2f mousePos);
    void handleCampaignClick(sf::Vector2f pos);
    void drawInstructions(sf::Vector2f mousePos);
    void handleInstructionsClick(sf::Vector2f pos);

    bool hitTest(float x, float y, float w, float h, sf::Vector2f pos) const;
};

#endif
