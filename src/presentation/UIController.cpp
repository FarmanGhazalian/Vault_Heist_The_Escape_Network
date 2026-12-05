#include "UIController.h"
#include "../application/Validator.h"
#include "../domain/GraphAlgorithms.h"
#include <iostream>
#include <optional>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <vector>

UIController::UIController(Renderer* renderer, ScoreManager* scoreManager)
    : renderer(renderer),
      scoreManager(scoreManager),
      animController(new AnimController()),
      statePanel(new StatePanel()),
      currentMission(nullptr),
      currentScreen(SCREEN_LOADING),
      currentAct(1),
      currentMissionNum(1),
      selectedVertex(-1),
      activeTab(0),
      activeTraversal(0),
      cachedComponentCount(0),
      bipartiteDemoMode(0),
      currentQuestion(0),
      questionFeedback(0),
      lastStars(0),
      lastValid(false),
      wrongFlashVertex(-1),
      wrongFlashTimer(0.0f),
      routeHeatApplied(false),
      heatFailed(false),
      bfsDfsVisitCount(0),
      bfsDfsComponentsFound(1),
      bfsDfsCycleFound(false),
      bfsDfsCycleEdge(-1),
      bfsDfsAutoRunAll(false),
      bfsDfsAnsComp(-1),
      bfsDfsAnsCycle(-1),
      bfsDfsVerifyFeedback(0),
      dijkSettledCount(0),
      dijkLastSettled(-1),
      dijkFeedback(0),
      dijkAutoRun(false),
      dijkRunTimer(0.0f),
      bfPhase(0),
      bfPass(1),
      bfEdgeIdx(0),
      bfHistoryCount(0),
      bfPathPos(1),
      bfFeedback(0),
      bfAutoRun(false),
      bfRunTimer(0.0f),
      bipSelectedColour(1),
      bipConflict(false),
      bipConflictEdge(-1),
      bipMcqAnswer(-1),
      bipFeedback(0),
      tarjanFeedback(0),
      mfTotalFlow(0),
      mfPathLen(0),
      mfFeedback(0),
      mfDone(false),
      loadingTimer(0.0f),
      bgmSound(nullptr),
      validSound(nullptr),
      wrongSound(nullptr),
      winSound(nullptr),
      audioReady(false),
      menuTestPassed(false) {
    menuTestSummary[0] = '\0';
    for (int i = 0; i < 3; ++i) {
        playerAnswers[i] = -1;
    }
    for (int i = 0; i < MAX_V; ++i) {
        bfsDfsVisited[i] = false;
        bfsDfsVisitOrder[i] = -1;
        bfsDfsParentMap[i] = -1;
        dijkDist[i] = INF_DIST;
        dijkParent[i] = -1;
        dijkSettled[i] = false;
        dijkSettledOrder[i] = -1;
        bfDist[i] = INF_DIST;
        bfParent[i] = -1;
        bipColour[i] = -1;
        tarjanPlayerArtic[i] = false;
    }
    for (int e = 0; e < MAX_E; ++e) {
        tarjanPlayerBridge[e] = false;
    }
    for (int i = 0; i < MAX_V; ++i) {
        mfPath[i] = -1;
        for (int j = 0; j < MAX_V; ++j) {
            mfCap[i][j] = 0;
            mfResidual[i][j] = 0;
            mfFlow[i][j] = 0;
        }
    }
    for (int r = 0; r < 64; ++r) {
        bfHistPass[r] = 0;
        bfHistEdge[r] = -1;
        for (int v = 0; v < MAX_V; ++v) {
            bfHistDist[r][v] = INF_DIST;
            bfHistParent[r][v] = -1;
        }
    }
    initAudio();
}

UIController::~UIController() {
    if (bgmSound != nullptr) {
        bgmSound->stop();
        delete bgmSound;
    }
    delete validSound;
    delete wrongSound;
    delete winSound;
    LevelManager::freeMission(currentMission);
    currentMission = nullptr;
    delete statePanel;
    delete animController;
}

void UIController::initAudio() {
    const unsigned int SR = 22050;
    const float TWO_PI = 6.2831853f;
    std::vector<sf::SoundChannel> monoMap{sf::SoundChannel::Mono};

    const unsigned int bgmSamplesCount = SR * 8;
    std::vector<std::int16_t> bgmSamples(bgmSamplesCount);
    const float chords[4][3] = {
        {220.0f, 261.63f, 329.63f},
        {174.61f, 220.0f, 261.63f},
        {130.81f, 196.00f, 261.63f},
        {196.00f, 246.94f, 293.66f}
    };
    for (unsigned int i = 0; i < bgmSamplesCount; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(SR);
        int cIdx = (i / (SR * 2)) % 4;
        float localT = static_cast<float>(i % (SR * 2)) / static_cast<float>(SR * 2);
        float env = std::sin(3.1415926f * localT);
        float pulse = 0.75f + 0.25f * std::sin(TWO_PI * 1.5f * t);
        float sig = std::sin(TWO_PI * chords[cIdx][0] * t) * 0.45f
                  + std::sin(TWO_PI * chords[cIdx][1] * t) * 0.30f
                  + std::sin(TWO_PI * chords[cIdx][2] * t) * 0.25f;
        bgmSamples[i] = static_cast<std::int16_t>(sig * env * pulse * 4200.0f);
    }

    const unsigned int validCount = static_cast<unsigned int>(SR * 0.14f);
    std::vector<std::int16_t> validSamples(validCount);
    for (unsigned int i = 0; i < validCount; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(SR);
        float freq = (t < 0.065f) ? 523.25f : 659.25f;
        float env = std::exp(-t * 18.0f);
        validSamples[i] = static_cast<std::int16_t>(std::sin(TWO_PI * freq * t) * env * 12000.0f);
    }

    const unsigned int wrongCount = static_cast<unsigned int>(SR * 0.18f);
    std::vector<std::int16_t> wrongSamples(wrongCount);
    for (unsigned int i = 0; i < wrongCount; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(SR);
        float freq = 190.0f - 300.0f * t;
        float env = std::exp(-t * 14.0f);
        float s1 = std::sin(TWO_PI * freq * t);
        float s2 = 0.4f * std::sin(TWO_PI * freq * 2.0f * t);
        wrongSamples[i] = static_cast<std::int16_t>((s1 + s2) * env * 11000.0f);
    }

    const unsigned int winCount = static_cast<unsigned int>(SR * 0.40f);
    std::vector<std::int16_t> winSamples(winCount);
    const float notes[4] = {523.25f, 659.25f, 783.99f, 1046.50f};
    for (unsigned int i = 0; i < winCount; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(SR);
        int nIdx = static_cast<int>(t / 0.10f);
        if (nIdx > 3) nIdx = 3;
        float localT = t - static_cast<float>(nIdx) * 0.10f;
        float env = std::exp(-localT * 10.0f);
        winSamples[i] = static_cast<std::int16_t>(std::sin(TWO_PI * notes[nIdx] * t) * env * 13000.0f);
    }

    if (bgmBuffer.loadFromSamples(bgmSamples.data(), bgmSamples.size(), 1, SR, monoMap) &&
        validBuffer.loadFromSamples(validSamples.data(), validSamples.size(), 1, SR, monoMap) &&
        wrongBuffer.loadFromSamples(wrongSamples.data(), wrongSamples.size(), 1, SR, monoMap) &&
        winBuffer.loadFromSamples(winSamples.data(), winSamples.size(), 1, SR, monoMap)) {
        bgmSound = new sf::Sound(bgmBuffer);
        bgmSound->setLooping(true);
        bgmSound->setVolume(20.0f);
        bgmSound->play();

        validSound = new sf::Sound(validBuffer);
        validSound->setVolume(55.0f);

        wrongSound = new sf::Sound(wrongBuffer);
        wrongSound->setVolume(60.0f);

        winSound = new sf::Sound(winBuffer);
        winSound->setVolume(60.0f);
        audioReady = true;
    }
}

void UIController::playValidSound() {
    if (audioReady && validSound != nullptr) {
        validSound->play();
    }
}

void UIController::playWrongSound() {
    if (audioReady && wrongSound != nullptr) {
        wrongSound->play();
    }
}

void UIController::playWinSound() {
    if (audioReady && winSound != nullptr) {
        winSound->play();
    }
}

void UIController::drawStarShape(float cx, float cy, float outerR, float innerR, bool filled) {
    sf::ConvexShape star(10);
    const float PI = 3.1415926f;
    for (int i = 0; i < 10; ++i) {
        float angle = -PI * 0.5f + static_cast<float>(i) * (PI / 5.0f);
        float r = (i % 2 == 0) ? outerR : innerR;
        star.setPoint(static_cast<std::size_t>(i),
                      {cx + std::cos(angle) * r, cy + std::sin(angle) * r});
    }
    if (filled) {
        star.setFillColor(sf::Color(255, 204, 45));
        star.setOutlineThickness(1.5f);
        star.setOutlineColor(sf::Color(218, 165, 32));
    } else {
        star.setFillColor(sf::Color(48, 56, 70));
        star.setOutlineThickness(1.5f);
        star.setOutlineColor(sf::Color(90, 102, 122));
    }
    renderer->getWindow().draw(star);
}

void UIController::drawLoading() {
    const float nx[5] = {220.0f, 430.0f, 640.0f, 850.0f, 1060.0f};
    const float ny[5] = {190.0f, 130.0f, 200.0f, 130.0f, 190.0f};
    for (int i = 0; i < 4; ++i) {
        renderer->drawEdge(nx[i], ny[i], nx[i + 1], ny[i + 1], VS_FRONTIER, "");
    }
    for (int i = 0; i < 5; ++i) {
        renderer->drawVertex(nx[i], ny[i], 14.0f, "", (i == 0 || i == 4) ? VS_ACCEPTED : VS_CURRENT);
    }

    renderer->drawText("VAULT HEIST", 440.0f, 265.0f, 58, sf::Color(218, 165, 32));
    renderer->drawText("THE ESCAPE NETWORK", 448.0f, 338.0f, 30, sf::Color(150, 195, 240));
    renderer->drawText("Initializing City Graph & Escape Protocols...", 412.0f, 415.0f, 20, sf::Color(195, 208, 226));

    float progress = loadingTimer / 2.2f;
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;

    sf::RectangleShape barBg({600.0f, 24.0f});
    barBg.setPosition({340.0f, 465.0f});
    barBg.setFillColor(sf::Color(24, 30, 42));
    barBg.setOutlineThickness(2.0f);
    barBg.setOutlineColor(sf::Color(70, 130, 180));
    renderer->getWindow().draw(barBg);

    sf::RectangleShape barFill({596.0f * progress, 20.0f});
    barFill.setPosition({342.0f, 467.0f});
    barFill.setFillColor(sf::Color(34, 185, 90));
    renderer->getWindow().draw(barFill);

    char pct[16];
    std::snprintf(pct, sizeof(pct), "%d%%", static_cast<int>(progress * 100.0f));
    renderer->drawText(pct, 622.0f, 502.0f, 18, sf::Color(220, 230, 244));
    renderer->drawText("Click anywhere to skip", 552.0f, 560.0f, 15, sf::Color(130, 145, 165));
}

bool UIController::hitTest(float x, float y, float w, float h, sf::Vector2f pos) const {
    return pos.x >= x && pos.x <= x + w && pos.y >= y && pos.y <= y + h;
}

void UIController::prepareTraversalSnapshots() {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return;
    }
    if (currentMission->algorithmType == ALGO_BFS_DFS) {
        scoreManager->startNonRouteMission();
        int comp[MAX_V];
        cachedComponentCount = GraphAlgorithms::countComponents(currentMission->graph, comp);
        StateSnapshotList* list = nullptr;
        if (activeTraversal == 0) {
            list = GraphAlgorithms::runBFS(currentMission->graph, currentMission->startVertex);
        } else {
            list = GraphAlgorithms::runDFS(currentMission->graph, currentMission->startVertex);
        }
        animController->setSnapshotList(list);
    } else if (currentMission->algorithmType == ALGO_DIJKSTRA) {
        scoreManager->startRouteMission(currentMission->referenceAnswer->totalCost);
        animController->setSnapshotList(nullptr);
    } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
        scoreManager->startNonRouteMission();
        animController->setSnapshotList(nullptr);
    } else if (currentMission->algorithmType == ALGO_KRUSKAL) {
        scoreManager->startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runKruskal(currentMission->graph);
        animController->setSnapshotList(list);
    } else if (currentMission->algorithmType == ALGO_PRIM) {
        scoreManager->startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runPrim(currentMission->graph, currentMission->startVertex);
        animController->setSnapshotList(list);
    } else if (currentMission->algorithmType == ALGO_TOPO) {
        scoreManager->startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runKahnTopologicalSort(currentMission->graph);
        animController->setSnapshotList(list);
    } else if (currentMission->algorithmType == ALGO_BIPARTITE) {
        scoreManager->startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runBipartiteBFS(currentMission->graph);
        animController->setSnapshotList(list);
    } else if (currentMission->algorithmType == ALGO_BRIDGES) {
        scoreManager->startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runBridgesArticulation(currentMission->graph);
        animController->setSnapshotList(list);
    } else if (currentMission->algorithmType == ALGO_MAXFLOW) {
        scoreManager->startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runEdmondsKarp(
            currentMission->graph, currentMission->startVertex, currentMission->endVertex);
        animController->setSnapshotList(list);
    } else {
        scoreManager->startNonRouteMission();
        animController->setSnapshotList(nullptr);
    }
}

void UIController::resetLevelState() {
    selectedVertex = -1;
    activeTab = 0;
    currentQuestion = 0;
    questionFeedback = 0;
    wrongFlashVertex = -1;
    wrongFlashTimer = 0.0f;
    routeHeatApplied = false;
    heatFailed = false;
    bfsDfsVisitCount = 0;
    bfsDfsComponentsFound = 1;
    bfsDfsCycleFound = false;
    bfsDfsCycleEdge = -1;
    bfsDfsAutoRunAll = false;
    bfsDfsAnsComp = -1;
    bfsDfsAnsCycle = -1;
    bfsDfsVerifyFeedback = 0;
    for (int i = 0; i < MAX_V; ++i) {
        bfsDfsVisited[i] = false;
        bfsDfsVisitOrder[i] = -1;
        bfsDfsParentMap[i] = -1;
        tarjanPlayerArtic[i] = false;
    }
    for (int e = 0; e < MAX_E; ++e) {
        tarjanPlayerBridge[e] = false;
    }
    tarjanFeedback = 0;
    for (int i = 0; i < 3; ++i) {
        playerAnswers[i] = -1;
    }
    scoreManager->resetMistakes();
    prepareTraversalSnapshots();
    initDijkstraInteractive();
    initBellmanFordInteractive();
    initBipartiteInteractive();
    initMaxFlowInteractive();
}

void UIController::initMaxFlowInteractive() {
    mfTotalFlow = 0;
    mfPathLen = 0;
    mfFeedback = 0;
    mfDone = false;
    for (int i = 0; i < MAX_V; ++i) {
        mfPath[i] = -1;
        for (int j = 0; j < MAX_V; ++j) {
            mfCap[i][j] = 0;
            mfResidual[i][j] = 0;
            mfFlow[i][j] = 0;
        }
    }
    if (currentMission != nullptr && currentMission->graph != nullptr &&
        currentMission->algorithmType == ALGO_MAXFLOW) {
        Graph* g = currentMission->graph;
        for (int e = 0; e < g->edgeCount(); ++e) {
            const Edge* ed = g->getEdge(e);
            if (ed != nullptr && ed->capacity > 0) {
                mfCap[ed->from][ed->to] += ed->capacity;
                mfResidual[ed->from][ed->to] += ed->capacity;
            }
        }
        mfPath[0] = currentMission->startVertex;
        mfPathLen = 1;
    }
}

void UIController::syncMaxFlowFromSnapshot() {
    const StateSnapshot* snap = animController->currentSnapshot();
    if (snap == nullptr || currentMission == nullptr || currentMission->graph == nullptr) {
        return;
    }
    int n = currentMission->graph->vertexCount();
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            mfFlow[i][j] = snap->flowMatrix[i][j];
            mfResidual[i][j] = mfCap[i][j] - mfFlow[i][j] + mfFlow[j][i];
        }
    }
    mfTotalFlow = snap->totalFlow;
    mfPathLen = 1;
    mfPath[0] = currentMission->startVertex;
    mfDone = !mfHasAugmentingPath();
}

bool UIController::mfHasAugmentingPath() const {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return false;
    }
    int n = currentMission->graph->vertexCount();
    int src = currentMission->startVertex;
    int snk = currentMission->endVertex;
    if (src < 0 || src >= n || snk < 0 || snk >= n) {
        return false;
    }
    bool seen[MAX_V];
    for (int i = 0; i < n; ++i) {
        seen[i] = false;
    }
    int q[MAX_V];
    int head = 0;
    int tail = 0;
    seen[src] = true;
    q[tail++] = src;
    while (head < tail) {
        int u = q[head++];
        if (u == snk) {
            return true;
        }
        for (int v = 0; v < n; ++v) {
            if (!seen[v] && mfResidual[u][v] > 0) {
                seen[v] = true;
                q[tail++] = v;
            }
        }
    }
    return false;
}

