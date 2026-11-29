#include "UIController.h"
#include <iostream>
#include <optional>

UIController::UIController(Renderer* renderer, ScoreManager* scoreManager)
    : renderer(renderer), scoreManager(scoreManager), currentScreen(SCREEN_MENU) {
}

bool UIController::hitTest(float x, float y, float w, float h, sf::Vector2f pos) const {
    return pos.x >= x && pos.x <= x + w && pos.y >= y && pos.y <= y + h;
}

void UIController::run() {
    sf::RenderWindow& window = renderer->getWindow();
    while (renderer->isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                renderer->close();
            } else if (const auto* mouseBtn = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseBtn->button == sf::Mouse::Button::Left) {
                    sf::Vector2f clickPos = window.mapPixelToCoords(mouseBtn->position);
                    if (currentScreen == SCREEN_MENU) {
                        handleMenuClick(clickPos);
                    } else if (currentScreen == SCREEN_CAMPAIGN) {
                        handleCampaignClick(clickPos);
                    } else if (currentScreen == SCREEN_INSTRUCTIONS) {
                        handleInstructionsClick(clickPos);
                    }
                }
            }
        }

        if (!renderer->isOpen()) {
            break;
        }

        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        renderer->clear();
        if (currentScreen == SCREEN_MENU) {
            drawMenu(mousePos);
        } else if (currentScreen == SCREEN_CAMPAIGN) {
            drawCampaign(mousePos);
        } else if (currentScreen == SCREEN_INSTRUCTIONS) {
            drawInstructions(mousePos);
        }
        renderer->display();
    }
}

void UIController::drawMenu(sf::Vector2f mousePos) {
    renderer->drawText("VAULT HEIST", 470.0f, 110.0f, 52, sf::Color(218, 165, 32));
    renderer->drawText("The Escape Network", 495.0f, 178.0f, 28, sf::Color(180, 195, 215));

    renderer->drawButton("Start Campaign", 490.0f, 290.0f, 300.0f, 58.0f, hitTest(490.0f, 290.0f, 300.0f, 58.0f, mousePos));
    renderer->drawButton("Instructions", 490.0f, 375.0f, 300.0f, 58.0f, hitTest(490.0f, 375.0f, 300.0f, 58.0f, mousePos));
    renderer->drawButton("Exit", 490.0f, 460.0f, 300.0f, 58.0f, hitTest(490.0f, 460.0f, 300.0f, 58.0f, mousePos));
}

void UIController::handleMenuClick(sf::Vector2f pos) {
    if (hitTest(490.0f, 290.0f, 300.0f, 58.0f, pos)) {
        currentScreen = SCREEN_CAMPAIGN;
    } else if (hitTest(490.0f, 375.0f, 300.0f, 58.0f, pos)) {
        currentScreen = SCREEN_INSTRUCTIONS;
    } else if (hitTest(490.0f, 460.0f, 300.0f, 58.0f, pos)) {
        renderer->close();
    }
}

void UIController::drawInstructions(sf::Vector2f mousePos) {
    renderer->drawText("INSTRUCTIONS", 500.0f, 60.0f, 40, sf::Color(218, 165, 32));

    renderer->drawText("1. Navigate the city graph from the Vault District to the Airfield.", 140.0f, 160.0f, 22, sf::Color(230, 235, 242));
    renderer->drawText("2. Click vertices or edges as required by each mission's algorithm.", 140.0f, 210.0f, 22, sf::Color(230, 235, 242));
    renderer->drawText("3. Use Step to advance one state at a time, or Run to execute to completion.", 140.0f, 260.0f, 22, sf::Color(230, 235, 242));
    renderer->drawText("4. Use Restart to reset the current mission and clear mistakes.", 140.0f, 310.0f, 22, sf::Color(230, 235, 242));
    renderer->drawText("5. Watch the State Panel on the right for live queues, distances, and flows.", 140.0f, 360.0f, 22, sf::Color(230, 235, 242));
    renderer->drawText("6. Earn up to 3 stars per mission to unlock the next mission in the campaign.", 140.0f, 410.0f, 22, sf::Color(230, 235, 242));

    renderer->drawButton("Back", 540.0f, 540.0f, 200.0f, 54.0f, hitTest(540.0f, 540.0f, 200.0f, 54.0f, mousePos));
}

void UIController::handleInstructionsClick(sf::Vector2f pos) {
    if (hitTest(540.0f, 540.0f, 200.0f, 54.0f, pos)) {
        currentScreen = SCREEN_MENU;
    }
}

void UIController::drawCampaign(sf::Vector2f mousePos) {
    renderer->drawButton("Back", 40.0f, 26.0f, 130.0f, 44.0f, hitTest(40.0f, 26.0f, 130.0f, 44.0f, mousePos));
    renderer->drawText("CAMPAIGN MAP", 510.0f, 26.0f, 36, sf::Color(218, 165, 32));

    const char* actNames[5] = {
        "Act 1: Mapping",
        "Act 2: Escape Routes",
        "Act 3: Infrastructure",
        "Act 4: Planning",
        "Act 5: Network Limits"
    };

    const char* missionNames[5][2] = {
        {"1.1 Map the City", "1.2 Scout the Districts"},
        {"2.1 Fastest Escape", "2.2 Toll Trap"},
        {"3.1 Build the Tunnel", "3.2 Power the District"},
        {"4.1 Schedule the Heist", "4.2 Crew Assignment"},
        {"5.1 Find the Weak Point", "5.2 Escape Capacity"}
    };

    for (int a = 0; a < 5; ++a) {
        float rowY = 110.0f + static_cast<float>(a) * 116.0f;
        renderer->drawText(actNames[a], 48.0f, rowY + 26.0f, 22, sf::Color(200, 212, 228));

        for (int m = 0; m < 2; ++m) {
            float tileX = (m == 0) ? 340.0f : 790.0f;
            float tileW = 410.0f;
            float tileH = 86.0f;
            int actNum = a + 1;
            int missionNum = m + 1;
            int starState = scoreManager->getStars(actNum, missionNum);
            bool hovered = hitTest(tileX, rowY, tileW, tileH, mousePos);
            renderer->drawMissionTile(missionNames[a][m], tileX, rowY, tileW, tileH, starState, hovered);
        }
    }
}

void UIController::handleCampaignClick(sf::Vector2f pos) {
    if (hitTest(40.0f, 26.0f, 130.0f, 44.0f, pos)) {
        currentScreen = SCREEN_MENU;
        return;
    }

    for (int a = 0; a < 5; ++a) {
        float rowY = 110.0f + static_cast<float>(a) * 116.0f;
        for (int m = 0; m < 2; ++m) {
            float tileX = (m == 0) ? 340.0f : 790.0f;
            if (hitTest(tileX, rowY, 410.0f, 86.0f, pos)) {
                int actNum = a + 1;
                int missionNum = m + 1;
                if (scoreManager->isUnlocked(actNum, missionNum)) {
                    std::cout << "Selected mission " << actNum << "." << missionNum << "\n";
                }
                return;
            }
        }
    }
}
