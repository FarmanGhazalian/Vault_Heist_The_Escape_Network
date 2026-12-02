#include "UIController.h"
#include "../application/Validator.h"
#include "../domain/GraphAlgorithms.h"
#include <iostream>
#include <optional>
#include <cstdio>

UIController::UIController(Renderer* renderer, ScoreManager* scoreManager)
    : renderer(renderer),
      scoreManager(scoreManager),
      animController(new AnimController()),
      statePanel(new StatePanel()),
      currentMission(nullptr),
      currentScreen(SCREEN_MENU),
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
      heatFailed(false) {
    for (int i = 0; i < 3; ++i) {
        playerAnswers[i] = -1;
    }
}

UIController::~UIController() {
    LevelManager::freeMission(currentMission);
    currentMission = nullptr;
    delete statePanel;
    delete animController;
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
        StateSnapshotList* list = GraphAlgorithms::runDijkstra(currentMission->graph, currentMission->startVertex);
        animController->setSnapshotList(list);
    } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
        scoreManager->startRouteMission(currentMission->referenceAnswer->totalCost);
        StateSnapshotList* list = GraphAlgorithms::runBellmanFord(currentMission->graph, currentMission->startVertex);
        animController->setSnapshotList(list);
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
    for (int i = 0; i < 3; ++i) {
        playerAnswers[i] = -1;
    }
    scoreManager->resetMistakes();
    prepareTraversalSnapshots();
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
            } else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::U &&
                    keyPressed->control &&
                    keyPressed->shift) {
                    scoreManager->toggleUnlockAll();
                }
            } else if (const auto* mouseBtn = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseBtn->button == sf::Mouse::Button::Left) {
                    sf::Vector2f clickPos = window.mapPixelToCoords(mouseBtn->position);
                    if (currentScreen == SCREEN_MENU) {
                        handleMenuClick(clickPos);
                    } else if (currentScreen == SCREEN_CAMPAIGN) {
                        handleCampaignClick(clickPos);
                    } else if (currentScreen == SCREEN_INSTRUCTIONS) {
                        handleInstructionsClick(clickPos);
                    } else if (currentScreen == SCREEN_LEVEL) {
                        handleLevelClick(clickPos);
                    } else if (currentScreen == SCREEN_RESULT) {
                        handleResultClick(clickPos);
                    }
                }
            }
        }

        if (!renderer->isOpen()) {
            break;
        }

        if (currentScreen == SCREEN_LEVEL) {
            animController->update(dt);
        }

        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        renderer->clear();
        if (currentScreen == SCREEN_MENU) {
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
    renderer->drawText("CAMPAIGN MAP", 470.0f, 26.0f, 36, sf::Color(218, 165, 32));
    char progBuf[64];
    std::snprintf(progBuf, sizeof(progBuf), "Stars: %d / 30   |   Cleared: %d / 10",
                  scoreManager->getTotalStars(), scoreManager->getCompletedCount());
    renderer->drawText(progBuf, 845.0f, 36.0f, 20, sf::Color(200, 214, 232));
    renderer->drawText(scoreManager->isAllUnlocked()
                           ? "Ctrl+Shift+U: Lock Unearned Levels"
                           : "Ctrl+Shift+U: Unlock All Levels",
                       845.0f, 64.0f, 15,
                       scoreManager->isAllUnlocked() ? sf::Color(218, 165, 32) : sf::Color(145, 160, 180));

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
                    openMission(actNum, missionNum);
                }
                return;
            }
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

    renderer->drawPanel(20.0f, 80.0f, 780.0f, 480.0f, "City Network");
    renderer->drawLegend(260.0f, 92.0f);

    Graph* g = currentMission->graph;
    const StateSnapshot* snap = animController->currentSnapshot();

    bool sinkSettled = false;
    int routePath[MAX_V];
    int routeLen = 0;
    if (currentMission->algorithmType == ALGO_DIJKSTRA && snap != nullptr) {
        for (int i = 0; i < snap->visitedCount; ++i) {
            if (snap->visitedVertices[i] == currentMission->endVertex) {
                sinkSettled = true;
                break;
            }
        }
        if (sinkSettled || animController->isFinished()) {
            routeLen = GraphAlgorithms::reconstructPath(
                snap->parentMap, currentMission->startVertex, currentMission->endVertex, routePath);
            if (!routeHeatApplied && routeLen > 1) {
                for (int i = 0; i < routeLen - 1; ++i) {
                    int u = routePath[i];
                    int v = routePath[i + 1];
                    int bestW = INF_DIST;
                    AdjNode* c = g->getNeighbours(u);
                    while (c != nullptr) {
                        if (c->to == v && c->weight < bestW) {
                            bestW = c->weight;
                        }
                        c = c->next;
                    }
                    if (bestW < INF_DIST) {
                        scoreManager->addHeat(bestW);
                    }
                }
                routeHeatApplied = true;
                if (scoreManager->isOver()) {
                    heatFailed = true;
                    lastValid = false;
                    lastStars = 0;
                    currentScreen = SCREEN_RESULT;
                    return;
                }
            }
        }
    } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD && snap != nullptr && animController->isFinished()) {
        if (!snap->cycleFound) {
            routeLen = GraphAlgorithms::reconstructPath(
                snap->parentMap, currentMission->startVertex, currentMission->endVertex, routePath);
            if (!routeHeatApplied && routeLen > 1) {
                for (int i = 0; i < routeLen - 1; ++i) {
                    int u = routePath[i];
                    int v = routePath[i + 1];
                    int bestW = INF_DIST;
                    AdjNode* c = g->getNeighbours(u);
                    while (c != nullptr) {
                        if (c->to == v && c->weight < bestW) {
                            bestW = c->weight;
                        }
                        c = c->next;
                    }
                    int heatPenalty = (bestW > 0) ? bestW : 1;
                    scoreManager->addHeat(heatPenalty);
                }
                routeHeatApplied = true;
                if (scoreManager->isOver()) {
                    heatFailed = true;
                    lastValid = false;
                    lastStars = 0;
                    currentScreen = SCREEN_RESULT;
                    return;
                }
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
                    if (snap->cycleFound && e == snap->cycleEdge) {
                        es = VS_REJECTED;
                    } else if (e == snap->highlightEdge) {
                        es = (snap->stepType == STEP_ENQUEUE) ? VS_FRONTIER : VS_CURRENT;
                    }
                } else if (currentMission->algorithmType == ALGO_DIJKSTRA ||
                           currentMission->algorithmType == ALGO_BELLMAN_FORD) {
                    bool onRoute = false;
                    for (int k = 0; k < routeLen - 1; ++k) {
                        if (edge->from == routePath[k] && edge->to == routePath[k + 1]) {
                            onRoute = true;
                            break;
                        }
                    }
                    if (snap->cycleFound && e == snap->cycleEdge) {
                        es = VS_REJECTED;
                    } else if (onRoute) {
                        es = VS_ACCEPTED;
                    } else if (e == snap->highlightEdge) {
                        es = VS_CURRENT;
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
                } else if (currentMission->algorithmType == ALGO_TOPO ||
                           currentMission->algorithmType == ALGO_BIPARTITE) {
                    if (snap->cycleFound && e == snap->cycleEdge) {
                        es = VS_REJECTED;
                    } else if (e == snap->highlightEdge) {
                        es = VS_CURRENT;
                    }
                } else if (currentMission->algorithmType == ALGO_BRIDGES) {
                    if (snap->isBridge[e]) {
                        es = VS_ACCEPTED;
                    } else if (e == snap->highlightEdge) {
                        es = VS_CURRENT;
                    }
                } else if (currentMission->algorithmType == ALGO_MAXFLOW) {
                    bool onAug = false;
                    for (int k = 0; k < snap->visitedCount - 1; ++k) {
                        if (snap->visitedVertices[k] == edge->from && snap->visitedVertices[k + 1] == edge->to) {
                            onAug = true;
                            break;
                        }
                    }
                    int fVal = snap->flowMatrix[edge->from][edge->to];
                    if (onAug) {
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
                int fVal = (snap != nullptr) ? snap->flowMatrix[edge->from][edge->to] : 0;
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
            } else if (snap != nullptr && currentMission->algorithmType == ALGO_BIPARTITE) {
                if (snap->cycleFound && v == snap->highlightVertex) {
                    vs = VS_REJECTED;
                } else if (snap->colour[v] == 0) {
                    vs = VS_FRONTIER;
                } else if (snap->colour[v] == 1) {
                    vs = VS_ACCEPTED;
                }
                if (v == snap->highlightVertex && !snap->cycleFound) {
                    vs = VS_CURRENT;
                }
            } else if (snap != nullptr && currentMission->algorithmType == ALGO_BRIDGES) {
                for (int i = 0; i < snap->visitedCount; ++i) {
                    if (snap->visitedVertices[i] == v) {
                        vs = VS_VISITED;
                        break;
                    }
                }
                if (snap->isArticulation[v]) {
                    vs = VS_ACCEPTED;
                }
                if (v == snap->highlightVertex) {
                    vs = VS_CURRENT;
                }
            } else if (snap != nullptr && currentMission->algorithmType == ALGO_MAXFLOW) {
                if (snap->stepType == STEP_DONE) {
                    vs = (snap->colour[v] == 1) ? VS_FRONTIER : VS_VISITED;
                } else {
                    for (int i = 0; i < snap->visitedCount; ++i) {
                        if (snap->visitedVertices[i] == v) {
                            vs = VS_CURRENT;
                            break;
                        }
                    }
                }
            } else if (snap != nullptr) {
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

        renderer->drawButton("List", 820.0f, 80.0f, 140.0f, 34.0f,
                             activeTab == 0 || hitTest(820.0f, 80.0f, 140.0f, 34.0f, mousePos));
        renderer->drawButton("Matrix", 970.0f, 80.0f, 140.0f, 34.0f,
                             activeTab == 1 || hitTest(970.0f, 80.0f, 140.0f, 34.0f, mousePos));
        renderer->drawButton("Edges", 1120.0f, 80.0f, 140.0f, 34.0f,
                             activeTab == 2 || hitTest(1120.0f, 80.0f, 140.0f, 34.0f, mousePos));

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
            statePanel->draw(renderer, 820.0f, 120.0f, 440.0f, 232.0f, "Adjacency List", linePtrs, lineCount);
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
            statePanel->draw(renderer, 820.0f, 120.0f, 440.0f, 232.0f, "Adjacency Matrix", linePtrs, lineCount);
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
            statePanel->draw(renderer, 820.0f, 120.0f, 440.0f, 232.0f, "Edge List", linePtrs, lineCount);
        }

        if (currentMission->referenceAnswer->explanation[0] == 'T') {
            renderer->drawPanel(820.0f, 364.0f, 440.0f, 196.0f, "Mission Status");
            renderer->drawText("TODO: implemented in a later slice.", 836.0f, 420.0f, 18, sf::Color(200, 210, 224));
        } else {
            renderer->drawPanel(820.0f, 364.0f, 440.0f, 196.0f, "Knowledge Check");
            renderer->drawText(LevelManager::getQuestionText(currentQuestion), 836.0f, 400.0f, 18, sf::Color(235, 240, 248));

            for (int opt = 0; opt < 4; ++opt) {
                float bx = (opt % 2 == 0) ? 836.0f : 1048.0f;
                float by = (opt < 2) ? 436.0f : 484.0f;
                renderer->drawButton(LevelManager::getOptionText(currentQuestion, opt),
                                     bx, by, 196.0f, 38.0f, hitTest(bx, by, 196.0f, 38.0f, mousePos));
            }

            if (questionFeedback == 2) {
                renderer->drawText("Wrong X - try again", 836.0f, 530.0f, 17, sf::Color(220, 20, 60));
            }
        }

        renderer->drawDisabledButton("Step (N/A)", 20.0f, 662.0f, 140.0f, 42.0f);
        renderer->drawDisabledButton("Run (N/A)", 174.0f, 662.0f, 140.0f, 42.0f);
    } else if (currentMission->algorithmType == ALGO_BFS_DFS) {
        if (questionFeedback == 2) {
            renderer->drawText("Wrong vertex X - check the queue/stack order!", 36.0f, 524.0f, 17, sf::Color(220, 20, 60));
        } else {
            renderer->drawText("Click the next vertex to advance, or press Step / Run.", 36.0f, 524.0f, 17, sf::Color(160, 172, 188));
        }

        renderer->drawButton("BFS (Queue)", 820.0f, 80.0f, 212.0f, 34.0f,
                             activeTraversal == 0 || hitTest(820.0f, 80.0f, 212.0f, 34.0f, mousePos));
        renderer->drawButton("DFS (Stack)", 1048.0f, 80.0f, 212.0f, 34.0f,
                             activeTraversal == 1 || hitTest(1048.0f, 80.0f, 212.0f, 34.0f, mousePos));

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
            for (int i = 0; i < snap->visitedCount && vp < 72; ++i) {
                const Vertex* vv = g->getVertex(snap->visitedVertices[i]);
                if (vv != nullptr) {
                    vp += std::snprintf(lineBuf[lineCount] + vp, 80 - vp, " %s", vv->label);
                }
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            std::snprintf(lineBuf[lineCount], 80, "Connected Components: %d", cachedComponentCount);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            if (snap->cycleFound) {
                const Edge* ce = g->getEdge(snap->cycleEdge);
                if (ce != nullptr) {
                    std::snprintf(lineBuf[lineCount], 80, "Cycle: YES (back-edge %s-%s)",
                                  g->getVertex(ce->from)->label, g->getVertex(ce->to)->label);
                } else {
                    std::snprintf(lineBuf[lineCount], 80, "Cycle: YES");
                }
            } else {
                std::snprintf(lineBuf[lineCount], 80, "Cycle: not yet detected");
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        statePanel->draw(renderer, 820.0f, 120.0f, 440.0f, 440.0f,
                         (activeTraversal == 0) ? "BFS State" : "DFS State", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (animController->isFinished()) {
            renderer->drawButton("Finish", 660.0f, 662.0f, 140.0f, 42.0f, hitTest(660.0f, 662.0f, 140.0f, 42.0f, mousePos));
        }
    } else if (currentMission->algorithmType == ALGO_DIJKSTRA) {
        if (questionFeedback == 2) {
            renderer->drawText("Wrong: pick the smallest tentative distance among unsettled vertices",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else if (sinkSettled || animController->isFinished()) {
            renderer->drawText("Airfield settled! Click 'Confirm Route' to validate your escape.",
                               36.0f, 524.0f, 17, sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Click the unsettled vertex with the smallest tentative distance.",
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

            std::snprintf(lineBuf[lineCount], 80, "  Vertex    Dist    Parent   Status");
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            for (int v = 0; v < g->vertexCount() && lineCount < 12; ++v) {
                bool isSettled = false;
                for (int i = 0; i < snap->visitedCount; ++i) {
                    if (snap->visitedVertices[i] == v) {
                        isSettled = true;
                        break;
                    }
                }
                const char* marker = (v == snap->highlightVertex) ? ">" : " ";
                char distStr[16];
                if (snap->distances[v] >= INF_DIST) {
                    std::snprintf(distStr, sizeof(distStr), "INF");
                } else {
                    std::snprintf(distStr, sizeof(distStr), "%d", snap->distances[v]);
                }
                const char* parStr = "-";
                if (snap->parentMap[v] >= 0) {
                    parStr = g->getVertex(snap->parentMap[v])->label;
                }
                const char* statStr = isSettled ? "settled" : ((snap->distances[v] < INF_DIST) ? "open" : "-");
                std::snprintf(lineBuf[lineCount], 80, "%s %-8s  %-6s  %-7s  %s",
                              marker, g->getVertex(v)->label, distStr, parStr, statStr);
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }

            int fp = std::snprintf(lineBuf[lineCount], 80, "Open:");
            for (int i = 0; i < snap->queueSize && fp < 72; ++i) {
                const Vertex* fv = g->getVertex(snap->queueContents[i]);
                if (fv != nullptr) {
                    fp += std::snprintf(lineBuf[lineCount] + fp, 80 - fp, " %s", fv->label);
                }
            }
            if (snap->queueSize == 0) {
                std::snprintf(lineBuf[lineCount] + fp, 80 - fp, " [none]");
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        statePanel->draw(renderer, 820.0f, 80.0f, 440.0f, 480.0f, "Dijkstra Distance Table", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (sinkSettled || animController->isFinished()) {
            renderer->drawButton("Confirm Route", 630.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(630.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
        if (animController->isFinished()) {
            renderer->drawText("Bellman-Ford complete! Click 'Confirm Route' to validate.",
                               36.0f, 524.0f, 17, sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Use Step or Run to execute V-1 relaxation passes and negative cycle check.",
                               36.0f, 524.0f, 17, sf::Color(160, 172, 188));
        }

        char lineBuf[14][80];
        const char* linePtrs[14];
        int lineCount = 0;

        if (snap != nullptr) {
            int passNum = (snap->queueSize > 0) ? snap->queueContents[0] : (g->vertexCount() - 1);
            std::snprintf(lineBuf[lineCount], 80, "Step %d / %d  (Pass %d of %d)",
                          animController->getCurrentIndex() + 1, animController->getTotalCount(),
                          passNum, g->vertexCount() - 1);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            std::snprintf(lineBuf[lineCount], 80, "  Vertex    Dist    Parent");
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            for (int v = 0; v < g->vertexCount() && lineCount < 12; ++v) {
                const char* marker = (v == snap->highlightVertex) ? ">" : " ";
                char distStr[16];
                if (snap->distances[v] >= INF_DIST) {
                    std::snprintf(distStr, sizeof(distStr), "INF");
                } else {
                    std::snprintf(distStr, sizeof(distStr), "%d", snap->distances[v]);
                }
                const char* parStr = "-";
                if (snap->parentMap[v] >= 0) {
                    parStr = g->getVertex(snap->parentMap[v])->label;
                }
                std::snprintf(lineBuf[lineCount], 80, "%s %-8s  %-6s  %s",
                              marker, g->getVertex(v)->label, distStr, parStr);
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }

            std::snprintf(lineBuf[lineCount], 80, "Neg Cycle: %s",
                          snap->cycleFound ? "YES (reachable!)" : "None");
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        statePanel->draw(renderer, 820.0f, 80.0f, 440.0f, 480.0f, "Bellman-Ford Distances", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (animController->isFinished()) {
            renderer->drawButton("Confirm Route", 630.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(630.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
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

        statePanel->draw(renderer, 820.0f, 80.0f, 440.0f, 480.0f, "Kruskal + Union-Find", linePtrs, lineCount);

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

        statePanel->draw(renderer, 820.0f, 80.0f, 440.0f, 480.0f, "Prim MST State", linePtrs, lineCount);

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

        statePanel->draw(renderer, 820.0f, 80.0f, 440.0f, 480.0f, "Kahn Topological Sort", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (animController->isFinished()) {
            renderer->drawButton("Confirm Order", 630.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(630.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    } else if (currentMission->algorithmType == ALGO_BIPARTITE) {
        if (questionFeedback == 2) {
            renderer->drawText("Wrong vertex X - follow BFS two-colouring order!",
                               36.0f, 524.0f, 16, sf::Color(220, 20, 60));
        } else if (animController->isFinished()) {
            renderer->drawText((snap != nullptr && snap->cycleFound)
                                   ? "Odd-cycle conflict detected! Switch back to Bipartite Case to finish."
                                   : "Two-colouring complete! Click 'Confirm Teams' to validate.",
                               36.0f, 524.0f, 16,
                               (snap != nullptr && snap->cycleFound) ? sf::Color(220, 20, 60) : sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Click the next vertex to colour, or press Step / Run.",
                               36.0f, 524.0f, 17, sf::Color(160, 172, 188));
        }

        renderer->drawButton("Bipartite Case", 820.0f, 80.0f, 212.0f, 34.0f,
                             bipartiteDemoMode == 0 || hitTest(820.0f, 80.0f, 212.0f, 34.0f, mousePos));
        renderer->drawButton("Odd-Cycle Demo", 1048.0f, 80.0f, 212.0f, 34.0f,
                             bipartiteDemoMode == 1 || hitTest(1048.0f, 80.0f, 212.0f, 34.0f, mousePos));

        char lineBuf[14][80];
        const char* linePtrs[14];
        int lineCount = 0;

        if (snap != nullptr) {
            std::snprintf(lineBuf[lineCount], 80, "Step %d / %d",
                          animController->getCurrentIndex() + 1, animController->getTotalCount());
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            for (int v = 0; v < g->vertexCount() && lineCount < 10; ++v) {
                const char* grp = "Uncoloured";
                if (snap->colour[v] == 0) grp = "Group A (0, Blue)";
                else if (snap->colour[v] == 1) grp = "Group B (1, Green)";
                std::snprintf(lineBuf[lineCount], 80, "  %s -> %s", g->getVertex(v)->label, grp);
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }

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

            if (snap->cycleFound) {
                const Edge* ce = g->getEdge(snap->cycleEdge);
                if (ce != nullptr) {
                    std::snprintf(lineBuf[lineCount], 80, "Conflict: YES on edge %s-%s!",
                                  g->getVertex(ce->from)->label, g->getVertex(ce->to)->label);
                } else {
                    std::snprintf(lineBuf[lineCount], 80, "Conflict: YES (not bipartite)");
                }
            } else {
                std::snprintf(lineBuf[lineCount], 80, "Conflict: None (Bipartite)");
            }
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;
        }

        statePanel->draw(renderer, 820.0f, 120.0f, 440.0f, 440.0f, "Bipartite Two-Colouring", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (animController->isFinished() && bipartiteDemoMode == 0) {
            renderer->drawButton("Confirm Teams", 630.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(630.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    } else if (currentMission->algorithmType == ALGO_BRIDGES) {
        if (animController->isFinished()) {
            renderer->drawText("Tarjan DFS complete! Click 'Confirm Weak Points' to validate.",
                               36.0f, 524.0f, 17, sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Use Step or Run to trace disc[] and low[] values.",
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

            std::snprintf(lineBuf[lineCount], 80, "Vertex    disc    low     Cut?");
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            for (int v = 0; v < g->vertexCount() && lineCount < 11; ++v) {
                char dStr[12];
                char lStr[12];
                if (snap->discTime[v] < 0) std::snprintf(dStr, sizeof(dStr), "-");
                else std::snprintf(dStr, sizeof(dStr), "%d", snap->discTime[v]);
                if (snap->lowLink[v] < 0) std::snprintf(lStr, sizeof(lStr), "-");
                else std::snprintf(lStr, sizeof(lStr), "%d", snap->lowLink[v]);
                const char* marker = (v == snap->highlightVertex) ? ">" : " ";
                std::snprintf(lineBuf[lineCount], 80, "%s %-6s  %-6s  %-6s  %s",
                              marker, g->getVertex(v)->label, dStr, lStr,
                              snap->isArticulation[v] ? "YES (OK)" : "-");
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }

            int bp = std::snprintf(lineBuf[lineCount], 80, "Bridges:");
            int bFound = 0;
            for (int e = 0; e < g->edgeCount() && bp < 70; ++e) {
                if (snap->isBridge[e]) {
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

        statePanel->draw(renderer, 820.0f, 80.0f, 440.0f, 480.0f, "Tarjan Bridges & Cut Vertices", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (animController->isFinished()) {
            renderer->drawButton("Confirm Weak", 630.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(630.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    } else if (currentMission->algorithmType == ALGO_MAXFLOW) {
        if (animController->isFinished()) {
            renderer->drawText("Max flow reached! Blue = S-cut, Teal = T-cut. Click 'Confirm Flow'.",
                               36.0f, 524.0f, 16, sf::Color(34, 139, 34));
        } else {
            renderer->drawText("Use Step or Run to find BFS augmenting paths in the residual network.",
                               36.0f, 524.0f, 16, sf::Color(160, 172, 188));
        }

        char lineBuf[14][80];
        const char* linePtrs[14];
        int lineCount = 0;

        if (snap != nullptr) {
            std::snprintf(lineBuf[lineCount], 80, "Step %d / %d   Total Flow: %d",
                          animController->getCurrentIndex() + 1, animController->getTotalCount(),
                          snap->totalFlow);
            linePtrs[lineCount] = lineBuf[lineCount];
            ++lineCount;

            int ap = std::snprintf(lineBuf[lineCount], 80, "Aug Path:");
            for (int i = 0; i < snap->visitedCount && ap < 70; ++i) {
                ap += std::snprintf(lineBuf[lineCount] + ap, 80 - ap, "%s%s",
                                    (i > 0) ? "->" : " ",
                                    g->getVertex(snap->visitedVertices[i])->label);
            }
            if (snap->visitedCount == 0) {
                std::snprintf(lineBuf[lineCount] + ap, 80 - ap, " [none]");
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
                int fVal = snap->flowMatrix[ed->from][ed->to];
                int resCap = ed->capacity - fVal;
                char edgeName[24];
                std::snprintf(edgeName, sizeof(edgeName), "%s->%s",
                              g->getVertex(ed->from)->label, g->getVertex(ed->to)->label);
                std::snprintf(lineBuf[lineCount], 80, "%-12s  %2d / %-2d    fwd=%d rev=%d",
                              edgeName, fVal, ed->capacity, resCap, fVal);
                linePtrs[lineCount] = lineBuf[lineCount];
                ++lineCount;
            }
        }

        statePanel->draw(renderer, 820.0f, 80.0f, 440.0f, 480.0f, "Edmonds-Karp Flow State", linePtrs, lineCount);

        renderer->drawButton("Step", 20.0f, 662.0f, 140.0f, 42.0f, hitTest(20.0f, 662.0f, 140.0f, 42.0f, mousePos));
        renderer->drawButton("Run", 174.0f, 662.0f, 140.0f, 42.0f, hitTest(174.0f, 662.0f, 140.0f, 42.0f, mousePos));
        if (animController->isFinished()) {
            renderer->drawButton("Confirm Flow", 630.0f, 662.0f, 170.0f, 42.0f,
                                 hitTest(630.0f, 662.0f, 170.0f, 42.0f, mousePos));
        }
    }

    renderer->drawPanel(20.0f, 570.0f, 780.0f, 80.0f, "");
    drawWrappedText(currentMission->missionText, 34.0f, 582.0f, 74, 17, sf::Color(220, 228, 240));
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
        if (hitTest(820.0f, 80.0f, 140.0f, 34.0f, pos)) {
            activeTab = 0;
            return;
        }
        if (hitTest(970.0f, 80.0f, 140.0f, 34.0f, pos)) {
            activeTab = 1;
            return;
        }
        if (hitTest(1120.0f, 80.0f, 140.0f, 34.0f, pos)) {
            activeTab = 2;
            return;
        }

        if (currentMission->referenceAnswer->explanation[0] != 'T') {
            for (int opt = 0; opt < 4; ++opt) {
                float bx = (opt % 2 == 0) ? 836.0f : 1048.0f;
                float by = (opt < 2) ? 436.0f : 484.0f;
                if (hitTest(bx, by, 196.0f, 38.0f, pos)) {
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
        if (hitTest(820.0f, 80.0f, 212.0f, 34.0f, pos)) {
            activeTraversal = 0;
            resetLevelState();
            return;
        }
        if (hitTest(1048.0f, 80.0f, 212.0f, 34.0f, pos)) {
            activeTraversal = 1;
            resetLevelState();
            return;
        }
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            questionFeedback = 0;
            animController->stepForward();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            questionFeedback = 0;
            animController->startRun();
            return;
        }
        if (animController->isFinished() && hitTest(660.0f, 662.0f, 140.0f, 42.0f, pos)) {
            const StateSnapshot* snap = animController->currentSnapshot();
            if (snap != nullptr) {
                ValidationResult vr = Validator::validateTraversal(
                    currentMission->graph,
                    snap->visitedVertices,
                    snap->visitedCount,
                    snap->parentMap,
                    currentMission->startVertex,
                    currentMission->referenceAnswer);
                lastValid = vr.valid;
                lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                currentScreen = SCREEN_RESULT;
            }
            return;
        }
    } else if (currentMission->algorithmType == ALGO_DIJKSTRA) {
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

        const StateSnapshot* snap = animController->currentSnapshot();
        bool sinkSettled = false;
        if (snap != nullptr) {
            for (int i = 0; i < snap->visitedCount; ++i) {
                if (snap->visitedVertices[i] == currentMission->endVertex) {
                    sinkSettled = true;
                    break;
                }
            }
        }

        if ((sinkSettled || animController->isFinished()) &&
            hitTest(630.0f, 662.0f, 170.0f, 42.0f, pos)) {
            if (snap != nullptr) {
                int pathBuf[MAX_V];
                int pathLen = GraphAlgorithms::reconstructPath(
                    snap->parentMap, currentMission->startVertex, currentMission->endVertex, pathBuf);
                int reportedDist = snap->distances[currentMission->endVertex];
                ValidationResult vr = Validator::validateShortestPath(
                    pathBuf, pathLen, reportedDist,
                    currentMission->graph, currentMission->startVertex, currentMission->endVertex,
                    currentMission->referenceAnswer);
                lastValid = vr.valid && !scoreManager->isOver();
                lastStars = scoreManager->computeStars(
                    vr.valid, vr.optimal, reportedDist,
                    currentMission->referenceAnswer->totalCost, scoreManager->getMistakes());
                scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                currentScreen = SCREEN_RESULT;
            }
            return;
        }
    } else if (currentMission->algorithmType == ALGO_BELLMAN_FORD) {
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            animController->stepForward();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            animController->startRun();
            return;
        }
        if (animController->isFinished() && hitTest(630.0f, 662.0f, 170.0f, 42.0f, pos)) {
            const StateSnapshot* snap = animController->currentSnapshot();
            if (snap != nullptr) {
                ValidationResult vr = Validator::validateBellmanFord(
                    currentMission->graph,
                    currentMission->startVertex,
                    currentMission->endVertex,
                    snap->distances,
                    snap->parentMap,
                    snap->cycleFound,
                    currentMission->referenceAnswer);
                lastValid = vr.valid && !scoreManager->isOver();
                int playerCost = snap->distances[currentMission->endVertex];
                lastStars = scoreManager->computeStars(
                    vr.valid, vr.optimal, playerCost,
                    currentMission->referenceAnswer->totalCost, scoreManager->getMistakes());
                scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                currentScreen = SCREEN_RESULT;
            }
            return;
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
        if (hitTest(820.0f, 80.0f, 212.0f, 34.0f, pos)) {
            bipartiteDemoMode = 0;
            LevelManager::freeMission(currentMission);
            currentMission = LevelManager::loadMission(4, 2);
            resetLevelState();
            return;
        }
        if (hitTest(1048.0f, 80.0f, 212.0f, 34.0f, pos)) {
            bipartiteDemoMode = 1;
            LevelManager::freeMission(currentMission);
            currentMission = LevelManager::loadMission4_2NonBipartite();
            resetLevelState();
            return;
        }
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
        if (animController->isFinished() && bipartiteDemoMode == 0 &&
            hitTest(630.0f, 662.0f, 170.0f, 42.0f, pos)) {
            const StateSnapshot* snap = animController->currentSnapshot();
            if (snap != nullptr) {
                ValidationResult vr = Validator::validateBipartite(
                    currentMission->graph, snap->colour, snap->cycleFound, currentMission->referenceAnswer);
                lastValid = vr.valid;
                lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                currentScreen = SCREEN_RESULT;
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
        if (animController->isFinished() && hitTest(630.0f, 662.0f, 170.0f, 42.0f, pos)) {
            const StateSnapshot* snap = animController->currentSnapshot();
            if (snap != nullptr) {
                ValidationResult vr = Validator::validateBridgesArticulation(
                    currentMission->graph, snap->isBridge, snap->isArticulation, currentMission->referenceAnswer);
                lastValid = vr.valid;
                lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                currentScreen = SCREEN_RESULT;
            }
            return;
        }
    } else if (currentMission->algorithmType == ALGO_MAXFLOW) {
        if (hitTest(20.0f, 662.0f, 140.0f, 42.0f, pos)) {
            animController->stepForward();
            return;
        }
        if (hitTest(174.0f, 662.0f, 140.0f, 42.0f, pos)) {
            animController->startRun();
            return;
        }
        if (animController->isFinished() && hitTest(630.0f, 662.0f, 170.0f, 42.0f, pos)) {
            const StateSnapshot* snap = animController->currentSnapshot();
            if (snap != nullptr) {
                ValidationResult vr = Validator::validateMaxFlow(
                    currentMission->graph, currentMission->startVertex, currentMission->endVertex,
                    snap->flowMatrix, snap->totalFlow, currentMission->referenceAnswer);
                lastValid = vr.valid;
                lastStars = scoreManager->computeStars(vr.valid, scoreManager->getMistakes());
                scoreManager->setStars(currentAct, currentMissionNum, lastStars);
                currentScreen = SCREEN_RESULT;
            }
            return;
        }
    }

    if (hitTest(20.0f, 80.0f, 780.0f, 480.0f, pos)) {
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
        } else if (currentMission->algorithmType == ALGO_BFS_DFS && hit >= 0 && !animController->isFinished()) {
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
        } else if (currentMission->algorithmType == ALGO_DIJKSTRA && hit >= 0 && !animController->isFinished()) {
            int foundIdx = -1;
            int expectedV = -1;
            int total = animController->getTotalCount();
            for (int i = animController->getCurrentIndex() + 1; i < total; ++i) {
                const StateSnapshot* nextSnap = animController->getSnapshotAt(i);
                if (nextSnap != nullptr && nextSnap->stepType == STEP_SETTLE) {
                    foundIdx = i;
                    expectedV = nextSnap->highlightVertex;
                    break;
                }
            }
            if (foundIdx >= 0) {
                if (hit == expectedV) {
                    questionFeedback = 0;
                    wrongFlashVertex = -1;
                    int stopIdx = foundIdx;
                    for (int i = foundIdx + 1; i < total; ++i) {
                        const StateSnapshot* afterSnap = animController->getSnapshotAt(i);
                        if (afterSnap != nullptr &&
                            (afterSnap->stepType == STEP_SETTLE || afterSnap->stepType == STEP_DONE)) {
                            break;
                        }
                        stopIdx = i;
                    }
                    while (animController->getCurrentIndex() < stopIdx) {
                        animController->stepForward();
                    }
                } else {
                    scoreManager->addMistake();
                    wrongFlashVertex = hit;
                    wrongFlashTimer = 0.6f;
                    questionFeedback = 2;
                    if (scoreManager->isOver()) {
                        heatFailed = true;
                        lastValid = false;
                        lastStars = 0;
                        currentScreen = SCREEN_RESULT;
                    }
                }
            } else {
                animController->stepForward();
            }
        } else if ((currentMission->algorithmType == ALGO_TOPO ||
                    currentMission->algorithmType == ALGO_BIPARTITE) && hit >= 0 && !animController->isFinished()) {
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
    renderer->drawText(lastValid ? "MISSION COMPLETE" : "MISSION FAILED", 435.0f, 70.0f, 44,
                       lastValid ? sf::Color(34, 139, 34) : sf::Color(220, 20, 60));

    const char* starGraphic = "...";
    if (lastStars == 1) {
        starGraphic = "*..";
    } else if (lastStars == 2) {
        starGraphic = "**.";
    } else if (lastStars >= 3) {
        starGraphic = "***";
    }

    char starLine[80];
    if (heatFailed) {
        std::snprintf(starLine, sizeof(starLine), "Heat limit reached!  Stars: 0/3  ...  (Mistakes: %d)",
                      scoreManager->getMistakes());
    } else {
        std::snprintf(starLine, sizeof(starLine), "Stars: %d/3   %s   (Mistakes: %d)",
                      lastStars, starGraphic, scoreManager->getMistakes());
    }
    renderer->drawText(starLine, 380.0f, 145.0f, 26, sf::Color(218, 165, 32));

    renderer->drawPanel(180.0f, 210.0f, 920.0f, 330.0f, "Reference Answer & Explanation");
    if (currentMission != nullptr && currentMission->algorithmType == ALGO_BFS_DFS) {
        renderer->drawText("BFS Order: A, B, C, D, E   |   DFS Order: A, B, D, C, E   |   Components: 2   |   Cycle: Yes",
                           206.0f, 264.0f, 19, sf::Color(235, 240, 248));
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_DIJKSTRA) {
        renderer->drawText("Optimal Path: Vault -> A -> D -> C -> F -> Airfield   |   Total Cost: 14",
                           206.0f, 264.0f, 20, sf::Color(235, 240, 248));
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_BELLMAN_FORD) {
        renderer->drawText("Optimal Path: Vault -> B -> C -> E -> Airfield   |   Total Cost: 9   |   Neg Cycle: None",
                           206.0f, 264.0f, 19, sf::Color(235, 240, 248));
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_KRUSKAL) {
        renderer->drawText("MST Edges: D-E(1), A-C(2), B-D(3), A-B(4), E-G(4), D-F(5)   |   Total Weight: 19",
                           206.0f, 264.0f, 19, sf::Color(235, 240, 248));
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_PRIM) {
        renderer->drawText("MST Edges: Plant-A(3), A-C(2), C-E(3), B-C(4), C-D(4), D-F(2)   |   Total Weight: 18",
                           206.0f, 264.0f, 18, sf::Color(235, 240, 248));
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_TOPO) {
        renderer->drawText("Topological Order: Scout -> Hack -> Disable -> Breach -> Grab -> Escape",
                           206.0f, 264.0f, 19, sf::Color(235, 240, 248));
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_BIPARTITE) {
        renderer->drawText("Bipartite Teams: Group A = {A, C, F}   |   Group B = {B, D, E}   |   No Conflicts",
                           206.0f, 264.0f, 19, sf::Color(235, 240, 248));
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_BRIDGES) {
        renderer->drawText("Bridges: C-D, D-E, F-H   |   Articulation Points: C, D, E, F",
                           206.0f, 264.0f, 19, sf::Color(235, 240, 248));
    } else if (currentMission != nullptr && currentMission->algorithmType == ALGO_MAXFLOW) {
        renderer->drawText("Max Flow: 16   |   Min Cut: A->C(7) + B->D(9) = 16",
                           206.0f, 264.0f, 19, sf::Color(235, 240, 248));
    } else {
        renderer->drawText("Reference Answers:  Q1 = 3 (deg B)   |   Q2 = E (neighbour of F)   |   Q3 = 7 (edges)",
                           206.0f, 264.0f, 20, sf::Color(235, 240, 248));
    }

    if (currentMission != nullptr && currentMission->referenceAnswer != nullptr) {
        drawWrappedText(currentMission->referenceAnswer->explanation, 206.0f, 324.0f, 76, 20, sf::Color(200, 214, 232));
    }

    bool hasNext = lastValid && !(currentAct == 5 && currentMissionNum == 2);
    if (hasNext) {
        renderer->drawButton("Back to Campaign", 210.0f, 590.0f, 250.0f, 54.0f, hitTest(210.0f, 590.0f, 250.0f, 54.0f, mousePos));
        renderer->drawButton("Retry", 515.0f, 590.0f, 250.0f, 54.0f, hitTest(515.0f, 590.0f, 250.0f, 54.0f, mousePos));
        renderer->drawButton("Next Mission", 820.0f, 590.0f, 250.0f, 54.0f, hitTest(820.0f, 590.0f, 250.0f, 54.0f, mousePos));
    } else {
        renderer->drawButton("Back to Campaign", 340.0f, 590.0f, 260.0f, 54.0f, hitTest(340.0f, 590.0f, 260.0f, 54.0f, mousePos));
        renderer->drawButton("Retry", 680.0f, 590.0f, 260.0f, 54.0f, hitTest(680.0f, 590.0f, 260.0f, 54.0f, mousePos));
    }
}

void UIController::handleResultClick(sf::Vector2f pos) {
    bool hasNext = lastValid && !(currentAct == 5 && currentMissionNum == 2);
    if (hasNext) {
        if (hitTest(210.0f, 590.0f, 250.0f, 54.0f, pos)) {
            animController->setSnapshotList(nullptr);
            LevelManager::freeMission(currentMission);
            currentMission = nullptr;
            scoreManager->startNonRouteMission();
            currentScreen = SCREEN_CAMPAIGN;
        } else if (hitTest(515.0f, 590.0f, 250.0f, 54.0f, pos)) {
            resetLevelState();
            currentScreen = SCREEN_LEVEL;
        } else if (hitTest(820.0f, 590.0f, 250.0f, 54.0f, pos)) {
            int nextAct = (currentMissionNum == 1) ? currentAct : (currentAct + 1);
            int nextMis = (currentMissionNum == 1) ? 2 : 1;
            openMission(nextAct, nextMis);
        }
        return;
    }

    if (hitTest(340.0f, 590.0f, 260.0f, 54.0f, pos)) {
        animController->setSnapshotList(nullptr);
        LevelManager::freeMission(currentMission);
        currentMission = nullptr;
        scoreManager->startNonRouteMission();
        currentScreen = SCREEN_CAMPAIGN;
    } else if (hitTest(680.0f, 590.0f, 260.0f, 54.0f, pos)) {
        resetLevelState();
        currentScreen = SCREEN_LEVEL;
    }
}