void UIController::initBipartiteInteractive() {
    for (int i = 0; i < MAX_V; ++i) {
        bipColour[i] = -1;
    }
    bipSelectedColour = 1;
    bipConflict = false;
    bipConflictEdge = -1;
    bipMcqAnswer = -1;
    bipFeedback = 0;
    if (currentMission != nullptr && currentMission->graph != nullptr &&
        currentMission->algorithmType == ALGO_BIPARTITE) {
        if (animController->getTotalCount() > 1) {
            animController->stepForward();
        }
        syncBipartiteFromSnapshot();
    }
}

void UIController::syncBipartiteFromSnapshot() {
    const StateSnapshot* snap = animController->currentSnapshot();
    if (snap == nullptr || currentMission == nullptr || currentMission->graph == nullptr) {
        return;
    }
    int n = currentMission->graph->vertexCount();
    for (int v = 0; v < n; ++v) {
        bipColour[v] = snap->colour[v];
    }
    bipConflict = snap->cycleFound;
    bipConflictEdge = snap->cycleEdge;
}

void UIController::initDijkstraInteractive() {
    dijkSettledCount = 0;
    dijkLastSettled = -1;
    dijkFeedback = 0;
    dijkAutoRun = false;
    dijkRunTimer = 0.0f;
    for (int i = 0; i < MAX_V; ++i) {
        dijkDist[i] = INF_DIST;
        dijkParent[i] = -1;
        dijkSettled[i] = false;
        dijkSettledOrder[i] = -1;
    }
    if (currentMission != nullptr && currentMission->graph != nullptr &&
        currentMission->algorithmType == ALGO_DIJKSTRA) {
        int src = currentMission->startVertex;
        if (src >= 0 && src < currentMission->graph->vertexCount()) {
            dijkDist[src] = 0;
            dijkSettleAndRelax(src);
        }
    }
}

void UIController::dijkSettleAndRelax(int u) {
    if (currentMission == nullptr || currentMission->graph == nullptr || u < 0) {
        return;
    }
    Graph* g = currentMission->graph;
    if (u >= g->vertexCount() || dijkSettled[u]) {
        return;
    }
    dijkSettled[u] = true;
    dijkSettledOrder[dijkSettledCount++] = u;
    dijkLastSettled = u;

    AdjNode* curr = g->getNeighbours(u);
    while (curr != nullptr) {
        int v = curr->to;
        if (!dijkSettled[v] && dijkDist[u] != INF_DIST &&
            dijkDist[u] + curr->weight < dijkDist[v]) {
            dijkDist[v] = dijkDist[u] + curr->weight;
            dijkParent[v] = u;
        }
        curr = curr->next;
    }
}

void UIController::dijkCompleteMission() {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return;
    }
    dijkAutoRun = false;
    Graph* g = currentMission->graph;
    const ReferenceAnswer* ref = currentMission->referenceAnswer;
    int pathBuf[MAX_V];
    int pathLen = GraphAlgorithms::reconstructPath(
        dijkParent, currentMission->startVertex, currentMission->endVertex, pathBuf);
    int reportedDist = dijkDist[currentMission->endVertex];
    if (!routeHeatApplied && reportedDist < INF_DIST) {
        scoreManager->addHeat(reportedDist);
        routeHeatApplied = true;
    }
    ValidationResult vr = Validator::validateShortestPath(
        pathBuf, pathLen, reportedDist,
        g, currentMission->startVertex, currentMission->endVertex, ref);
    heatFailed = scoreManager->isOver();
    lastValid = vr.valid && !heatFailed;
    lastStars = heatFailed ? 0 : scoreManager->computeStars(
        vr.valid, vr.optimal, reportedDist, ref->totalCost, scoreManager->getMistakes());
    scoreManager->setStars(currentAct, currentMissionNum, lastStars);
    currentScreen = SCREEN_RESULT;
}

bool UIController::dijkStepOnce() {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return false;
    }
    Graph* g = currentMission->graph;
    int n = g->vertexCount();
    int bestV = -1;
    int bestDist = INF_DIST;
    for (int v = 0; v < n; ++v) {
        if (!dijkSettled[v] && dijkDist[v] < bestDist) {
            bestDist = dijkDist[v];
            bestV = v;
        }
    }
    if (bestV < 0) {
        dijkAutoRun = false;
        return false;
    }
    dijkFeedback = 1;
    dijkSettleAndRelax(bestV);
    return true;
}

void UIController::initBellmanFordInteractive() {
    bfPhase = 0;
    bfPass = 1;
    bfEdgeIdx = 0;
    bfHistoryCount = 0;
    bfPathPos = 1;
    bfFeedback = 0;
    bfAutoRun = false;
    bfRunTimer = 0.0f;
    for (int i = 0; i < MAX_V; ++i) {
        bfDist[i] = INF_DIST;
        bfParent[i] = -1;
    }
    if (currentMission != nullptr && currentMission->graph != nullptr &&
        currentMission->algorithmType == ALGO_BELLMAN_FORD) {
        int src = currentMission->startVertex;
        if (src >= 0 && src < currentMission->graph->vertexCount()) {
            bfDist[src] = 0;
        }
        recordBellmanFordHistory(0, -1);
    }
}

void UIController::recordBellmanFordHistory(int passNum, int edgeId) {
    if (bfHistoryCount >= 64) {
        for (int r = 1; r < 64; ++r) {
            bfHistPass[r - 1] = bfHistPass[r];
            bfHistEdge[r - 1] = bfHistEdge[r];
            for (int v = 0; v < MAX_V; ++v) {
                bfHistDist[r - 1][v] = bfHistDist[r][v];
                bfHistParent[r - 1][v] = bfHistParent[r][v];
            }
        }
        bfHistoryCount = 63;
    }
    int idx = bfHistoryCount++;
    bfHistPass[idx] = passNum;
    bfHistEdge[idx] = edgeId;
    for (int v = 0; v < MAX_V; ++v) {
        bfHistDist[idx][v] = bfDist[v];
        bfHistParent[idx][v] = bfParent[v];
    }
}

bool UIController::bfHasRelaxableInPass(int passNum, int startEdge, int& outEdge) const {
    if (currentMission == nullptr || currentMission->graph == nullptr || passNum < 1) {
        return false;
    }
    Graph* g = currentMission->graph;
    int m = g->edgeCount();
    for (int e = startEdge; e < m; ++e) {
        const Edge* ed = g->getEdge(e);
        if (ed == nullptr) {
            continue;
        }
        if (bfDist[ed->from] != INF_DIST && bfDist[ed->from] + ed->weight < bfDist[ed->to]) {
            outEdge = e;
            return true;
        }
    }
    return false;
}

void UIController::bfAdvanceAfterEdgeOrPass() {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return;
    }
    Graph* g = currentMission->graph;
    int n = g->vertexCount();
    int nextE = -1;
    if (bfHasRelaxableInPass(bfPass, bfEdgeIdx, nextE)) {
        bfEdgeIdx = nextE;
        return;
    }
    while (bfPass < n - 1) {
        ++bfPass;
        bfEdgeIdx = 0;
        if (bfHasRelaxableInPass(bfPass, 0, nextE)) {
            bfEdgeIdx = nextE;
            return;
        }
    }
    bfPhase = 1;
    bfAutoRun = false;
}

void UIController::bfStepOneEdge() {
    if (currentMission == nullptr || currentMission->graph == nullptr || bfPhase != 0) {
        return;
    }
    Graph* g = currentMission->graph;
    int n = g->vertexCount();
    int m = g->edgeCount();
    if (bfPass > n - 1) {
        bfPhase = 1;
        bfAutoRun = false;
        return;
    }
    if (bfEdgeIdx < m) {
        const Edge* ed = g->getEdge(bfEdgeIdx);
        if (ed != nullptr && bfDist[ed->from] != INF_DIST &&
            bfDist[ed->from] + ed->weight < bfDist[ed->to]) {
            bfDist[ed->to] = bfDist[ed->from] + ed->weight;
            bfParent[ed->to] = ed->from;
            recordBellmanFordHistory(bfPass, bfEdgeIdx);
            bfFeedback = 1;
        } else {
            bfFeedback = 0;
        }
        ++bfEdgeIdx;
    }
    if (bfEdgeIdx >= m) {
        ++bfPass;
        bfEdgeIdx = 0;
        if (bfPass > n - 1) {
            bfPhase = 1;
            bfAutoRun = false;
        }
    }
}

void UIController::drawNodeBadges(int vertexId, int distVal, bool settled, bool isStart, bool isGoal) {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return;
    }
    const Vertex* vert = currentMission->graph->getVertex(vertexId);
    if (vert == nullptr) {
        return;
    }
    char dBadge[16];
    if (distVal >= INF_DIST) {
        std::snprintf(dBadge, sizeof(dBadge), "INF");
    } else {
        std::snprintf(dBadge, sizeof(dBadge), "%d", distVal);
    }
    sf::RectangleShape pill({48.0f, 20.0f});
    pill.setPosition({vert->x - 24.0f, vert->y - 48.0f});
    pill.setFillColor(sf::Color(22, 28, 38));
    pill.setOutlineThickness(1.5f);
    if (settled) {
        pill.setOutlineColor(sf::Color(34, 139, 34));
    } else if (distVal < INF_DIST) {
        pill.setOutlineColor(sf::Color(70, 130, 180));
    } else {
        pill.setOutlineColor(sf::Color(95, 105, 120));
    }
    renderer->getWindow().draw(pill);

    sf::Color txtCol = settled
        ? sf::Color(110, 220, 130)
        : ((distVal < INF_DIST) ? sf::Color(135, 195, 250) : sf::Color(165, 175, 190));
    renderer->drawText(dBadge, vert->x - (distVal >= INF_DIST ? 13.0f : 7.0f),
                       vert->y - 46.0f, 13, txtCol);

    if (isStart) {
        renderer->drawText("START", vert->x - 20.0f, vert->y + 27.0f, 12, sf::Color(34, 185, 90));
    } else if (isGoal) {
        renderer->drawText("GOAL", vert->x - 17.0f, vert->y + 27.0f, 12, sf::Color(90, 180, 245));
    }
}

void UIController::commitFinishedComponent() {
    const StateSnapshot* snap = animController->currentSnapshot();
    if (snap == nullptr) {
        return;
    }
    for (int i = 0; i < snap->visitedCount; ++i) {
        int v = snap->visitedVertices[i];
        if (v >= 0 && v < MAX_V && !bfsDfsVisited[v]) {
            bfsDfsVisited[v] = true;
            if (bfsDfsVisitCount < MAX_V) {
                bfsDfsVisitOrder[bfsDfsVisitCount++] = v;
            }
            if (snap->parentMap[v] >= 0) {
                bfsDfsParentMap[v] = snap->parentMap[v];
            }
        }
    }
    if (snap->cycleFound && !bfsDfsCycleFound) {
        bfsDfsCycleFound = true;
        bfsDfsCycleEdge = snap->cycleEdge;
    }
}

bool UIController::isVertexVisitedInBfsDfs(int v) const {
    if (v < 0 || v >= MAX_V) {
        return false;
    }
    if (bfsDfsVisited[v]) {
        return true;
    }
    const StateSnapshot* snap = animController->currentSnapshot();
    if (snap != nullptr) {
        for (int i = 0; i < snap->visitedCount; ++i) {
            if (snap->visitedVertices[i] == v) {
                return true;
            }
        }
    }
    return false;
}

int UIController::findNextUnvisitedVertex() const {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return -1;
    }
    int n = currentMission->graph->vertexCount();
    for (int v = 0; v < n; ++v) {
        if (!isVertexVisitedInBfsDfs(v)) {
            return v;
        }
    }
    return -1;
}

bool UIController::areAllVerticesVisited() const {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return false;
    }
    return animController->isFinished() && findNextUnvisitedVertex() == -1;
}

void UIController::startNextComponent(int seedVertex) {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return;
    }
    commitFinishedComponent();
    ++bfsDfsComponentsFound;
    StateSnapshotList* list = (activeTraversal == 0)
        ? GraphAlgorithms::runBFS(currentMission->graph, seedVertex)
        : GraphAlgorithms::runDFS(currentMission->graph, seedVertex);
    animController->setSnapshotList(list);
}

void UIController::advanceBfsDfsComponentStep(int fromIdx) {
    int total = animController->getTotalCount();
    if (total <= 0) {
        return;
    }
    int targetStep = (activeTraversal == 0) ? STEP_DEQUEUE : STEP_ENQUEUE;
    int stopIdx = fromIdx;
    for (int i = fromIdx + 1; i < total; ++i) {
        const StateSnapshot* s = animController->getSnapshotAt(i);
        if (s != nullptr && s->stepType == targetStep) {
            break;
        }
        stopIdx = i;
    }
    while (animController->getCurrentIndex() < stopIdx) {
        animController->stepForward();
    }
}

void UIController::openMission(int act, int mission) {
    LevelManager::freeMission(currentMission);
    currentMission = LevelManager::loadMission(act, mission);
    if (currentMission == nullptr) {
        return;
    }
    currentAct = act;
    currentMissionNum = mission;
    activeTraversal = 0;
    bipartiteDemoMode = 0;
    resetLevelState();
    currentScreen = SCREEN_LEVEL;
}

void UIController::drawWrappedText(const char* text, float x, float y, int maxChars, int fontSize, sf::Color color) {
    if (text == nullptr || text[0] == '\0') {
        return;
    }
    char line[128];
    int pos = 0;
    float curY = y;
    while (text[pos] != '\0') {
        int len = 0;
        int lastSpace = -1;
        while (text[pos + len] != '\0' && len < maxChars && len < 126) {
            if (text[pos + len] == ' ') {
                lastSpace = len;
            }
            ++len;
        }
        if (text[pos + len] != '\0' && lastSpace > 0) {
            len = lastSpace;
        }
        for (int i = 0; i < len; ++i) {
            line[i] = text[pos + i];
        }
        line[len] = '\0';
        renderer->drawText(line, x, curY, fontSize, color);
        curY += static_cast<float>(fontSize + 6);
        pos += len;
        while (text[pos] == ' ') {
            ++pos;
        }
    }
}

void UIController::run() {
    sf::RenderWindow& window = renderer->getWindow();
    sf::Clock frameClock;
    while (renderer->isOpen()) {
        float dt = frameClock.restart().asSeconds();
        if (wrongFlashTimer > 0.0f) {
            wrongFlashTimer -= dt;
            if (wrongFlashTimer <= 0.0f) {
                wrongFlashTimer = 0.0f;
                wrongFlashVertex = -1;
            }
        }

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                renderer->close();
            } else if (event->is<sf::Event::Resized>()) {
                window.setView(sf::View(sf::FloatRect({0.0f, 0.0f}, {1280.0f, 720.0f})));
            } else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (currentScreen == SCREEN_LOADING) {
                    currentScreen = SCREEN_MENU;
                } else if (keyPressed->code == sf::Keyboard::Key::U &&
                           keyPressed->control &&
                           keyPressed->shift) {
                    scoreManager->toggleUnlockAll();
                } else if (currentScreen == SCREEN_RESULT) {
                    bool hasNext = lastValid && !(currentAct == 5 && currentMissionNum == 2);
                    if (keyPressed->code == sf::Keyboard::Key::R) {
                        resetLevelState();
                        currentScreen = SCREEN_LEVEL;
                    } else if (keyPressed->code == sf::Keyboard::Key::N && hasNext) {
                        int nextAct = (currentMissionNum == 1) ? currentAct : (currentAct + 1);
                        int nextMis = (currentMissionNum == 1) ? 2 : 1;
                        openMission(nextAct, nextMis);
                    } else if (keyPressed->code == sf::Keyboard::Key::Escape) {
                        animController->setSnapshotList(nullptr);
                        LevelManager::freeMission(currentMission);
                        currentMission = nullptr;
                        scoreManager->startNonRouteMission();
                        currentScreen = SCREEN_CAMPAIGN;
                    }
                }
            } else if (const auto* mouseBtn = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseBtn->button == sf::Mouse::Button::Left) {
                    sf::Vector2f clickPos = window.mapPixelToCoords(mouseBtn->position);
                    if (currentScreen == SCREEN_LOADING) {
                        currentScreen = SCREEN_MENU;
                    } else if (currentScreen == SCREEN_MENU) {
                        handleMenuClick(clickPos);
                    } else if (currentScreen == SCREEN_CAMPAIGN) {
                        handleCampaignClick(clickPos);
                    } else if (currentScreen == SCREEN_INSTRUCTIONS) {
                        handleInstructionsClick(clickPos);
                    } else if (currentScreen == SCREEN_LEVEL) {
                        int prevMistakes = scoreManager->getMistakes();
                        int prevAnim = animController->getCurrentIndex();
                        int prevDijk = dijkSettledCount;
                        int prevBfHist = bfHistoryCount;
                        int prevBfPath = bfPathPos;
                        int prevBfPhase = bfPhase;
                        int prevQ = currentQuestion;
                        int prevMfPath = mfPathLen;
                        int prevMfFlow = mfTotalFlow;
                        int prevBipCol = 0;
                        int prevTarjan = 0;
                        for (int i = 0; i < MAX_V; ++i) {
                            if (bipColour[i] != -1) ++prevBipCol;
                            if (tarjanPlayerArtic[i]) ++prevTarjan;
                        }
                        for (int e = 0; e < MAX_E; ++e) {
                            if (tarjanPlayerBridge[e]) ++prevTarjan;
                        }

                        handleLevelClick(clickPos);

                        int curBipCol = 0;
                        int curTarjan = 0;
                        for (int i = 0; i < MAX_V; ++i) {
                            if (bipColour[i] != -1) ++curBipCol;
                            if (tarjanPlayerArtic[i]) ++curTarjan;
                        }
                        for (int e = 0; e < MAX_E; ++e) {
                            if (tarjanPlayerBridge[e]) ++curTarjan;
                        }

                        if (currentScreen == SCREEN_RESULT) {
                            if (lastValid) {
                                playWinSound();
                            } else {
                                playWrongSound();
                            }
                        } else if (scoreManager->getMistakes() > prevMistakes) {
                            playWrongSound();
                        } else if (animController->getCurrentIndex() > prevAnim ||
                                   dijkSettledCount > prevDijk ||
                                   bfHistoryCount > prevBfHist ||
                                   bfPathPos > prevBfPath ||
                                   bfPhase > prevBfPhase ||
                                   currentQuestion > prevQ ||
                                   curBipCol > prevBipCol ||
                                   curTarjan > prevTarjan ||
                                   mfPathLen > prevMfPath ||
                                   mfTotalFlow > prevMfFlow) {
                            playValidSound();
                        }
                    } else if (currentScreen == SCREEN_RESULT) {
                        handleResultClick(clickPos);
                    }
                }
            }
        }

        if (!renderer->isOpen()) {
            break;
        }

        if (currentScreen == SCREEN_LOADING) {
            loadingTimer += dt;
            if (loadingTimer >= 2.2f) {
                currentScreen = SCREEN_MENU;
            }
        } else if (currentScreen == SCREEN_LEVEL) {
            animController->update(dt);
            if (currentMission != nullptr &&
                currentMission->algorithmType == ALGO_BIPARTITE &&
                animController->getMode() == MODE_RUN) {
                syncBipartiteFromSnapshot();
            }
            if (currentMission != nullptr &&
                currentMission->algorithmType == ALGO_MAXFLOW &&
                animController->getMode() == MODE_RUN) {
                syncMaxFlowFromSnapshot();
            }
            if (currentMission != nullptr &&
                currentMission->algorithmType == ALGO_DIJKSTRA &&
                dijkAutoRun) {
                dijkRunTimer += dt;
                if (dijkRunTimer >= 0.45f) {
                    dijkRunTimer -= 0.45f;
                    if (!dijkStepOnce()) {
                        dijkAutoRun = false;
                    }
                }
            }
            if (currentMission != nullptr &&
                currentMission->algorithmType == ALGO_BELLMAN_FORD &&
                bfAutoRun &&
                bfPhase == 0) {
                bfRunTimer += dt;
                if (bfRunTimer >= 0.14f) {
                    bfRunTimer -= 0.14f;
                    bfStepOneEdge();
                }
            }
            if (currentMission != nullptr &&
                currentMission->algorithmType == ALGO_BFS_DFS &&
                bfsDfsAutoRunAll &&
                animController->isFinished()) {
                int nextSeed = findNextUnvisitedVertex();
                if (nextSeed >= 0) {
                    startNextComponent(nextSeed);
                    animController->startRun();
                } else {
                    bfsDfsAutoRunAll = false;
                }
            }
        }

        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        renderer->clear();
        if (currentScreen == SCREEN_LOADING) {
            drawLoading();
        } else if (currentScreen == SCREEN_MENU) {
            drawMenu(mousePos);
        } else if (currentScreen == SCREEN_CAMPAIGN) {
            drawCampaign(mousePos);
        } else if (currentScreen == SCREEN_INSTRUCTIONS) {
            drawInstructions(mousePos);
        } else if (currentScreen == SCREEN_LEVEL) {
            drawLevel(mousePos);
        } else if (currentScreen == SCREEN_RESULT) {
            drawResult(mousePos);
        }
        renderer->display();
    }
}

