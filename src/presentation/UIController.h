#ifndef UI_CONTROLLER_H
#define UI_CONTROLLER_H

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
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
const int SCREEN_LOADING = 5;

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

    bool bfsDfsVisited[MAX_V];
    int bfsDfsVisitOrder[MAX_V];
    int bfsDfsVisitCount;
    int bfsDfsParentMap[MAX_V];
    int bfsDfsComponentsFound;
    bool bfsDfsCycleFound;
    int bfsDfsCycleEdge;
    bool bfsDfsAutoRunAll;
    int bfsDfsAnsComp;
    int bfsDfsAnsCycle;
    int bfsDfsVerifyFeedback;

    int dijkDist[MAX_V];
    int dijkParent[MAX_V];
    bool dijkSettled[MAX_V];
    int dijkSettledOrder[MAX_V];
    int dijkSettledCount;
    int dijkLastSettled;
    int dijkFeedback;
    bool dijkAutoRun;
    float dijkRunTimer;

    int bfPhase;
    int bfPass;
    int bfEdgeIdx;
    int bfDist[MAX_V];
    int bfParent[MAX_V];
    int bfHistoryCount;
    int bfHistPass[64];
    int bfHistEdge[64];
    int bfHistDist[64][MAX_V];
    int bfHistParent[64][MAX_V];
    int bfPathPos;
    int bfFeedback;
    bool bfAutoRun;
    float bfRunTimer;

    int bipColour[MAX_V];
    int bipSelectedColour;
    bool bipConflict;
    int bipConflictEdge;
    int bipMcqAnswer;
    int bipFeedback;

    bool tarjanPlayerBridge[MAX_E];
    bool tarjanPlayerArtic[MAX_V];
    int tarjanFeedback;

    int mfCap[MAX_V][MAX_V];
    int mfResidual[MAX_V][MAX_V];
    int mfFlow[MAX_V][MAX_V];
    int mfTotalFlow;
    int mfPath[MAX_V];
    int mfPathLen;
    int mfFeedback;
    bool mfDone;

    float loadingTimer;
    sf::SoundBuffer bgmBuffer;
    sf::SoundBuffer validBuffer;
    sf::SoundBuffer wrongBuffer;
    sf::SoundBuffer winBuffer;
    sf::Sound* bgmSound;
    sf::Sound* validSound;
    sf::Sound* wrongSound;
    sf::Sound* winSound;
    bool audioReady;
    char menuTestSummary[96];
    bool menuTestPassed;

    void initAudio();
    void playValidSound();
    void playWrongSound();
    void playWinSound();
    void drawStarShape(float cx, float cy, float outerR, float innerR, bool filled);
    void drawLoading();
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
    void commitFinishedComponent();
    int findNextUnvisitedVertex() const;
    bool isVertexVisitedInBfsDfs(int v) const;
    bool areAllVerticesVisited() const;
    void startNextComponent(int seedVertex);
    void advanceBfsDfsComponentStep(int fromIdx);
    void initDijkstraInteractive();
    void dijkSettleAndRelax(int u);
    void dijkCompleteMission();
    bool dijkStepOnce();
    void initBellmanFordInteractive();
    void recordBellmanFordHistory(int passNum, int edgeId);
    bool bfHasRelaxableInPass(int passNum, int startEdge, int& outEdge) const;
    void bfAdvanceAfterEdgeOrPass();
    void bfStepOneEdge();
    void initBipartiteInteractive();
    void syncBipartiteFromSnapshot();
    void initMaxFlowInteractive();
    void syncMaxFlowFromSnapshot();
    bool mfHasAugmentingPath() const;
    void drawNodeBadges(int vertexId, int distVal, bool settled, bool isStart, bool isGoal);
    void drawWrappedText(const char* text, float x, float y, int maxChars, int fontSize, sf::Color color);
    bool hitTest(float x, float y, float w, float h, sf::Vector2f pos) const;
};

#endif
