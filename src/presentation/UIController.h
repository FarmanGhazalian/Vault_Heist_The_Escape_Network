#ifndef UI_CONTROLLER_H
#define UI_CONTROLLER_H

#include <SFML/Graphics.hpp>
#include "Renderer.h"
#include "AnimController.h"
#include "StatePanel.h"
#include "../application/ScoreManager.h"
#include "../application/LevelManager.h"

const int SCREEN_MENU = 0;
const int SCREEN_CAMPAIGN = 1;
const int SCREEN_INSTRUCTIONS = 2;
const int SCREEN_LEVEL = 3;
const int SCREEN_RESULT = 4;

class UIController {
public:
    UIController(Renderer* renderer, ScoreManager* scoreManager);
    ~UIController();
    void run();

private:
    Renderer* renderer;
    ScoreManager* scoreManager;
    AnimController* animController;
    StatePanel* statePanel;
    MissionData* currentMission;

    int currentScreen;
    int currentAct;
    int currentMissionNum;
    int selectedVertex;
    int activeTab;
    int activeTraversal;
    int cachedComponentCount;
    int bipartiteDemoMode;
    int currentQuestion;
    int playerAnswers[3];
    int questionFeedback;
    int lastStars;
    bool lastValid;
    int wrongFlashVertex;
    float wrongFlashTimer;
    bool routeHeatApplied;
    bool heatFailed;

    void drawMenu(sf::Vector2f mousePos);
    void handleMenuClick(sf::Vector2f pos);
    void drawCampaign(sf::Vector2f mousePos);
    void handleCampaignClick(sf::Vector2f pos);
    void drawInstructions(sf::Vector2f mousePos);
    void handleInstructionsClick(sf::Vector2f pos);
    void drawLevel(sf::Vector2f mousePos);
    void handleLevelClick(sf::Vector2f pos);
    void drawResult(sf::Vector2f mousePos);
    void handleResultClick(sf::Vector2f pos);

    void openMission(int act, int mission);
    void resetLevelState();
    void prepareTraversalSnapshots();
    void drawWrappedText(const char* text, float x, float y, int maxChars, int fontSize, sf::Color color);
    bool hitTest(float x, float y, float w, float h, sf::Vector2f pos) const;
};

#endif