extern int runAllHeadlessTests();

void UIController::drawMenu(sf::Vector2f mousePos) {
    renderer->drawText("VAULT HEIST", 470.0f, 100.0f, 52, sf::Color(218, 165, 32));
    renderer->drawText("The Escape Network", 495.0f, 168.0f, 28, sf::Color(180, 195, 215));

    renderer->drawButton("Start Campaign", 490.0f, 265.0f, 300.0f, 54.0f, hitTest(490.0f, 265.0f, 300.0f, 54.0f, mousePos));
    renderer->drawButton("Instructions", 490.0f, 335.0f, 300.0f, 54.0f, hitTest(490.0f, 335.0f, 300.0f, 54.0f, mousePos));
    renderer->drawButton("Run Test Cases", 490.0f, 405.0f, 300.0f, 54.0f, hitTest(490.0f, 405.0f, 300.0f, 54.0f, mousePos));
    renderer->drawButton("Exit", 490.0f, 475.0f, 300.0f, 54.0f, hitTest(490.0f, 475.0f, 300.0f, 54.0f, mousePos));

    if (menuTestSummary[0] != '\0') {
        renderer->drawText(menuTestSummary, 395.0f, 558.0f, 18,
                           menuTestPassed ? sf::Color(34, 185, 90) : sf::Color(220, 40, 60));
    }
}

void UIController::handleMenuClick(sf::Vector2f pos) {
    if (hitTest(490.0f, 265.0f, 300.0f, 54.0f, pos)) {
        currentScreen = SCREEN_CAMPAIGN;
    } else if (hitTest(490.0f, 335.0f, 300.0f, 54.0f, pos)) {
        currentScreen = SCREEN_INSTRUCTIONS;
    } else if (hitTest(490.0f, 405.0f, 300.0f, 54.0f, pos)) {
        int res = runAllHeadlessTests();
        menuTestPassed = (res == 0);
        if (menuTestPassed) {
            std::snprintf(menuTestSummary, sizeof(menuTestSummary),
                          "All 113 test checks PASSED! (Check CLI console for details)");
            playWinSound();
        } else {
            std::snprintf(menuTestSummary, sizeof(menuTestSummary),
                          "Some test checks FAILED! (Check CLI console for details)");
            playWrongSound();
        }
    } else if (hitTest(490.0f, 475.0f, 300.0f, 54.0f, pos)) {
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
    renderer->drawText("CAMPAIGN NETWORK", 445.0f, 24.0f, 36, sf::Color(218, 165, 32));
    char progBuf[64];
    std::snprintf(progBuf, sizeof(progBuf), "Stars: %d / 30   |   Cleared: %d / 10",
                  scoreManager->getTotalStars(), scoreManager->getCompletedCount());
    renderer->drawText(progBuf, 845.0f, 32.0f, 20, sf::Color(200, 214, 232));
    renderer->drawText(scoreManager->isAllUnlocked()
                           ? "Ctrl+Shift+U: Lock Unearned Levels"
                           : "Ctrl+Shift+U: Unlock All Levels",
                       845.0f, 60.0f, 15,
                       scoreManager->isAllUnlocked() ? sf::Color(218, 165, 32) : sf::Color(145, 160, 180));

    renderer->drawPanel(40.0f, 102.0f, 1200.0f, 586.0f, "Escape Progression Graph");

    const float nodeX[10] = {160.0f, 400.0f, 640.0f, 880.0f, 1120.0f, 1120.0f, 880.0f, 640.0f, 400.0f, 160.0f};
    const float nodeY[10] = {245.0f, 245.0f, 245.0f, 245.0f, 245.0f, 495.0f, 495.0f, 495.0f, 495.0f, 495.0f};
    const char* shortCodes[10] = {"1.1", "1.2", "2.1", "2.2", "3.1", "3.2", "4.1", "4.2", "5.1", "5.2"};
    const char* shortTitles[10] = {
        "Map the City", "Scout Districts", "Fastest Escape", "Toll Trap", "Build Tunnel",
        "Power District", "Schedule Heist", "Crew Assign", "Weak Point", "Escape Flow"
    };

    for (int i = 0; i < 9; ++i) {
        int a1 = (i / 2) + 1;
        int m1 = (i % 2) + 1;
        int a2 = ((i + 1) / 2) + 1;
        int m2 = ((i + 1) % 2) + 1;
        int s1 = scoreManager->getStars(a1, m1);
        int s2 = scoreManager->getStars(a2, m2);
        int es = VS_UNVISITED;
        if (s1 >= 1 && s2 >= 1) {
            es = VS_ACCEPTED;
        } else if (s1 >= 1 || s2 >= 0) {
            es = VS_FRONTIER;
        }
        renderer->drawEdge(nodeX[i], nodeY[i], nodeX[i + 1], nodeY[i + 1], es, "", true);
    }

    for (int i = 0; i < 10; ++i) {
        int actNum = (i / 2) + 1;
        int missionNum = (i % 2) + 1;
        int starState = scoreManager->getStars(actNum, missionNum);
        float dx = mousePos.x - nodeX[i];
        float dy = mousePos.y - nodeY[i];
        bool hovered = (dx * dx + dy * dy <= 38.0f * 38.0f);

        for (int k = 0; k < 3; ++k) {
            float sx = nodeX[i] + static_cast<float>(k - 1) * 26.0f;
            float sy = nodeY[i] - 58.0f;
            bool earned = (starState > 0 && k < starState);
            drawStarShape(sx, sy, 11.0f, 4.8f, earned);
        }

        sf::CircleShape circle(36.0f);
        circle.setPosition({nodeX[i] - 36.0f, nodeY[i] - 36.0f});
        if (starState < 0) {
            circle.setFillColor(sf::Color(70, 76, 88));
            circle.setOutlineThickness(2.0f);
            circle.setOutlineColor(sf::Color(110, 118, 130));
        } else if (starState == 0) {
            circle.setFillColor(hovered ? sf::Color(50, 74, 110) : sf::Color(34, 52, 78));
            circle.setOutlineThickness(hovered ? 3.5f : 2.5f);
            circle.setOutlineColor(hovered ? sf::Color(218, 165, 32) : sf::Color(70, 130, 180));
        } else {
            circle.setFillColor(hovered ? sf::Color(34, 128, 70) : sf::Color(24, 96, 52));
            circle.setOutlineThickness(hovered ? 3.5f : 2.5f);
            circle.setOutlineColor(hovered ? sf::Color(218, 165, 32) : sf::Color(34, 185, 90));
        }
        renderer->getWindow().draw(circle);

        renderer->drawText(shortCodes[i], nodeX[i] - 15.0f, nodeY[i] - 13.0f, 21,
                           (starState < 0) ? sf::Color(175, 182, 195) : sf::Color(240, 246, 255));
        renderer->drawText(shortTitles[i], nodeX[i] - 52.0f, nodeY[i] + 44.0f, 15,
                           (starState < 0) ? sf::Color(135, 144, 160) : sf::Color(215, 226, 242));
    }
}

void UIController::handleCampaignClick(sf::Vector2f pos) {
    if (hitTest(40.0f, 26.0f, 130.0f, 44.0f, pos)) {
        currentScreen = SCREEN_MENU;
        return;
    }

    const float nodeX[10] = {160.0f, 400.0f, 640.0f, 880.0f, 1120.0f, 1120.0f, 880.0f, 640.0f, 400.0f, 160.0f};
    const float nodeY[10] = {245.0f, 245.0f, 245.0f, 245.0f, 245.0f, 495.0f, 495.0f, 495.0f, 495.0f, 495.0f};
    for (int i = 0; i < 10; ++i) {
        float dx = pos.x - nodeX[i];
        float dy = pos.y - nodeY[i];
        if (dx * dx + dy * dy <= 38.0f * 38.0f) {
            int actNum = (i / 2) + 1;
            int missionNum = (i % 2) + 1;
            if (scoreManager->isUnlocked(actNum, missionNum)) {
                openMission(actNum, missionNum);
            }
            return;
        }
    }
}

void UIController::drawLevel(sf::Vector2f mousePos) {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return;
    }

    renderer->drawButton("Back", 20.0f, 12.0f, 110.0f, 38.0f, hitTest(20.0f, 12.0f, 110.0f, 38.0f, mousePos));
    renderer->drawText(currentMission->missionTitle, 150.0f, 14.0f, 28, sf::Color(218, 165, 32));

    if (scoreManager->isRoute()) {
        renderer->drawHeatBar(520.0f, 14.0f, 340.0f, 34.0f, scoreManager->getHeat(), scoreManager->getHeatCapacity());
    }

    renderer->drawPanel(20.0f, 80.0f, 850.0f, 480.0f, "City Network");
    renderer->drawLegend(260.0f, 92.0f);

    Graph* g = currentMission->graph;
    const StateSnapshot* snap = animController->currentSnapshot();

    bool sinkSettled = false;
    int routePath[MAX_V];
    int routeLen = 0;
    if (currentMission->algorithmType == ALGO_DIJKSTRA) {
        sinkSettled = (currentMission->endVertex >= 0 && currentMission->endVertex < g->vertexCount() &&
                       dijkSettled[currentMission->endVertex]);
        if (sinkSettled) {
            routeLen = GraphAlgorithms::reconstructPath(
                dijkParent, currentMission->startVertex, currentMission->endVertex, routePath);
        }
    } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD && bfPhase == 2) {
        const ReferenceAnswer* ref = currentMission->referenceAnswer;
        if (ref != nullptr) {
            routeLen = (bfPathPos <= ref->pathLength) ? bfPathPos : ref->pathLength;
            for (int i = 0; i < routeLen; ++i) {
                routePath[i] = ref->pathVertices[i];
            }
        }
    }

    for (int e = 0; e < g->edgeCount(); ++e) {
        const Edge* edge = g->getEdge(e);
        const Vertex* vf = g->getVertex(edge->from);
        const Vertex* vt = g->getVertex(edge->to);
        if (vf != nullptr && vt != nullptr) {
            int es = VS_UNVISITED;
            if (snap != nullptr) {
                if (currentMission->algorithmType == ALGO_BFS_DFS) {
                    if ((bfsDfsCycleFound && e == bfsDfsCycleEdge) ||
                        (snap->cycleFound && e == snap->cycleEdge)) {
                        es = VS_REJECTED;
                    } else if (e == snap->highlightEdge) {
                        es = (snap->stepType == STEP_ENQUEUE) ? VS_FRONTIER : VS_CURRENT;
                    }
                } else if (currentMission->algorithmType == ALGO_DIJKSTRA) {
                    if (sinkSettled) {
                        bool onRoute = false;
                        for (int k = 0; k < routeLen - 1; ++k) {
                            if (edge->from == routePath[k] && edge->to == routePath[k + 1]) {
                                onRoute = true;
                                break;
                            }
                        }
                        if (onRoute) {
                            es = VS_ACCEPTED;
                        }
                    } else if (dijkSettled[edge->to] && dijkParent[edge->to] == edge->from) {
                        es = VS_ACCEPTED;
                    } else if (dijkLastSettled >= 0 && edge->from == dijkLastSettled && !dijkSettled[edge->to]) {
                        es = VS_FRONTIER;
                    }
                } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
                    bool onRoute = false;
                    for (int k = 0; k < routeLen - 1; ++k) {
                        if (edge->from == routePath[k] && edge->to == routePath[k + 1]) {
                            onRoute = true;
                            break;
                        }
                    }
                    if (onRoute) {
                        es = VS_ACCEPTED;
                    } else if (bfDist[edge->to] < INF_DIST && bfParent[edge->to] == edge->from) {
                        es = VS_VISITED;
                    }
                } else if (currentMission->algorithmType == ALGO_KRUSKAL ||
                           currentMission->algorithmType == ALGO_PRIM) {
                    bool inMst = false;
                    for (int k = 0; k < snap->mstEdgeCount; ++k) {
                        if (snap->mstEdges[k] == e) {
                            inMst = true;
                            break;
                        }
                    }
                    bool isCandidate = false;
                    if (currentMission->algorithmType == ALGO_PRIM) {
                        for (int k = 0; k < snap->queueSize; ++k) {
                            if (snap->queueContents[k] == e) {
                                isCandidate = true;
                                break;
                            }
                        }
                    }
                    if (snap->stepType == STEP_REJECT && e == snap->highlightEdge) {
                        es = VS_REJECTED;
                    } else if (inMst) {
                        es = VS_ACCEPTED;
                    } else if (e == snap->highlightEdge) {
                        es = VS_CURRENT;
                    } else if (isCandidate) {
                        es = VS_FRONTIER;
                    }
                } else if (currentMission->algorithmType == ALGO_TOPO) {
                    if (snap->cycleFound && e == snap->cycleEdge) {
                        es = VS_REJECTED;
                    } else if (e == snap->highlightEdge) {
                        es = VS_CURRENT;
                    }
                } else if (currentMission->algorithmType == ALGO_BIPARTITE) {
                    if (bipConflict && e == bipConflictEdge) {
                        es = VS_REJECTED;
                    } else if (snap != nullptr && e == snap->highlightEdge) {
                        es = VS_CURRENT;
                    }
                } else if (currentMission->algorithmType == ALGO_BRIDGES) {
                    if (tarjanPlayerBridge[e]) {
                        es = VS_ACCEPTED;
                    } else if (snap != nullptr && e == snap->highlightEdge) {
                        es = VS_CURRENT;
                    }
                } else if (currentMission->algorithmType == ALGO_MAXFLOW) {
                    bool onTrace = false;
                    for (int k = 0; k < mfPathLen - 1; ++k) {
                        if ((mfPath[k] == edge->from && mfPath[k + 1] == edge->to) ||
                            (mfPath[k] == edge->to && mfPath[k + 1] == edge->from)) {
                            onTrace = true;
                            break;
                        }
                    }
                    int fVal = mfFlow[edge->from][edge->to];
                    if (onTrace) {
                        es = VS_CURRENT;
                    } else if (edge->capacity > 0 && fVal == edge->capacity) {
                        es = VS_ACCEPTED;
                    } else if (fVal > 0) {
                        es = VS_VISITED;
                    }
                }
            }
            char wBuf[16];
            wBuf[0] = '\0';
            if (currentMission->algorithmType == ALGO_DIJKSTRA ||
                currentMission->algorithmType == ALGO_BELLMAN_FORD ||
                currentMission->algorithmType == ALGO_KRUSKAL ||
                currentMission->algorithmType == ALGO_PRIM) {
                std::snprintf(wBuf, sizeof(wBuf), "%d", edge->weight);
            } else if (currentMission->algorithmType == ALGO_MAXFLOW) {
                int fVal = mfFlow[edge->from][edge->to];
                std::snprintf(wBuf, sizeof(wBuf), "%d/%d", fVal, edge->capacity);
            }
            renderer->drawEdge(vf->x, vf->y, vt->x, vt->y, es, wBuf, edge->directed);
        }
    }

    for (int v = 0; v < g->vertexCount(); ++v) {
        const Vertex* vert = g->getVertex(v);
        if (vert != nullptr) {
            int vs = VS_UNVISITED;
            if (currentMission->algorithmType == ALGO_REPRESENTATION) {
                vs = (v == selectedVertex) ? VS_CURRENT : VS_UNVISITED;
            } else if (v == wrongFlashVertex && wrongFlashTimer > 0.0f) {
                vs = VS_REJECTED;
            } else if (currentMission->algorithmType == ALGO_DIJKSTRA) {
                if (sinkSettled) {
                    bool onRoute = false;
                    for (int k = 0; k < routeLen; ++k) {
                        if (routePath[k] == v) {
                            onRoute = true;
                            break;
                        }
                    }
                    vs = onRoute ? VS_ACCEPTED : (dijkSettled[v] ? VS_VISITED : VS_UNVISITED);
                } else {
                    vs = dijkSettled[v] ? VS_ACCEPTED : VS_UNVISITED;
                }
            } else if (currentMission->algorithmType == ALGO_BIPARTITE) {
                if (bipConflict && snap != nullptr && v == snap->highlightVertex) {
                    vs = VS_REJECTED;
                } else if (bipColour[v] == 0) {
                    vs = VS_FRONTIER;
                } else if (bipColour[v] == 1) {
                    vs = VS_ACCEPTED;
                }
            } else if (snap != nullptr && currentMission->algorithmType == ALGO_BRIDGES) {
                for (int i = 0; i < snap->visitedCount; ++i) {
                    if (snap->visitedVertices[i] == v) {
                        vs = VS_VISITED;
                        break;
                    }
                }
                if (v == snap->highlightVertex) {
                    vs = VS_CURRENT;
                }
                if (tarjanPlayerArtic[v]) {
                    vs = VS_ACCEPTED;
                }
            } else if (currentMission->algorithmType == ALGO_MAXFLOW) {
                if (mfDone && snap != nullptr && snap->stepType == STEP_DONE) {
                    vs = (snap->colour[v] == 1) ? VS_FRONTIER : VS_VISITED;
                } else {
                    for (int i = 0; i < mfPathLen; ++i) {
                        if (mfPath[i] == v) {
                            vs = (i == mfPathLen - 1) ? VS_CURRENT : VS_ACCEPTED;
                            break;
                        }
                    }
                }
            } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
                if (v == wrongFlashVertex && wrongFlashTimer > 0.0f) {
                    vs = VS_REJECTED;
                } else if (bfPhase == 2) {
                    vs = (bfDist[v] < INF_DIST) ? VS_FRONTIER : VS_UNVISITED;
                    for (int k = 0; k < routeLen; ++k) {
                        if (routePath[k] == v) {
                            vs = VS_ACCEPTED;
                            break;
                        }
                    }
                } else if (bfDist[v] < INF_DIST) {
                    vs = (v == currentMission->startVertex) ? VS_ACCEPTED : VS_FRONTIER;
                }
            } else if (snap != nullptr) {
                if (currentMission->algorithmType == ALGO_BFS_DFS && bfsDfsVisited[v]) {
                    vs = VS_VISITED;
                }
                for (int i = 0; i < snap->visitedCount; ++i) {
                    if (snap->visitedVertices[i] == v) {
                        vs = VS_VISITED;
                        break;
                    }
                }
                for (int i = 0; i < snap->queueSize; ++i) {
                    if (snap->queueContents[i] == v && vs != VS_VISITED) {
                        vs = VS_FRONTIER;
                        break;
                    }
                }
                if (v == snap->highlightVertex) {
                    vs = VS_CURRENT;
                }
            }
            renderer->drawVertex(vert->x, vert->y, 24.0f, vert->label, vs);
            if (currentMission->algorithmType == ALGO_DIJKSTRA) {
                drawNodeBadges(v, dijkDist[v], dijkSettled[v],
                               v == currentMission->startVertex, v == currentMission->endVertex);
            } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
                bool onFinalRoute = false;
                if (bfPhase == 2) {
                    for (int k = 0; k < routeLen; ++k) {
                        if (routePath[k] == v) {
                            onFinalRoute = true;
                            break;
                        }
                    }
                }
                drawNodeBadges(v, bfDist[v],
                               (v == currentMission->startVertex) || onFinalRoute,
                               v == currentMission->startVertex, v == currentMission->endVertex);
            }
        }
    }

    if (currentMission->algorithmType == ALGO_REPRESENTATION) {
        if (selectedVertex >= 0 && selectedVertex < g->vertexCount()) {
            const Vertex* sv = g->getVertex(selectedVertex);
            char info[128];
            int deg = 0;
            char nbrs[64];
            int nPos = 0;
            AdjNode* curr = g->getNeighbours(selectedVertex);
            while (curr != nullptr) {
                ++deg;
                const Vertex* nv = g->getVertex(curr->to);
                if (nv != nullptr && nPos < 56) {
                    if (nPos > 0) {
                        nbrs[nPos++] = ',';
                        nbrs[nPos++] = ' ';
                    }
                    int k = 0;
                    while (nv->label[k] != '\0' && nPos < 62) {
                        nbrs[nPos++] = nv->label[k++];
                    }
                }
                curr = curr->next;
            }
            nbrs[nPos] = '\0';
            std::snprintf(info, sizeof(info), "Selected %s | Degree: %d | Neighbours: %s",
                          sv->label, deg, (nPos > 0) ? nbrs : "None");
            renderer->drawText(info, 36.0f, 524.0f, 18, sf::Color(218, 165, 32));
        } else {
            renderer->drawText("Click a vertex to inspect its degree and neighbours.", 36.0f, 524.0f, 17, sf::Color(160, 172, 188));
        }

        renderer->drawButton("List", 886.0f, 80.0f, 118.0f, 34.0f,
                             activeTab == 0 || hitTest(886.0f, 80.0f, 118.0f, 34.0f, mousePos));
        renderer->drawButton("Matrix", 1014.0f, 80.0f, 118.0f, 34.0f,
                             activeTab == 1 || hitTest(1014.0f, 80.0f, 118.0f, 34.0f, mousePos));
        renderer->drawButton("Edges", 1142.0f, 80.0f, 118.0f, 34.0f,
                             activeTab == 2 || hitTest(1142.0f, 80.0f, 118.0f, 34.0f, mousePos));

        char lineBuf[8][80];
        const char* linePtrs[8];
        int lineCount = 0;

        if (activeTab == 0) {
            int vc = g->vertexCount();
            for (int v = 0; v < vc && lineCount < 8; ++v) {
                const Vertex* vert = g->getVertex(v);
                int p = std::snprintf(lineBuf[lineCount], 80, "%s:", vert->label);
                AdjNode* curr = g->getNeighbours(v);
                while (curr != nullptr && p < 74) {
                    const Vertex* nv = g->getVertex(curr->to);
                    if (nv != nullptr) {
                        p += std::snprintf(lineBuf[lineCount] + p, 80 - p, " %s", nv->label);
                    }
                    curr = curr->next;
                }
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }
            statePanel->draw(renderer, 886.0f, 120.0f, 374.0f, 232.0f, "Adjacency List", linePtrs, lineCount);
        } else if (activeTab == 1) {
            int vc = g->vertexCount();
            int p = std::snprintf(lineBuf[0], 80, "   ");
            for (int j = 0; j < vc && p < 74; ++j) {
                p += std::snprintf(lineBuf[0] + p, 80 - p, " %s", g->getVertex(j)->label);
            }
            linePtrs[0] = lineBuf[0];
            lineCount = 1;

            for (int i = 0; i < vc && lineCount < 8; ++i) {
                int row[MAX_V];
                for (int j = 0; j < vc; ++j) {
                    row[j] = 0;
                }
                AdjNode* curr = g->getNeighbours(i);
                while (curr != nullptr) {
                    row[curr->to] = 1;
                    curr = curr->next;
                }
                int rp = std::snprintf(lineBuf[lineCount], 80, "%s: ", g->getVertex(i)->label);
                for (int j = 0; j < vc && rp < 74; ++j) {
                    rp += std::snprintf(lineBuf[lineCount] + rp, 80 - rp, " %d", row[j]);
                }
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }
            statePanel->draw(renderer, 886.0f, 120.0f, 374.0f, 232.0f, "Adjacency Matrix", linePtrs, lineCount);
        } else {
            int ec = g->edgeCount();
            int idx = 0;
            while (idx < ec && lineCount < 8) {
                int p = 0;
                for (int k = 0; k < 2 && idx < ec; ++k, ++idx) {
                    const Edge* ed = g->getEdge(idx);
                    const Vertex* vf = g->getVertex(ed->from);
                    const Vertex* vt = g->getVertex(ed->to);
                    if (vf != nullptr && vt != nullptr && p < 70) {
                        p += std::snprintf(lineBuf[lineCount] + p, 80 - p, "(%s,%s)  ", vf->label, vt->label);
                    }
                }
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }
            statePanel->draw(renderer, 886.0f, 120.0f, 374.0f, 232.0f, "Edge List", linePtrs, lineCount);
        }

        if (currentMission->referenceAnswer->explanation[0] == 'T') {
            renderer->drawPanel(886.0f, 364.0f, 374.0f, 196.0f, "Mission Status");
            renderer->drawText("TODO: implemented in a later slice.", 900.0f, 420.0f, 16, sf::Color(200, 210, 224));
        } else {
            renderer->drawPanel(886.0f, 364.0f, 374.0f, 196.0f, "Knowledge Check");
            renderer->drawText(LevelManager::getQuestionText(currentQuestion), 900.0f, 400.0f, 16, sf::Color(235, 240, 248));

            for (int opt = 0; opt < 4; ++opt) {
                float bx = (opt % 2 == 0) ? 900.0f : 1086.0f;
                float by = (opt < 2) ? 436.0f : 484.0f;
                renderer->drawButton(LevelManager::getOptionText(currentQuestion, opt),
                                     bx, by, 160.0f, 38.0f, hitTest(bx, by, 160.0f, 38.0f, mousePos));
            }

            if (questionFeedback == 2) {
                renderer->drawText("Wrong X - try again", 900.0f, 530.0f, 16, sf::Color(220, 20, 60));
            }
        }

        renderer->drawDisabledButton("Step (N/A)", 20.0f, 662.0f, 140.0f, 42.0f);
        renderer->drawDisabledButton("Run (N/A)", 174.0f, 662.0f, 140.0f, 42.0f);
    } else if (currentMission->algorithmType == ALGO_BFS_DFS) {
        bool allDone = areAllVerticesVisited();
        bool needNextComp = animController->isFinished() && !allDone;

        if (allDone) {
            renderer->drawText("All districts scouted! Answer Q1 & Q2 on the right to complete.",
                               36.0f, 524.0f, 17, sf::Color(34, 139, 34));
        } else if (questionFeedback == 2) {
            renderer->drawText("Wrong vertex X - check the queue/stack order!", 36.0f, 524.0f, 17, sf::Color(220, 20, 60));
        } else if (needNextComp) {
            renderer->drawText("Component complete! Click any unvisited vertex to scout the next component.",
                               36.0f, 524.0f, 16, sf::Color(218, 165, 32));
        } else {
            renderer->drawText("Click the next vertex to advance, or press Step / Run.", 36.0f, 524.0f, 17, sf::Color(160, 172, 188));
        }

        renderer->drawButton("BFS (Queue)", 886.0f, 80.0f, 182.0f, 34.0f,
                             activeTraversal == 0 || hitTest(886.0f, 80.0f, 182.0f, 34.0f, mousePos));
        renderer->drawButton("DFS (Stack)", 1078.0f, 80.0f, 182.0f, 34.0f,
                             activeTraversal == 1 || hitTest(1078.0f, 80.0f, 182.0f, 34.0f, mousePos));

        char lineBuf[9][80];
        const char* linePtrs[9];
        int lineCount = 0;

        if (snap != nullptr) {
            const char* stepName = "INIT";
            if (snap->stepType == STEP_DEQUEUE) stepName = "DEQUEUE";
            else if (snap->stepType == STEP_ENQUEUE) stepName = (activeTraversal == 0) ? "ENQUEUE" : "PUSH";
            else if (snap->stepType == STEP_VISIT) stepName = (activeTraversal == 0) ? "VISIT" : "POP";
            else if (snap->stepType == STEP_CYCLE_FOUND) stepName = "CYCLE DETECTED";
            else if (snap->stepType == STEP_DONE) stepName = "DONE";

            std::snprintf(lineBuf[lineCount], 80, "Step %d / %d  (%s)",
                          animController->getCurrentIndex() + 1, animController->getTotalCount(), stepName);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            int qp = std::snprintf(lineBuf[lineCount], 80, "%s:", (activeTraversal == 0) ? "Queue" : "Stack");
            for (int i = 0; i < snap->queueSize && qp < 72; ++i) {
                const Vertex* qv = g->getVertex(snap->queueContents[i]);
                if (qv != nullptr) {
                    qp += std::snprintf(lineBuf[lineCount] + qp, 80 - qp, " %s", qv->label);
                }
            }
            if (snap->queueSize == 0) {
                std::snprintf(lineBuf[lineCount] + qp, 80 - qp, " [empty]");
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            int vp = std::snprintf(lineBuf[lineCount], 80, "Visited:");
            for (int i = 0; i < bfsDfsVisitCount && vp < 72; ++i) {
                const Vertex* vv = g->getVertex(bfsDfsVisitOrder[i]);
                if (vv != nullptr) {
                    vp += std::snprintf(lineBuf[lineCount] + vp, 80 - vp, " %s", vv->label);
                }
            }
            for (int i = 0; i < snap->visitedCount && vp < 72; ++i) {
                int vId = snap->visitedVertices[i];
                if (vId >= 0 && vId < MAX_V && !bfsDfsVisited[vId]) {
                    const Vertex* vv = g->getVertex(vId);
                    if (vv != nullptr) {
                        vp += std::snprintf(lineBuf[lineCount] + vp, 80 - vp, " %s", vv->label);
                    }
                }
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        statePanel->draw(renderer, 886.0f, 120.0f, 374.0f, 440.0f,
                         (activeTraversal == 0) ? "BFS State" : "DFS State", linePtrs, lineCount);

        if (allDone) {
            renderer->drawPanel(886.0f, 570.0f, 374.0f, 136.0f, "Final Verification");
            renderer->drawText("Q1: Comps?", 896.0f, 610.0f, 15, sf::Color(235, 240, 248));
            const char* compLabels[4] = {"1", "2", "3", "4"};
            for (int c = 0; c < 4; ++c) {
                float bx = 1010.0f + static_cast<float>(c) * 60.0f;
                bool active = (bfsDfsAnsComp == c + 1) || hitTest(bx, 605.0f, 50.0f, 28.0f, mousePos);
                renderer->drawButton(compLabels[c], bx, 605.0f, 50.0f, 28.0f, active);
            }
            renderer->drawText("Q2: Cycle?", 896.0f, 646.0f, 15, sf::Color(235, 240, 248));
            renderer->drawButton("YES", 1010.0f, 641.0f, 110.0f, 28.0f,
                                 (bfsDfsAnsCycle == 1) || hitTest(1010.0f, 641.0f, 110.0f, 28.0f, mousePos));
            renderer->drawButton("NO", 1130.0f, 641.0f, 110.0f, 28.0f,
                                 (bfsDfsAnsCycle == 0) || hitTest(1130.0f, 641.0f, 110.0f, 28.0f, mousePos));
            if (bfsDfsVerifyFeedback == 2) {
                renderer->drawText("Wrong answer! Check the State Panel.", 896.0f, 678.0f, 14, sf::Color(220, 20, 60));
            } else if (bfsDfsVerifyFeedback == 1) {
                renderer->drawText("Correct! Answer the remaining question.", 896.0f, 678.0f, 14, sf::Color(34, 139, 34));
            }
        }

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
    } else if (currentMission->algorithmType == ALGO_DIJKSTRA) {
        if (sinkSettled) {
            renderer->drawText("Shortest path highlighted! Click 'Confirm Route' to finish.",
                               36.0f, 524.0f, 16, sf::Color(34, 185, 90));
        } else if (dijkFeedback == 2) {
            renderer->drawText("Wrong node! Pick the unsettled node with the smallest distance.",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else {
            renderer->drawText("Click the unsettled node with the smallest distance badge (or Step / Run).",
                               36.0f, 524.0f, 16, sf::Color(160, 172, 188));
        }

        char lineBuf[16][80];
        const char* linePtrs[16];
        int lineCount = 0;

        int sp = std::snprintf(lineBuf[lineCount], 80, "Settled:");
        for (int i = 0; i < dijkSettledCount && sp < 72; ++i) {
            sp += std::snprintf(lineBuf[lineCount] + sp, 80 - sp, " %s",
                                g->getVertex(dijkSettledOrder[i])->label);
        }
        linePtrs[lineCount] = lineBuf[lineCount];
        ++lineCount;

        int candVerts[MAX_V];
        int candCount = 0;
        for (int v = 0; v < g->vertexCount(); ++v) {
            if (!dijkSettled[v] && dijkDist[v] < INF_DIST) {
                candVerts[candCount++] = v;
            }
        }
        for (int i = 1; i < candCount; ++i) {
            int kv = candVerts[i];
            int j = i - 1;
            while (j >= 0 && (dijkDist[candVerts[j]] > dijkDist[kv] ||
                              (dijkDist[candVerts[j]] == dijkDist[kv] && candVerts[j] > kv))) {
                candVerts[j + 1] = candVerts[j];
                --j;
            }
            candVerts[j + 1] = kv;
        }
        int qp = std::snprintf(lineBuf[lineCount], 80, "PQ (Open):");
        for (int i = 0; i < candCount && qp < 68; ++i) {
            qp += std::snprintf(lineBuf[lineCount] + qp, 80 - qp, " %s(%d)",
                                g->getVertex(candVerts[i])->label, dijkDist[candVerts[i]]);
        }
        if (candCount == 0) {
            std::snprintf(lineBuf[lineCount] + qp, 80 - qp, " [empty]");
        }
        linePtrs[lineCount] = lineBuf[lineCount];
        ++lineCount;

        if (dijkDist[currentMission->endVertex] >= INF_DIST) {
            std::snprintf(lineBuf[lineCount], 80, "Current Path Cost (to GOAL): INF");
        } else {
            std::snprintf(lineBuf[lineCount], 80, "Current Path Cost (to GOAL): %d",
                          dijkDist[currentMission->endVertex]);
        }
        linePtrs[lineCount] = lineBuf[lineCount];
        ++lineCount;

        std::snprintf(lineBuf[lineCount], 80, "  Vertex    Dist    Parent   Status");
        linePtrs[lineCount] = lineBuf[lineCount];
        ++lineCount;

        for (int v = 0; v < g->vertexCount() && lineCount < 15; ++v) {
            const char* marker = (v == dijkLastSettled) ? ">" : " ";
            char distStr[16];
            if (dijkDist[v] >= INF_DIST) {
                std::snprintf(distStr, sizeof(distStr), "INF");
            } else {
                std::snprintf(distStr, sizeof(distStr), "%d", dijkDist[v]);
            }
            const char* parStr = (dijkParent[v] >= 0) ? g->getVertex(dijkParent[v])->label : "-";
            const char* statStr = dijkSettled[v] ? "settled" : ((dijkDist[v] < INF_DIST) ? "open" : "-");
            std::snprintf(lineBuf[lineCount], 80, "%s %-8s  %-6s  %-7s  %s",
                          marker, g->getVertex(v)->label, distStr, parStr, statStr);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        statePanel->draw(renderer, 886.0f, 80.0f, 374.0f, 480.0f, "Dijkstra Live State", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (sinkSettled) {
            renderer->drawButton("Confirm Route", 690.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(690.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
        if (bfPhase == 0) {
            if (bfFeedback == 2) {
                renderer->drawText("Cannot relax: new cost is not smaller!",
                                   36.0f, 524.0f, 16, sf::Color(220, 20, 60));
            } else {
                renderer->drawText("Click a relaxable edge (or press Step / Run) to update distances.",
                                   36.0f, 524.0f, 16, sf::Color(160, 172, 188));
            }
        } else if (bfPhase == 1) {
            renderer->drawText("V-1 passes complete! Answer the Pass V Negative Cycle check on the right.",
                               36.0f, 524.0f, 16, sf::Color(90, 185, 245));
        } else {
            if (bfFeedback == 4) {
                renderer->drawText("Wrong vertex X - follow the Parent pointers from Vault to Airfield!",
                                   36.0f, 524.0f, 16, sf::Color(220, 20, 60));
            } else {
                renderer->drawText("Click the shortest-path nodes in order (Vault -> ... -> Airfield).",
                                   36.0f, 524.0f, 16, sf::Color(34, 139, 34));
            }
        }

        renderer->drawPanel(886.0f, 80.0f, 374.0f, 480.0f, "Level 2.2: Bellman-Ford");

        char hdrBuf[64];
        if (bfPhase == 0) {
            std::snprintf(hdrBuf, sizeof(hdrBuf), "Pass %d of %d   |   Mistakes: %d",
                          bfPass, g->vertexCount() - 1, scoreManager->getMistakes());
        } else if (bfPhase == 1) {
            std::snprintf(hdrBuf, sizeof(hdrBuf), "Cycle Check (Pass V = %d)   |   Mistakes: %d",
                          g->vertexCount(), scoreManager->getMistakes());
        } else {
            std::snprintf(hdrBuf, sizeof(hdrBuf), "Route Selection   |   Mistakes: %d",
                          scoreManager->getMistakes());
        }
        renderer->drawText(hdrBuf, 898.0f, 122.0f, 14, sf::Color(110, 195, 250));

        renderer->drawText("Fixed Edge Order:", 898.0f, 144.0f, 13, sf::Color(170, 186, 208));
        const char* shortNames[7] = {"Vlt", "A", "B", "C", "D", "E", "Air"};
        int mCount = g->edgeCount();
        for (int e = 0; e < mCount; ++e) {
            const Edge* ed = g->getEdge(e);
            if (ed == nullptr) continue;
            const char* fn = (ed->from < 7) ? shortNames[ed->from] : g->getVertex(ed->from)->label;
            const char* tn = (ed->to < 7) ? shortNames[ed->to] : g->getVertex(ed->to)->label;
            char tok[20];
            std::snprintf(tok, sizeof(tok), "(%s,%s)", fn, tn);
            int row = e / 5;
            int col = e % 5;
            float ex = 898.0f + static_cast<float>(col) * 71.0f;
            float ey = 164.0f + static_cast<float>(row) * 20.0f;
            renderer->drawText(tok, ex, ey, 13, sf::Color(185, 198, 216));
        }

        renderer->drawText("Step   Vlt  A   B   C   D   E  Air Par",
                           898.0f, 210.0f, 12, sf::Color(170, 190, 216));

        sf::RectangleShape hdrDiv({350.0f, 1.0f});
        hdrDiv.setPosition({898.0f, 229.0f});
        hdrDiv.setFillColor(sf::Color(70, 90, 118));
        renderer->getWindow().draw(hdrDiv);

        int nVerts = g->vertexCount();
        const int MAX_ROWS = 11;
        int startRow = 1;
        if (bfHistoryCount > MAX_ROWS) {
            startRow = bfHistoryCount - (MAX_ROWS - 1);
        }

        float rowY = 234.0f;
        int prevPass = -1;
        for (int slot = 0; slot < MAX_ROWS; ++slot) {
            int r = (slot == 0) ? 0 : (startRow + slot - 1);
            if (r >= bfHistoryCount) {
                break;
            }
            if (slot > 0 && bfHistPass[r] != prevPass) {
                sf::RectangleShape passDiv({350.0f, 1.0f});
                passDiv.setPosition({898.0f, rowY - 2.0f});
                passDiv.setFillColor(sf::Color(55, 72, 98));
                renderer->getWindow().draw(passDiv);
            }
            prevPass = bfHistPass[r];

            char tag[10];
            if (r == 0) {
                std::snprintf(tag, sizeof(tag), "Init");
            } else {
                const Edge* he = g->getEdge(bfHistEdge[r]);
                if (he != nullptr && he->from < 7 && he->to < 7) {
                    std::snprintf(tag, sizeof(tag), "P%d:%s>%s", bfHistPass[r], shortNames[he->from], shortNames[he->to]);
                } else {
                    std::snprintf(tag, sizeof(tag), "P%d", bfHistPass[r]);
                }
            }

            char lineStr[96];
            int p = std::snprintf(lineStr, sizeof(lineStr), "%-6s", tag);
            for (int v = 0; v < nVerts && v < 7 && p < 76; ++v) {
                if (bfHistDist[r][v] >= INF_DIST) {
                    p += std::snprintf(lineStr + p, sizeof(lineStr) - p, " INF");
                } else {
                    p += std::snprintf(lineStr + p, sizeof(lineStr) - p, "%3d ", bfHistDist[r][v]);
                }
            }
            if (r > 0 && bfHistEdge[r] >= 0) {
                const Edge* he = g->getEdge(bfHistEdge[r]);
                if (he != nullptr && he->to < 7 && he->from < 7) {
                    std::snprintf(lineStr + p, sizeof(lineStr) - p, "%s=%s", shortNames[he->to], shortNames[he->from]);
                }
            } else {
                std::snprintf(lineStr + p, sizeof(lineStr) - p, "-");
            }

            sf::Color rowCol = (r == bfHistoryCount - 1) ? sf::Color(110, 220, 140) : sf::Color(220, 228, 240);
            renderer->drawText(lineStr, 898.0f, rowY, 12, rowCol);
            rowY += 27.0f;
        }

        if (bfPhase == 0) {
            renderer->drawPanel(886.0f, 570.0f, 374.0f, 136.0f, "Relaxation Controls");
            renderer->drawText("Click any relaxable edge or target node.", 898.0f, 610.0f, 14, sf::Color(235, 240, 248));
            if (bfFeedback == 2) {
                renderer->drawText("Cannot relax: new cost is not smaller", 898.0f, 636.0f, 13, sf::Color(220, 20, 60));
            } else if (bfFeedback == 1) {
                renderer->drawText("Edge relaxed! Distance table updated.", 898.0f, 636.0f, 13, sf::Color(34, 139, 34));
            }
            char parBuf[96];
            int pp = std::snprintf(parBuf, sizeof(parBuf), "Parents:");
            for (int v = 1; v < nVerts && v < 7 && pp < 86; ++v) {
                const char* pn = (bfParent[v] >= 0 && bfParent[v] < 7) ? shortNames[bfParent[v]] : "-";
                pp += std::snprintf(parBuf + pp, sizeof(parBuf) - pp, " %s=%s", shortNames[v], pn);
            }
            renderer->drawText(parBuf, 898.0f, 666.0f, 12, sf::Color(175, 190, 212));
        } else if (bfPhase == 1) {
            renderer->drawPanel(886.0f, 570.0f, 374.0f, 136.0f, "Pass V: Negative Cycle Check");
            renderer->drawText("Source-Reachable Negative Cycle?", 898.0f, 608.0f, 14, sf::Color(235, 240, 248));
            renderer->drawButton("YES", 900.0f, 636.0f, 110.0f, 34.0f, hitTest(900.0f, 636.0f, 110.0f, 34.0f, mousePos));
            renderer->drawButton("NO", 1026.0f, 636.0f, 110.0f, 34.0f, hitTest(1026.0f, 636.0f, 110.0f, 34.0f, mousePos));
            if (bfFeedback == 3) {
                renderer->drawText("Wrong! Check if any edge still relaxes.",
                                   898.0f, 678.0f, 13, sf::Color(220, 20, 60));
            }
        } else {
            renderer->drawPanel(886.0f, 570.0f, 374.0f, 136.0f, "Reconstruct Optimal Route");
            char routeBuf[96];
            int rp = std::snprintf(routeBuf, sizeof(routeBuf), "Route:");
            const ReferenceAnswer* ref = currentMission->referenceAnswer;
            for (int i = 0; i < bfPathPos && ref != nullptr && i < ref->pathLength && rp < 86; ++i) {
                rp += std::snprintf(routeBuf + rp, sizeof(routeBuf) - rp, "%s%s",
                                    (i > 0) ? "->" : " ",
                                    g->getVertex(ref->pathVertices[i])->label);
            }
            renderer->drawText(routeBuf, 898.0f, 610.0f, 14, sf::Color(34, 139, 34));
            if (bfFeedback == 4) {
                renderer->drawText("Wrong node! Follow Parent pointers.", 898.0f, 642.0f, 13, sf::Color(220, 20, 60));
            } else {
                renderer->drawText("Click the next node on the shortest path.", 898.0f, 642.0f, 13, sf::Color(185, 198, 216));
            }
        }

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
    } else if (currentMission->algorithmType == ALGO_KRUSKAL) {
        if (questionFeedback == 2) {
            renderer->drawText("Wrong edge X - pick the cheapest edge that does not form a cycle!",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else if (animController->isFinished()) {
            renderer->drawText("MST complete! Click 'Confirm MST' to validate.",
                               36.0f, 524.0f, 17, sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Click the next cheapest safe edge, or press Step / Run.",
                               36.0f, 524.0f, 17, sf::Color(160, 172, 188));
        }

        char lineBuf[16][80];
        const char* linePtrs[16];
        int lineCount = 0;

        if (snap != nullptr) {
            int totalW = 0;
            for (int k = 0; k < snap->mstEdgeCount; ++k) {
                const Edge* me = g->getEdge(snap->mstEdges[k]);
                if (me != nullptr) {
                    totalW += me->weight;
                }
            }
            std::snprintf(lineBuf[lineCount], 80, "MST Edges: %d / %d   Total Weight: %d",
                          snap->mstEdgeCount, g->vertexCount() - 1, totalW);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            int ufPos = std::snprintf(lineBuf[lineCount], 80, "UF:");
            for (int v = 0; v < g->vertexCount() && ufPos < 72; ++v) {
                ufPos += std::snprintf(lineBuf[lineCount] + ufPos, 80 - ufPos, " %s:%d",
                                       g->getVertex(v)->label, snap->distances[v]);
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            for (int i = 0; i < snap->queueSize && lineCount < 15; ++i) {
                int eid = snap->queueContents[i];
                const Edge* ed = g->getEdge(eid);
                if (ed == nullptr) {
                    continue;
                }
                const char* tag = " ";
                for (int k = 0; k < snap->mstEdgeCount; ++k) {
                    if (snap->mstEdges[k] == eid) {
                        tag = "MST";
                        break;
                    }
                }
                if (eid == snap->highlightEdge && snap->stepType == STEP_REJECT) {
                    tag = "CYCLE X";
                } else if (eid == snap->highlightEdge && snap->stepType == STEP_ACCEPT) {
                    tag = "ADDED";
                }
                std::snprintf(lineBuf[lineCount], 80, "  %s-%s (w=%d)  %s",
                              g->getVertex(ed->from)->label, g->getVertex(ed->to)->label, ed->weight, tag);
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }
        }

        statePanel->draw(renderer, 886.0f, 80.0f, 374.0f, 480.0f, "Kruskal + Union-Find", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (animController->isFinished()) {
            renderer->drawButton("Confirm MST", 630.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(630.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    } else if (currentMission->algorithmType == ALGO_PRIM) {
        if (questionFeedback == 2) {
            renderer->drawText("Wrong edge X - pick the cheapest blue crossing edge!",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else if (animController->isFinished()) {
            renderer->drawText("Prim MST complete! Click 'Confirm MST' to validate.",
                               36.0f, 524.0f, 17, sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Click the cheapest crossing edge from the tree, or press Step / Run.",
                               36.0f, 524.0f, 17, sf::Color(160, 172, 188));
        }

        char lineBuf[16][80];
        const char* linePtrs[16];
        int lineCount = 0;

        if (snap != nullptr) {
            int totalW = 0;
            for (int k = 0; k < snap->mstEdgeCount; ++k) {
                const Edge* me = g->getEdge(snap->mstEdges[k]);
                if (me != nullptr) {
                    totalW += me->weight;
                }
            }
            std::snprintf(lineBuf[lineCount], 80, "MST Edges: %d / %d   Total Weight: %d",
                          snap->mstEdgeCount, g->vertexCount() - 1, totalW);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            int tp = std::snprintf(lineBuf[lineCount], 80, "Tree:");
            for (int i = 0; i < snap->visitedCount && tp < 72; ++i) {
                const Vertex* tv = g->getVertex(snap->visitedVertices[i]);
                if (tv != nullptr) {
                    tp += std::snprintf(lineBuf[lineCount] + tp, 80 - tp, " %s", tv->label);
                }
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            std::snprintf(lineBuf[lineCount], 80, "Candidate Crossing Edges:");
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            for (int i = 0; i < snap->queueSize && lineCount < 10; ++i) {
                int eid = snap->queueContents[i];
                const Edge* ed = g->getEdge(eid);
                if (ed != nullptr) {
                    std::snprintf(lineBuf[lineCount], 80, "  %s-%s (w=%d)",
                                  g->getVertex(ed->from)->label, g->getVertex(ed->to)->label, ed->weight);
                    linePtrs[lineCount] = lineBuf[lineCount];
                    ++lineCount;
                }
            }

            std::snprintf(lineBuf[lineCount], 80, "Selected MST Edges:");
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            for (int i = 0; i < snap->mstEdgeCount && lineCount < 16; ++i) {
                const Edge* ed = g->getEdge(snap->mstEdges[i]);
                if (ed != nullptr) {
                    std::snprintf(lineBuf[lineCount], 80, "  %s-%s (w=%d)  OK",
                                  g->getVertex(ed->from)->label, g->getVertex(ed->to)->label, ed->weight);
                    linePtrs[lineCount] = lineBuf[lineCount];
                    ++lineCount;
                }
            }
        }

        statePanel->draw(renderer, 886.0f, 80.0f, 374.0f, 480.0f, "Prim MST State", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (animController->isFinished()) {
            renderer->drawButton("Confirm MST", 630.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(630.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    } else if (currentMission->algorithmType == ALGO_TOPO) {
        if (questionFeedback == 2) {
            renderer->drawText("Wrong task X - pick a remaining task with in-degree 0!",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else if (animController->isFinished()) {
            renderer->drawText("Topological sort complete! Click 'Confirm Order' to validate.",
                               36.0f, 524.0f, 17, sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Click the next zero in-degree vertex, or press Step / Run.",
                               36.0f, 524.0f, 17, sf::Color(160, 172, 188));
        }

        char lineBuf[14][80];
        const char* linePtrs[14];
        int lineCount = 0;

        if (snap != nullptr) {
            std::snprintf(lineBuf[lineCount], 80, "Step %d / %d",
                          animController->getCurrentIndex() + 1, animController->getTotalCount());
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            std::snprintf(lineBuf[lineCount], 80, "Task      In-Deg   Status");
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            for (int v = 0; v < g->vertexCount() && lineCount < 10; ++v) {
                bool done = false;
                for (int i = 0; i < snap->visitedCount; ++i) {
                    if (snap->visitedVertices[i] == v) {
                        done = true;
                        break;
                    }
                }
                const char* stat = done ? "DONE" : ((snap->distances[v] == 0) ? "READY (0)" : "WAITING");
                std::snprintf(lineBuf[lineCount], 80, " %-8s %-7d  %s",
                              g->getVertex(v)->label, snap->distances[v], stat);
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }

            int qp = std::snprintf(lineBuf[lineCount], 80, "Queue:");
            for (int i = 0; i < snap->queueSize && qp < 72; ++i) {
                qp += std::snprintf(lineBuf[lineCount] + qp, 80 - qp, " %s",
                                    g->getVertex(snap->queueContents[i])->label);
            }
            if (snap->queueSize == 0) {
                std::snprintf(lineBuf[lineCount] + qp, 80 - qp, " [empty]");
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            int op = std::snprintf(lineBuf[lineCount], 80, "Order:");
            for (int i = 0; i < snap->visitedCount && op < 72; ++i) {
                op += std::snprintf(lineBuf[lineCount] + op, 80 - op, " %s",
                                    g->getVertex(snap->visitedVertices[i])->label);
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            std::snprintf(lineBuf[lineCount], 80, "Cycle: %s", snap->cycleFound ? "YES (IMPOSSIBLE)" : "None");
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        statePanel->draw(renderer, 886.0f, 80.0f, 374.0f, 480.0f, "Kahn Topological Sort", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (animController->isFinished()) {
            renderer->drawButton("Confirm Order", 630.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(630.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    } else if (currentMission->algorithmType == ALGO_BIPARTITE) {
        bool allColoured = true;
        for (int v = 0; v < g->vertexCount(); ++v) {
            if (bipColour[v] == -1) {
                allColoured = false;
                break;
            }
        }
        if (bipFeedback == 2) {
            renderer->drawText("Wrong colour X - connected to a same-colour neighbour!",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else if (bipFeedback == 3) {
            renderer->drawText("Pick an uncoloured neighbour of an already-coloured node!",
                               36.0f, 524.0f, 16, sf::Color(218, 165, 32));
        } else if (bipConflict) {
            renderer->drawText("Odd-cycle conflict detected! Answer the MCQ on the right.",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else if (allColoured) {
            renderer->drawText("All nodes coloured! Answer the Odd-Cycle MCQ on the right to finish.",
                               36.0f, 524.0f, 16, sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Select Group A or B on the right, then click a neighbour node to colour it.",
                               36.0f, 524.0f, 16, sf::Color(160, 172, 188));
        }

        renderer->drawButton("Bipartite Case", 886.0f, 80.0f, 182.0f, 34.0f,
                             bipartiteDemoMode == 0 || hitTest(886.0f, 80.0f, 182.0f, 34.0f, mousePos));
        renderer->drawButton("Odd-Cycle Demo", 1078.0f, 80.0f, 182.0f, 34.0f,
                             bipartiteDemoMode == 1 || hitTest(1078.0f, 80.0f, 182.0f, 34.0f, mousePos));

        char lineBuf[14][80];
        const char* linePtrs[14];
        int lineCount = 0;

        for (int v = 0; v < g->vertexCount() && lineCount < 10; ++v) {
            const char* grp = "Uncoloured";
            if (bipColour[v] == 0) grp = "Group A (Blue)";
            else if (bipColour[v] == 1) grp = "Group B (Green)";
            std::snprintf(lineBuf[lineCount], 80, "  %s -> %s", g->getVertex(v)->label, grp);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        if (snap != nullptr) {
            int qp = std::snprintf(lineBuf[lineCount], 80, "BFS Queue:");
            for (int i = 0; i < snap->queueSize && qp < 72; ++i) {
                qp += std::snprintf(lineBuf[lineCount] + qp, 80 - qp, " %s",
                                    g->getVertex(snap->queueContents[i])->label);
            }
            if (snap->queueSize == 0) {
                std::snprintf(lineBuf[lineCount] + qp, 80 - qp, " [empty]");
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        if (bipConflict) {
            const Edge* ce = g->getEdge(bipConflictEdge);
            if (ce != nullptr) {
                std::snprintf(lineBuf[lineCount], 80, "Conflict: YES on edge %s-%s!",
                              g->getVertex(ce->from)->label, g->getVertex(ce->to)->label);
            } else {
                std::snprintf(lineBuf[lineCount], 80, "Conflict: YES (not bipartite)");
            }
        } else {
            std::snprintf(lineBuf[lineCount], 80, "Conflict: None");
        }
        linePtrs[lineCount] = lineBuf[lineCount];
        ++lineCount;

        statePanel->draw(renderer, 886.0f, 120.0f, 374.0f, 440.0f, "Bipartite Two-Colouring", linePtrs, lineCount);

        renderer->drawPanel(886.0f, 570.0f, 374.0f, 138.0f, "Colour & Odd-Cycle Check");
        renderer->drawText("Colour:", 898.0f, 613.0f, 15, sf::Color(235, 240, 248));
        renderer->drawButton("A (Blue)", 1014.0f, 606.0f, 112.0f, 34.0f,
                             bipSelectedColour == 0 || hitTest(1014.0f, 606.0f, 112.0f, 34.0f, mousePos));
        renderer->drawButton("B (Green)", 1136.0f, 606.0f, 112.0f, 34.0f,
                             bipSelectedColour == 1 || hitTest(1136.0f, 606.0f, 112.0f, 34.0f, mousePos));

        renderer->drawText("Odd-Cycle?", 898.0f, 653.0f, 15, sf::Color(235, 240, 248));
        renderer->drawButton("YES", 1014.0f, 646.0f, 112.0f, 34.0f,
                             bipMcqAnswer == 1 || hitTest(1014.0f, 646.0f, 112.0f, 34.0f, mousePos));
        renderer->drawButton("NO", 1136.0f, 646.0f, 112.0f, 34.0f,
                             bipMcqAnswer == 0 || hitTest(1136.0f, 646.0f, 112.0f, 34.0f, mousePos));

        if (bipFeedback == 4) {
            renderer->drawText("Wrong MCQ answer! Check for an odd cycle.", 898.0f, 684.0f, 13, sf::Color(220, 20, 60));
        } else if (bipMcqAnswer >= 0) {
            renderer->drawText(bipMcqAnswer == 1 ? "Confirmed: Odd cycle exists!" : "MCQ Correct! Finish colouring.",
                               898.0f, 684.0f, 13, sf::Color(34, 139, 34));
        }

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
    } else if (currentMission->algorithmType == ALGO_BRIDGES) {
        if (tarjanFeedback == 2) {
            renderer->drawText("Wrong node X - that vertex is NOT an articulation point!",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else if (tarjanFeedback == 3) {
            renderer->drawText("Wrong edge X - that street is NOT a bridge!",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else if (tarjanFeedback == 1) {
            renderer->drawText("Weak point marked! Keep clicking Bridges (edges) and Cut Vertices (nodes).",
                               36.0f, 524.0f, 15, sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Click all Bridges (edges) and Articulation Points (nodes) on the graph! (Step/Run shows disc/low)",
                               36.0f, 524.0f, 14, sf::Color(160, 172, 188));
        }

        char lineBuf[14][80];
        const char* linePtrs[14];
        int lineCount = 0;

        int foundCuts = 0;
        int totalCuts = 0;
        int foundBridges = 0;
        int totalBridges = 0;
        const ReferenceAnswer* ref = currentMission->referenceAnswer;
        for (int v = 0; v < g->vertexCount(); ++v) {
            if (tarjanPlayerArtic[v]) ++foundCuts;
            if (ref != nullptr && ref->refArtic[v]) ++totalCuts;
        }
        for (int e = 0; e < g->edgeCount(); ++e) {
            if (tarjanPlayerBridge[e]) ++foundBridges;
            if (ref != nullptr && ref->refBridges[e]) ++totalBridges;
        }

        if (snap != nullptr) {
            std::snprintf(lineBuf[lineCount], 80, "Step %d / %d   Cuts: %d/%d   Bridges: %d/%d",
                          animController->getCurrentIndex() + 1, animController->getTotalCount(),
                          foundCuts, totalCuts, foundBridges, totalBridges);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            std::snprintf(lineBuf[lineCount], 80, "Vertex    disc    low     Selected");
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            for (int v = 0; v < g->vertexCount() && lineCount < 12; ++v) {
                char dStr[12];
                char lStr[12];
                if (snap->discTime[v] < 0) std::snprintf(dStr, sizeof(dStr), "-");
                else std::snprintf(dStr, sizeof(dStr), "%d", snap->discTime[v]);
                if (snap->lowLink[v] < 0) std::snprintf(lStr, sizeof(lStr), "-");
                else std::snprintf(lStr, sizeof(lStr), "%d", snap->lowLink[v]);
                const char* marker = (v == snap->highlightVertex) ? ">" : " ";
                std::snprintf(lineBuf[lineCount], 80, "%s %-6s  %-6s  %-6s  %s",
                              marker, g->getVertex(v)->label, dStr, lStr,
                              tarjanPlayerArtic[v] ? "CUT (OK)" : "-");
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }

            int bp = std::snprintf(lineBuf[lineCount], 80, "Selected Bridges:");
            int bFound = 0;
            for (int e = 0; e < g->edgeCount() && bp < 70; ++e) {
                if (tarjanPlayerBridge[e]) {
                    const Edge* be = g->getEdge(e);
                    bp += std::snprintf(lineBuf[lineCount] + bp, 80 - bp, " %s-%s",
                                        g->getVertex(be->from)->label, g->getVertex(be->to)->label);
                    ++bFound;
                }
            }
            if (bFound == 0) {
                std::snprintf(lineBuf[lineCount] + bp, 80 - bp, " [none yet]");
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        statePanel->draw(renderer, 886.0f, 80.0f, 374.0f, 480.0f, "Tarjan Bridges & Cut Vertices", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
    } else if (currentMission->algorithmType == ALGO_MAXFLOW) {
        if (mfDone) {
            renderer->drawText("Max flow reached! Click 'Confirm Flow' to complete.",
                               36.0f, 524.0f, 16, sf::Color(34, 139, 34));
        } else if (mfFeedback == 2) {
            renderer->drawText("Invalid step X - no residual capacity from current node!",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else {
            renderer->drawText("Click next node/edge from current tip to trace an escape path to Airfield.",
                               36.0f, 524.0f, 15, sf::Color(160, 172, 188));
        }

        char lineBuf[14][80];
        const char* linePtrs[14];
        int lineCount = 0;

        int refMax = (currentMission->referenceAnswer != nullptr) ? currentMission->referenceAnswer->flowValue : 16;
        std::snprintf(lineBuf[lineCount], 80, "Total Flow: %d / %d", mfTotalFlow, refMax);
        linePtrs[lineCount] = lineBuf[lineCount];
        ++lineCount;

        int traceBn = INF_DIST;
        for (int i = 0; i < mfPathLen - 1; ++i) {
            int rCap = mfResidual[mfPath[i]][mfPath[i + 1]];
            if (rCap < traceBn) {
                traceBn = rCap;
            }
        }
        int ap = (mfPathLen > 1 && traceBn < INF_DIST)
                     ? std::snprintf(lineBuf[lineCount], 80, "Trace (bn=%d):", traceBn)
                     : std::snprintf(lineBuf[lineCount], 80, "Trace:");
        for (int i = 0; i < mfPathLen && ap < 70; ++i) {
            ap += std::snprintf(lineBuf[lineCount] + ap, 80 - ap, "%s%s",
                                (i > 0) ? "->" : " ",
                                g->getVertex(mfPath[i])->label);
        }
        linePtrs[lineCount] = lineBuf[lineCount];
        ++lineCount;

        std::snprintf(lineBuf[lineCount], 80, "Edge          Flow/Cap   Residual");
        linePtrs[lineCount] = lineBuf[lineCount];
        ++lineCount;

        for (int e = 0; e < g->edgeCount() && lineCount < 13; ++e) {
            const Edge* ed = g->getEdge(e);
            if (ed == nullptr) {
                continue;
            }
            int fVal = mfFlow[ed->from][ed->to];
            int resCap = ed->capacity - fVal;
            char edgeName[24];
            std::snprintf(edgeName, sizeof(edgeName), "%s->%s",
                          g->getVertex(ed->from)->label, g->getVertex(ed->to)->label);
            std::snprintf(lineBuf[lineCount], 80, "%-12s  %2d / %-2d    fwd=%d rev=%d",
                          edgeName, fVal, ed->capacity, resCap, fVal);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        statePanel->draw(renderer, 886.0f, 80.0f, 374.0f, 480.0f, "Edmonds-Karp Flow State", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (mfDone) {
            renderer->drawButton("Confirm Flow", 690.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(690.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    }

    renderer->drawPanel(20.0f, 570.0f, 850.0f, 80.0f, "");
    drawWrappedText(currentMission->missionText, 34.0f, 582.0f, 82, 17, sf::Color(220, 228, 240));
    renderer->drawButton("Restart", 328.0f, 662.0f, 140.0f, 42.0f, hitTest(328.0f, 662.0f, 140.0f, 42.0f, mousePos));

    char mistakeBuf[32];
    std::snprintf(mistakeBuf, sizeof(mistakeBuf), "Mistakes: %d", scoreManager->getMistakes());
    renderer->drawText(mistakeBuf, 494.0f, 670.0f, 22, sf::Color(235, 240, 248));
}

void UIController::handleLevelClick(sf::Vector2f pos) {
    if (currentMission == nullptr || currentMission->graph == nullptr) {
        return;
    }

    if (hitTest(20.0f, 12.0f, 110.0f, 38.0f, pos)) {
        animController->setSnapshotList(nullptr);
        LevelManager::freeMission(currentMission);
        currentMission = nullptr;
        scoreManager->startNonRouteMission();
        currentScreen = SCREEN_CAMPAIGN;
        return;
    }

    if (hitTest(328.0f, 662.0f, 140.0f, 42.0f, pos)) {
        resetLevelState();
        return;
    }

    if (currentMission->algorithmType == ALGO_REPRESENTATION) {
        if (hitTest(886.0f, 80.0f, 118.0f, 34.0f, pos)) {
            activeTab = 0;
            return;
        }
        if (hitTest(1014.0f, 80.0f, 118.0f, 34.0f, pos)) {
            activeTab = 1;
            return;
        }
        if (hitTest(1142.0f, 80.0f, 118.0f, 34.0f, pos)) {
            activeTab = 2;
            return;
        }

        if (currentMission->referenceAnswer->explanation[0] != 'T') {
            for (int opt = 0; opt < 4; ++opt) {
                float bx = (opt % 2 == 0) ? 900.0f : 1086.0f;
                float by = (opt < 2) ? 436.0f : 484.0f;
                if (hitTest(bx, by, 160.0f, 38.0f, pos)) {
                    int correctOpt = currentMission->referenceAnswer->questionAnswers[currentQuestion];
                    if (opt == correctOpt) {
                        playerAnswers[currentQuestion] = opt;
                        questionFeedback = 1;
                        if (currentQuestion < 2) {
                            ++currentQuestion;
                            questionFeedback = 0;
                        } else {
                            ValidationResult vr = Validator::validateRepresentation(playerAnswers, currentMission->referenceAnswer);
                            lastValid = vr.valid;
                            lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                            scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                            currentScreen = SCREEN_RESULT;
                        }
                    } else {
                        scoreManager->addMistake();
                        questionFeedback = 2;
                    }
                    return;
                }
            }
        }
    } else if (currentMission->algorithmType == ALGO_BFS_DFS) {
        if (hitTest(886.0f, 80.0f, 182.0f, 34.0f, pos)) {
            activeTraversal = 0;
            resetLevelState();
            return;
        }
        if (hitTest(1078.0f, 80.0f, 182.0f, 34.0f, pos)) {
            activeTraversal = 1;
            resetLevelState();
            return;
        }
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            questionFeedback = 0;
            bfsDfsAutoRunAll = false;
            if (!animController->isFinished()) {
                animController->stepForward();
            } else {
                int nextSeed = findNextUnvisitedVertex();
                if (nextSeed >= 0) {
                    startNextComponent(nextSeed);
                }
            }
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            questionFeedback = 0;
            bfsDfsAutoRunAll = true;
            if (animController->isFinished()) {
                int nextSeed = findNextUnvisitedVertex();
                if (nextSeed >= 0) {
                    startNextComponent(nextSeed);
                } else {
                    bfsDfsAutoRunAll = false;
                }
            }
            if (bfsDfsAutoRunAll) {
                animController->startRun();
            }
            return;
        }
        if (areAllVerticesVisited()) {
            int compArr[MAX_V];
            int trueComps = GraphAlgorithms::countComponents(currentMission->graph, compArr);
            bool trueCycle = currentMission->referenceAnswer->cycleExists;
            bool answered = false;

            for (int c = 0; c < 4; ++c) {
                float bx = 1010.0f + static_cast<float>(c) * 60.0f;
                if (hitTest(bx, 605.0f, 50.0f, 28.0f, pos)) {
                    if (c + 1 == trueComps) {
                        bfsDfsAnsComp = c + 1;
                        bfsDfsVerifyFeedback = 1;
                    } else {
                        scoreManager->addMistake();
                        bfsDfsVerifyFeedback = 2;
                    }
                    answered = true;
                    break;
                }
            }
            if (!answered && hitTest(1010.0f, 641.0f, 110.0f, 28.0f, pos)) {
                if (trueCycle) {
                    bfsDfsAnsCycle = 1;
                    bfsDfsVerifyFeedback = 1;
                } else {
                    scoreManager->addMistake();
                    bfsDfsVerifyFeedback = 2;
                }
                answered = true;
            } else if (!answered && hitTest(1130.0f, 641.0f, 110.0f, 28.0f, pos)) {
                if (!trueCycle) {
                    bfsDfsAnsCycle = 0;
                    bfsDfsVerifyFeedback = 1;
                } else {
                    scoreManager->addMistake();
                    bfsDfsVerifyFeedback = 2;
                }
                answered = true;
            }
            if (answered) {
                if (bfsDfsAnsComp == trueComps && bfsDfsAnsCycle == (trueCycle ? 1 : 0)) {
                    commitFinishedComponent();
                    ValidationResult vr = Validator::validateTraversal(
                        currentMission->graph,
                        bfsDfsVisitOrder,
                        bfsDfsVisitCount,
                        bfsDfsParentMap,
                        currentMission->startVertex,
                        currentMission->referenceAnswer);
                    lastValid = vr.valid;
                    lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                    scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                    currentScreen = SCREEN_RESULT;
                }
                return;
            }
        }
    } else if (currentMission->algorithmType == ALGO_DIJKSTRA) {
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            dijkAutoRun = false;
            scoreManager->markAssisted();
            dijkStepOnce();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            scoreManager->markAssisted();
            dijkAutoRun = true;
            dijkRunTimer = 0.0f;
            return;
        }
        if (currentMission->endVertex >= 0 &&
            dijkSettled[currentMission->endVertex] &&
            hitTest(690.0f, 662.0f, 170.0f, 42.0f, pos)) {
            dijkCompleteMission();
            return;
        }
    } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            bfAutoRun = false;
            bfStepOneEdge();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            if (bfPhase == 0) {
                bfAutoRun = true;
                bfRunTimer = 0.0f;
            }
            return;
        }
        if (bfPhase == 1) {
            bool hasNegCycle = false;
            Graph* g = currentMission->graph;
            for (int e = 0; e < g->edgeCount(); ++e) {
                const Edge* ed = g->getEdge(e);
                if (ed != nullptr && bfDist[ed->from] != INF_DIST &&
                    bfDist[ed->from] + ed->weight < bfDist[ed->to]) {
                    hasNegCycle = true;
                    break;
                }
            }
            if (hitTest(900.0f, 636.0f, 110.0f, 34.0f, pos)) {
                if (hasNegCycle) {
                    ValidationResult vr = Validator::validateBellmanFord(
                        g, currentMission->startVertex, currentMission->endVertex,
                        bfDist, bfParent, true, currentMission->referenceAnswer);
                    lastValid = vr.valid;
                    lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                    scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                    currentScreen = SCREEN_RESULT;
                } else {
                    scoreManager->addMistake();
                    bfFeedback = 3;
                }
                return;
            }
            if (hitTest(1026.0f, 636.0f, 110.0f, 34.0f, pos)) {
                if (!hasNegCycle) {
                    bfPhase = 2;
                    bfFeedback = 0;
                    bfPathPos = 1;
                } else {
                    scoreManager->addMistake();
                    bfFeedback = 3;
                }
                return;
            }
        }
    } else if (currentMission->algorithmType == ALGO_KRUSKAL ||
               currentMission->algorithmType == ALGO_PRIM) {
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            questionFeedback = 0;
            scoreManager->markAssisted();
            animController->stepForward();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            questionFeedback = 0;
            scoreManager->markAssisted();
            animController->startRun();
            return;
        }
        if (animController->isFinished() && hitTest(630.0f, 662.0f, 170.0f, 42.0f, pos)) {
            const StateSnapshot* snap = animController->currentSnapshot();
            if (snap != nullptr) {
                ValidationResult vr = Validator::validateMST(
                    currentMission->graph, snap->mstEdges, snap->mstEdgeCount, currentMission->referenceAnswer);
                lastValid = vr.valid;
                lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                currentScreen = SCREEN_RESULT;
            }
            return;
        }
    } else if (currentMission->algorithmType == ALGO_TOPO) {
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            questionFeedback = 0;
            scoreManager->markAssisted();
            animController->stepForward();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            questionFeedback = 0;
            scoreManager->markAssisted();
            animController->startRun();
            return;
        }
        if (animController->isFinished() && hitTest(630.0f, 662.0f, 170.0f, 42.0f, pos)) {
            const StateSnapshot* snap = animController->currentSnapshot();
            if (snap != nullptr) {
                ValidationResult vr = Validator::validateTopological(
                    currentMission->graph, snap->visitedVertices, snap->visitedCount,
                    snap->cycleFound, currentMission->referenceAnswer);
                lastValid = vr.valid;
                lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                currentScreen = SCREEN_RESULT;
            }
            return;
        }
    } else if (currentMission->algorithmType == ALGO_BIPARTITE) {
        if (hitTest(886.0f, 80.0f, 182.0f, 34.0f, pos)) {
            bipartiteDemoMode = 0;
            LevelManager::freeMission(currentMission);
            currentMission = LevelManager::loadMission(4, 2);
            resetLevelState();
            return;
        }
        if (hitTest(1078.0f, 80.0f, 182.0f, 34.0f, pos)) {
            bipartiteDemoMode = 1;
            LevelManager::freeMission(currentMission);
            currentMission = LevelManager::loadMission4_2NonBipartite();
            resetLevelState();
            return;
        }
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            bipFeedback = 0;
            scoreManager->markAssisted();
            animController->stepForward();
            syncBipartiteFromSnapshot();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            bipFeedback = 0;
            scoreManager->markAssisted();
            animController->startRun();
            return;
        }
        if (hitTest(1014.0f, 606.0f, 112.0f, 34.0f, pos)) {
            bipSelectedColour = 0;
            return;
        }
        if (hitTest(1136.0f, 606.0f, 112.0f, 34.0f, pos)) {
            bipSelectedColour = 1;
            return;
        }
        bool trueOddCycle = currentMission->referenceAnswer->cycleExists;
        bool mcqClicked = false;
        if (hitTest(1014.0f, 646.0f, 112.0f, 34.0f, pos)) {
            if (trueOddCycle) {
                bipMcqAnswer = 1;
                bipFeedback = 1;
            } else {
                scoreManager->addMistake();
                bipFeedback = 4;
            }
            mcqClicked = true;
        } else if (hitTest(1136.0f, 646.0f, 112.0f, 34.0f, pos)) {
            if (!trueOddCycle) {
                bipMcqAnswer = 0;
                bipFeedback = 1;
            } else {
                scoreManager->addMistake();
                bipFeedback = 4;
            }
            mcqClicked = true;
        }
        if (mcqClicked) {
            if (bipartiteDemoMode == 0 && !bipConflict && bipMcqAnswer == 0) {
                bool allColoured = true;
                for (int v = 0; v < currentMission->graph->vertexCount(); ++v) {
                    if (bipColour[v] == -1) {
                        allColoured = false;
                        break;
                    }
                }
                if (allColoured) {
                    ValidationResult vr = Validator::validateBipartite(
                        currentMission->graph, bipColour, false, currentMission->referenceAnswer);
                    lastValid = vr.valid;
                    lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                    scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                    currentScreen = SCREEN_RESULT;
                }
            }
            return;
        }
    } else if (currentMission->algorithmType == ALGO_BRIDGES) {
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            animController->stepForward();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            animController->startRun();
            return;
        }
    } else if (currentMission->algorithmType == ALGO_MAXFLOW) {
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            mfFeedback = 0;
            scoreManager->markAssisted();
            animController->stepForward();
            syncMaxFlowFromSnapshot();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            mfFeedback = 0;
            scoreManager->markAssisted();
            animController->startRun();
            return;
        }
        if (mfDone && hitTest(690.0f, 662.0f, 170.0f, 42.0f, pos)) {
            ValidationResult vr = Validator::validateMaxFlow(
                currentMission->graph, currentMission->startVertex, currentMission->endVertex,
                mfFlow, mfTotalFlow, currentMission->referenceAnswer);
            lastValid = vr.valid;
            lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
            scoreManager->setStars(currentAct, currentMissionNum, lastStars);
            currentScreen = SCREEN_RESULT;
            return;
        }
    }

    if (hitTest(20.0f, 80.0f, 850.0f, 480.0f, pos)) {
        Graph* g = currentMission->graph;
        int hit = -1;
        for (int v = 0; v < g->vertexCount(); ++v) {
            const Vertex* vert = g->getVertex(v);
            if (vert != nullptr) {
                float dx = pos.x - vert->x;
                float dy = pos.y - vert->y;
                if (dx * dx + dy * dy <= 26.0f * 26.0f) {
                    hit = v;
                    break;
                }
            }
        }
        if (currentMission->algorithmType == ALGO_REPRESENTATION) {
            selectedVertex = hit;
        } else if (currentMission->algorithmType == ALGO_BFS_DFS && hit >= 0) {
            if (!animController->isFinished()) {
                int targetStep = (activeTraversal == 0) ? STEP_DEQUEUE : STEP_ENQUEUE;
                int foundIdx = -1;
                int expectedV = -1;
                int total = animController->getTotalCount();
                for (int i = animController->getCurrentIndex() + 1; i < total; ++i) {
                    const StateSnapshot* nextSnap = animController->getSnapshotAt(i);
                    if (nextSnap != nullptr && nextSnap->stepType == targetStep) {
                        foundIdx = i;
                        expectedV = nextSnap->highlightVertex;
                        break;
                    }
                }
                if (foundIdx >= 0) {
                    if (hit == expectedV) {
                        questionFeedback = 0;
                        advanceBfsDfsComponentStep(foundIdx);
                    } else {
                        scoreManager->addMistake();
                        questionFeedback = 2;
                    }
                } else {
                    advanceBfsDfsComponentStep(animController->getCurrentIndex());
                }
            } else if (findNextUnvisitedVertex() >= 0 && !isVertexVisitedInBfsDfs(hit)) {
                questionFeedback = 0;
                startNextComponent(hit);
                if (activeTraversal == 0) {
                    if (animController->getTotalCount() > 1) {
                        advanceBfsDfsComponentStep(1);
                    }
                } else {
                    bool hasEnqueue = false;
                    int total = animController->getTotalCount();
                    for (int i = 1; i < total; ++i) {
                        const StateSnapshot* s = animController->getSnapshotAt(i);
                        if (s != nullptr && s->stepType == STEP_ENQUEUE) {
                            hasEnqueue = true;
                            break;
                        }
                    }
                    if (!hasEnqueue) {
                        advanceBfsDfsComponentStep(0);
                    }
                }
            }
        } else if (currentMission->algorithmType == ALGO_DIJKSTRA && hit >= 0) {
            if (dijkSettled[hit]) {
                return;
            }
            int minDist = INF_DIST;
            for (int v = 0; v < g->vertexCount(); ++v) {
                if (!dijkSettled[v] && dijkDist[v] < minDist) {
                    minDist = dijkDist[v];
                }
            }
            if (minDist < INF_DIST && dijkDist[hit] == minDist) {
                dijkFeedback = 1;
                wrongFlashVertex = -1;
                dijkSettleAndRelax(hit);
            } else {
                scoreManager->addMistake();
                wrongFlashVertex = hit;
                wrongFlashTimer = 0.6f;
                dijkFeedback = 2;
                if (scoreManager->isOver()) {
                    heatFailed = true;
                    lastValid = false;
                    lastStars = 0;
                    currentScreen = SCREEN_RESULT;
                }
            }
        } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
            if (bfPhase == 0) {
                if (hit >= 0) {
                    int relaxEdge = -1;
                    if (bfEdgeIdx < g->edgeCount()) {
                        const Edge* curE = g->getEdge(bfEdgeIdx);
                        if (curE != nullptr && curE->to == hit &&
                            bfDist[curE->from] != INF_DIST &&
                            bfDist[curE->from] + curE->weight < bfDist[curE->to]) {
                            relaxEdge = bfEdgeIdx;
                        }
                    }
                    if (relaxEdge < 0) {
                        for (int e = 0; e < g->edgeCount(); ++e) {
                            const Edge* ed = g->getEdge(e);
                            if (ed != nullptr && ed->to == hit &&
                                bfDist[ed->from] != INF_DIST &&
                                bfDist[ed->from] + ed->weight < bfDist[ed->to]) {
                                relaxEdge = e;
                                break;
                            }
                        }
                    }
                    if (relaxEdge >= 0) {
                        const Edge* ed = g->getEdge(relaxEdge);
                        bfDist[ed->to] = bfDist[ed->from] + ed->weight;
                        bfParent[ed->to] = ed->from;
                        recordBellmanFordHistory(bfPass, relaxEdge);
                        bfFeedback = 1;
                        wrongFlashVertex = -1;
                        bfEdgeIdx = relaxEdge + 1;
                        bfAdvanceAfterEdgeOrPass();
                    } else {
                        scoreManager->addMistake();
                        wrongFlashVertex = hit;
                        wrongFlashTimer = 0.6f;
                        bfFeedback = 2;
                    }
                    return;
                }
                int clickedEdge = -1;
                float bestDistSq = 14.0f * 14.0f;
                for (int e = 0; e < g->edgeCount(); ++e) {
                    const Edge* ed = g->getEdge(e);
                    const Vertex* vf = g->getVertex(ed->from);
                    const Vertex* vt = g->getVertex(ed->to);
                    if (vf == nullptr || vt == nullptr) {
                        continue;
                    }
                    float vx = vt->x - vf->x;
                    float vy = vt->y - vf->y;
                    float wx = pos.x - vf->x;
                    float wy = pos.y - vf->y;
                    float segLenSq = vx * vx + vy * vy;
                    float t = (segLenSq > 0.001f) ? ((wx * vx + wy * vy) / segLenSq) : 0.0f;
                    if (t < 0.0f) t = 0.0f;
                    if (t > 1.0f) t = 1.0f;
                    float px = vf->x + t * vx;
                    float py = vf->y + t * vy;
                    float dx = pos.x - px;
                    float dy = pos.y - py;
                    float dSq = dx * dx + dy * dy;
                    if (dSq <= bestDistSq) {
                        bestDistSq = dSq;
                        clickedEdge = e;
                    }
                }
                if (clickedEdge >= 0) {
                    const Edge* ed = g->getEdge(clickedEdge);
                    if (ed != nullptr && bfDist[ed->from] != INF_DIST &&
                        bfDist[ed->from] + ed->weight < bfDist[ed->to]) {
                        bfDist[ed->to] = bfDist[ed->from] + ed->weight;
                        bfParent[ed->to] = ed->from;
                        recordBellmanFordHistory(bfPass, clickedEdge);
                        bfFeedback = 1;
                        bfEdgeIdx = clickedEdge + 1;
                        bfAdvanceAfterEdgeOrPass();
                    } else {
                        scoreManager->addMistake();
                        bfFeedback = 2;
                    }
                }
            } else if (bfPhase == 2 && hit >= 0) {
                const ReferenceAnswer* ref = currentMission->referenceAnswer;
                if (ref != nullptr && bfPathPos < ref->pathLength) {
                    int expectedV = ref->pathVertices[bfPathPos];
                    if (hit == expectedV) {
                        bfFeedback = 0;
                        wrongFlashVertex = -1;
                        ++bfPathPos;
                        if (bfPathPos >= ref->pathLength) {
                            ValidationResult vr = Validator::validateBellmanFord(
                                g, currentMission->startVertex, currentMission->endVertex,
                                bfDist, bfParent, false, ref);
                            lastValid = vr.valid;
                            heatFailed = false;
                            lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                            scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                            currentScreen = SCREEN_RESULT;
                        }
                    } else if (hit != ref->pathVertices[0] || bfPathPos > 1) {
                        scoreManager->addMistake();
                        wrongFlashVertex = hit;
                        wrongFlashTimer = 0.6f;
                        bfFeedback = 4;
                    }
                }
            }
        } else if (currentMission->algorithmType == ALGO_BIPARTITE && hit >= 0) {
            if (bipColour[hit] != -1) {
                return;
            }
            bool hasColouredNbr = false;
            bool has0 = false;
            bool has1 = false;
            int conflictEid = -1;
            AdjNode* curr = g->getNeighbours(hit);
            while (curr != nullptr) {
                int c = bipColour[curr->to];
                if (c != -1) {
                    hasColouredNbr = true;
                    if (c == 0) has0 = true;
                    if (c == 1) has1 = true;
                    if (c == bipSelectedColour && conflictEid < 0) {
                        conflictEid = curr->edgeId;
                    }
                }
                curr = curr->next;
            }
            if (!hasColouredNbr) {
                bipFeedback = 3;
                return;
            }
            if (has0 && has1) {
                bipConflict = true;
                bipConflictEdge = conflictEid;
                bipFeedback = 2;
                return;
            }
            if ((bipSelectedColour == 0 && has0) || (bipSelectedColour == 1 && has1)) {
                scoreManager->addMistake();
                wrongFlashVertex = hit;
                wrongFlashTimer = 0.6f;
                bipFeedback = 2;
                return;
            }
            bipColour[hit] = bipSelectedColour;
            bipFeedback = 1;
            wrongFlashVertex = -1;
            if (bipartiteDemoMode == 0 && !bipConflict && bipMcqAnswer == 0) {
                bool allColoured = true;
                for (int v = 0; v < g->vertexCount(); ++v) {
                    if (bipColour[v] == -1) {
                        allColoured = false;
                        break;
                    }
                }
                if (allColoured) {
                    ValidationResult vr = Validator::validateBipartite(
                        g, bipColour, false, currentMission->referenceAnswer);
                    lastValid = vr.valid;
                    lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                    scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                    currentScreen = SCREEN_RESULT;
                }
            }
        } else if (currentMission->algorithmType == ALGO_BRIDGES) {
            const ReferenceAnswer* ref = currentMission->referenceAnswer;
            if (ref == nullptr) {
                return;
            }
            if (hit >= 0) {
                if (!tarjanPlayerArtic[hit]) {
                    if (ref->refArtic[hit]) {
                        tarjanPlayerArtic[hit] = true;
                        tarjanFeedback = 1;
                        wrongFlashVertex = -1;
                    } else {
                        scoreManager->addMistake();
                        wrongFlashVertex = hit;
                        wrongFlashTimer = 0.6f;
                        tarjanFeedback = 2;
                        return;
                    }
                }
            } else {
                int clickedEdge = -1;
                float bestDistSq = 14.0f * 14.0f;
                for (int e = 0; e < g->edgeCount(); ++e) {
                    const Edge* ed = g->getEdge(e);
                    const Vertex* vf = g->getVertex(ed->from);
                    const Vertex* vt = g->getVertex(ed->to);
                    if (vf == nullptr || vt == nullptr) {
                        continue;
                    }
                    float vx = vt->x - vf->x;
                    float vy = vt->y - vf->y;
                    float wx = pos.x - vf->x;
                    float wy = pos.y - vf->y;
                    float segLenSq = vx * vx + vy * vy;
                    float t = (segLenSq > 0.001f) ? ((wx * vx + wy * vy) / segLenSq) : 0.0f;
                    if (t < 0.0f) t = 0.0f;
                    if (t > 1.0f) t = 1.0f;
                    float px = vf->x + t * vx;
                    float py = vf->y + t * vy;
                    float dx = pos.x - px;
                    float dy = pos.y - py;
                    float dSq = dx * dx + dy * dy;
                    if (dSq <= bestDistSq) {
                        bestDistSq = dSq;
                        clickedEdge = e;
                    }
                }
                if (clickedEdge >= 0 && !tarjanPlayerBridge[clickedEdge]) {
                    if (ref->refBridges[clickedEdge]) {
                        tarjanPlayerBridge[clickedEdge] = true;
                        tarjanFeedback = 1;
                    } else {
                        scoreManager->addMistake();
                        tarjanFeedback = 3;
                        return;
                    }
                }
            }

            bool allFound = true;
            for (int v = 0; v < g->vertexCount(); ++v) {
                if (tarjanPlayerArtic[v] != ref->refArtic[v]) {
                    allFound = false;
                    break;
                }
            }
            if (allFound) {
                for (int e = 0; e < g->edgeCount(); ++e) {
                    if (tarjanPlayerBridge[e] != ref->refBridges[e]) {
                        allFound = false;
                        break;
                    }
                }
            }
            if (allFound) {
                ValidationResult vr = Validator::validateBridgesArticulation(
                    g, tarjanPlayerBridge, tarjanPlayerArtic, ref);
                lastValid = vr.valid;
                lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                currentScreen = SCREEN_RESULT;
            }
        } else if (currentMission->algorithmType == ALGO_MAXFLOW && !mfDone) {
            int u = (mfPathLen > 0) ? mfPath[mfPathLen - 1] : currentMission->startVertex;
            if (hit == currentMission->startVertex && mfPathLen > 1) {
                mfPathLen = 1;
                mfPath[0] = currentMission->startVertex;
                mfFeedback = 0;
                return;
            }
            int nextV = hit;
            if (nextV < 0) {
                int clickedEdge = -1;
                float bestDistSq = 14.0f * 14.0f;
                for (int e = 0; e < g->edgeCount(); ++e) {
                    const Edge* ed = g->getEdge(e);
                    const Vertex* vf = g->getVertex(ed->from);
                    const Vertex* vt = g->getVertex(ed->to);
                    if (vf == nullptr || vt == nullptr) continue;
                    float vx = vt->x - vf->x;
                    float vy = vt->y - vf->y;
                    float wx = pos.x - vf->x;
                    float wy = pos.y - vf->y;
                    float segLenSq = vx * vx + vy * vy;
                    float t = (segLenSq > 0.001f) ? ((wx * vx + wy * vy) / segLenSq) : 0.0f;
                    if (t < 0.0f) t = 0.0f;
                    if (t > 1.0f) t = 1.0f;
                    float px = vf->x + t * vx;
                    float py = vf->y + t * vy;
                    float dx = pos.x - px;
                    float dy = pos.y - py;
                    float dSq = dx * dx + dy * dy;
                    if (dSq <= bestDistSq) {
                        bestDistSq = dSq;
                        clickedEdge = e;
                    }
                }
                if (clickedEdge >= 0) {
                    const Edge* ed = g->getEdge(clickedEdge);
                    if (ed->from == u) nextV = ed->to;
                    else if (ed->to == u) nextV = ed->from;
                }
            }
            if (nextV >= 0) {
                bool inPath = false;
                for (int i = 0; i < mfPathLen; ++i) {
                    if (mfPath[i] == nextV) {
                        inPath = true;
                        break;
                    }
                }
                if (!inPath && mfResidual[u][nextV] > 0 && mfPathLen < MAX_V) {
                    mfPath[mfPathLen++] = nextV;
                    mfFeedback = 1;
                    wrongFlashVertex = -1;
                    if (nextV == currentMission->endVertex) {
                        int bn = INF_DIST;
                        for (int i = 0; i < mfPathLen - 1; ++i) {
                            int rCap = mfResidual[mfPath[i]][mfPath[i + 1]];
                            if (rCap < bn) bn = rCap;
                        }
                        for (int i = 0; i < mfPathLen - 1; ++i) {
                            int a = mfPath[i];
                            int b = mfPath[i + 1];
                            mfResidual[a][b] -= bn;
                            mfResidual[b][a] += bn;
                            if (mfCap[a][b] > 0) {
                                mfFlow[a][b] += bn;
                            } else {
                                mfFlow[b][a] -= bn;
                            }
                        }
                        mfTotalFlow += bn;
                        mfPathLen = 1;
                        mfPath[0] = currentMission->startVertex;
                        if (!mfHasAugmentingPath()) {
                            mfDone = true;
                            ValidationResult vr = Validator::validateMaxFlow(
                                g, currentMission->startVertex, currentMission->endVertex,
                                mfFlow, mfTotalFlow, currentMission->referenceAnswer);
                            lastValid = vr.valid;
                            lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                            scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                            currentScreen = SCREEN_RESULT;
                        }
                    }
                } else {
                    scoreManager->addMistake();
                    if (hit >= 0) {
                        wrongFlashVertex = hit;
                        wrongFlashTimer = 0.6f;
                    }
                    mfFeedback = 2;
                }
            }
        } else if (currentMission->algorithmType == ALGO_TOPO && hit >= 0 && !animController->isFinished()) {
            int foundIdx = -1;
            int expectedV = -1;
            int total = animController->getTotalCount();
            for (int i = animController->getCurrentIndex() + 1; i < total; ++i) {
                const StateSnapshot* nextSnap = animController->getSnapshotAt(i);
                if (nextSnap != nullptr &&
                    (nextSnap->stepType == STEP_VISIT ||
                     (currentMission->algorithmType == ALGO_BIPARTITE && nextSnap->stepType == STEP_ENQUEUE))) {
                    foundIdx = i;
                    expectedV = nextSnap->highlightVertex;
                    break;
                }
            }
            if (foundIdx >= 0) {
                if (hit == expectedV) {
                    questionFeedback = 0;
                    while (animController->getCurrentIndex() < foundIdx) {
                        animController->stepForward();
                    }
                } else {
                    scoreManager->addMistake();
                    wrongFlashVertex = hit;
                    wrongFlashTimer = 0.6f;
                    questionFeedback = 2;
                }
            } else {
                animController->stepForward();
            }
        } else if ((currentMission->algorithmType == ALGO_KRUSKAL ||
                    currentMission->algorithmType == ALGO_PRIM) && !animController->isFinished()) {
            int clickedEdge = -1;
            float bestDistSq = 14.0f * 14.0f;
            for (int e = 0; e < g->edgeCount(); ++e) {
                const Edge* ed = g->getEdge(e);
                const Vertex* vf = g->getVertex(ed->from);
                const Vertex* vt = g->getVertex(ed->to);
                if (vf == nullptr || vt == nullptr) {
                    continue;
                }
                float vx = vt->x - vf->x;
                float vy = vt->y - vf->y;
                float wx = pos.x - vf->x;
                float wy = pos.y - vf->y;
                float segLenSq = vx * vx + vy * vy;
                float t = (segLenSq > 0.001f) ? ((wx * vx + wy * vy) / segLenSq) : 0.0f;
                if (t < 0.0f) t = 0.0f;
                if (t > 1.0f) t = 1.0f;
                float px = vf->x + t * vx;
                float py = vf->y + t * vy;
                float dx = pos.x - px;
                float dy = pos.y - py;
                float dSq = dx * dx + dy * dy;
                if (dSq <= bestDistSq) {
                    bestDistSq = dSq;
                    clickedEdge = e;
                }
            }
            if (clickedEdge >= 0) {
                int foundIdx = -1;
                int expectedE = -1;
                int total = animController->getTotalCount();
                for (int i = animController->getCurrentIndex() + 1; i < total; ++i) {
                    const StateSnapshot* nextSnap = animController->getSnapshotAt(i);
                    if (nextSnap != nullptr && nextSnap->stepType == STEP_ACCEPT) {
                        foundIdx = i;
                        expectedE = nextSnap->highlightEdge;
                        break;
                    }
                }
                if (foundIdx >= 0) {
                    if (clickedEdge == expectedE) {
                        questionFeedback = 0;
                        while (animController->getCurrentIndex() < foundIdx) {
                            animController->stepForward();
                        }
                    } else {
                        scoreManager->addMistake();
                        questionFeedback = 2;
                    }
                } else {
                    animController->stepForward();
                }
            }
        }
    }
}

void UIController::drawResult(sf::Vector2f mousePos) {
    sf::RectangleShape card({1000.0f, 580.0f});
    card.setPosition({140.0f, 70.0f});
    card.setFillColor(lastValid ? sf::Color(8, 26, 18) : sf::Color(30, 12, 16));
    card.setOutlineThickness(2.5f);
    card.setOutlineColor(lastValid ? sf::Color(34, 185, 90) : sf::Color(220, 40, 60));
    renderer->getWindow().draw(card);

    renderer->drawText(lastValid ? "LEVEL COMPLETE" : "MISSION FAILED",
                       lastValid ? 450.0f : 465.0f, 102.0f, 44,
                       lastValid ? sf::Color(218, 165, 32) : sf::Color(220, 40, 60));

    if (currentMission != nullptr) {
        renderer->drawText(currentMission->missionTitle, 520.0f, 160.0f, 23, sf::Color(235, 242, 250));
    }

    for (int k = 0; k < 3; ++k) {
        float sx = 578.0f + static_cast<float>(k) * 62.0f;
        drawStarShape(sx, 218.0f, 24.0f, 10.5f, k < lastStars);
    }

    char statLine[96];
    if (heatFailed) {
        std::snprintf(statLine, sizeof(statLine), "Stars: 0 / 3   |   Mistakes: %d   |   Status: Heat Limit Reached",
                      scoreManager->getMistakes());
    } else {
        std::snprintf(statLine, sizeof(statLine), "Stars: %d / 3   |   Mistakes: %d   |   Status: %s",
                      lastStars, scoreManager->getMistakes(), lastValid ? "Cleared" : "Failed");
    }
    renderer->drawText(statLine, 418.0f, 262.0f, 18, sf::Color(195, 210, 226));

    const char* refSummary = "Reference Answers:  Q1 = 3 (deg B)   |   Q2 = E (neighbour of F)   |   Q3 = 7 (edges)";
    if (currentMission != nullptr && currentMission->algorithmType == ALGO_BFS_DFS) {
        refSummary = "BFS Order: A, B, C, D, E   |   DFS Order: A, B, D, C, E   |   Components: 2   |   Cycle: Yes";
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_DIJKSTRA) {
        refSummary = "Optimal Path: Vault -> A -> D -> C -> F -> Airfield   |   Total Cost: 14";
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_BELLMAN_FORD) {
        refSummary = "Optimal Path: Vault -> B -> C -> E -> Airfield   |   Total Cost: 9   |   Neg Cycle: None";
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_KRUSKAL) {
        refSummary = "MST Edges: D-E(1), A-C(2), B-D(3), A-B(4), E-G(4), D-F(5)   |   Total Weight: 19";
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_PRIM) {
        refSummary = "MST Edges: Plant-A(3), A-C(2), C-E(3), B-C(4), C-D(4), D-F(2)   |   Total Weight: 18";
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_TOPO) {
        refSummary = "Topological Order: Scout -> Hack -> Disable -> Breach -> Grab -> Escape";
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_BIPARTITE) {
        refSummary = "Bipartite Teams: Group A = {A, C, F}   |   Group B = {B, D, E}   |   No Conflicts";
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_BRIDGES) {
        refSummary = "Bridges: C-D, D-E, F-H   |   Articulation Points: C, D, E, F";
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_MAXFLOW) {
        refSummary = "Max Flow: 16   |   Min Cut: A->C(7) + B->D(9) = 16";
    }
    renderer->drawText(refSummary, 200.0f, 306.0f, 17,
                       lastValid ? sf::Color(70, 205, 115) : sf::Color(235, 110, 125));

    if (currentMission != nullptr && currentMission->referenceAnswer != nullptr) {
        drawWrappedText(currentMission->referenceAnswer->explanation, 200.0f, 344.0f, 84, 17,
                        sf::Color(190, 208, 224));
    }

    bool hasNext = lastValid && !(currentAct == 5 && currentMissionNum == 2);
    if (hasNext) {
        renderer->drawButton("Retry Level [R]", 340.0f, 455.0f, 275.0f, 50.0f,
                             hitTest(340.0f, 455.0f, 275.0f, 50.0f, mousePos));
        renderer->drawButton("Next Level [N]", 665.0f, 455.0f, 275.0f, 50.0f,
                             true || hitTest(665.0f, 455.0f, 275.0f, 50.0f, mousePos));
    } else {
        renderer->drawButton("Retry Level [R]", 502.0f, 455.0f, 275.0f, 50.0f,
                             hitTest(502.0f, 455.0f, 275.0f, 50.0f, mousePos));
    }
    renderer->drawButton("Campaign Map [Esc]", 465.0f, 525.0f, 350.0f, 48.0f,
                         hitTest(465.0f, 525.0f, 350.0f, 48.0f, mousePos));
}

void UIController::handleResultClick(sf::Vector2f pos) {
    bool hasNext = lastValid && !(currentAct == 5 && currentMissionNum == 2);
    if (hasNext) {
        if (hitTest(340.0f, 455.0f, 275.0f, 50.0f, pos)) {
            resetLevelState();
            currentScreen = SCREEN_LEVEL;
        } else if (hitTest(665.0f, 455.0f, 275.0f, 50.0f, pos)) {
            int nextAct = (currentMissionNum == 1) ? currentAct : (currentAct + 1);
            int nextMis = (currentMissionNum == 1) ? 2 : 1;
            openMission(nextAct, nextMis);
        } else if (hitTest(465.0f, 525.0f, 350.0f, 48.0f, pos)) {
            animController->setSnapshotList(nullptr);
            LevelManager::freeMission(currentMission);
            currentMission = nullptr;
            scoreManager->startNonRouteMission();
            currentScreen = SCREEN_CAMPAIGN;
        }
        return;
    }

    if (hitTest(502.0f, 455.0f, 275.0f, 50.0f, pos)) {
        resetLevelState();
        currentScreen = SCREEN_LEVEL;
    } else if (hitTest(465.0f, 525.0f, 350.0f, 48.0f, pos)) {
        animController->setSnapshotList(nullptr);
        LevelManager::freeMission(currentMission);
        currentMission = nullptr;
        scoreManager->startNonRouteMission();
        currentScreen = SCREEN_CAMPAIGN;
    }
}
