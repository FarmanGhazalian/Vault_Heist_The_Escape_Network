#include "LevelManager.h"

static void copyStr(char* dst, int maxLen, const char* src) {
    int i = 0;
    if (src != nullptr) {
        while (src[i] != '\0' && i < maxLen - 1) {
            dst[i] = src[i];
            ++i;
        }
    }
    dst[i] = '\0';
}

static void initReferenceAnswer(ReferenceAnswer* ref) {
    for (int i = 0; i < MAX_V; ++i) {
        ref->degrees[i] = 0;
        ref->pathVertices[i] = -1;
        ref->mstEdges[i] = -1;
        ref->bfsOrder[i] = -1;
        ref->dfsOrder[i] = -1;
        ref->settleOrder[i] = -1;
        ref->refArtic[i] = false;
    }
    for (int e = 0; e < MAX_E; ++e) {
        ref->refBridges[e] = false;
    }
    for (int i = 0; i < 3; ++i) {
        ref->questionAnswers[i] = -1;
    }
    ref->explanation[0] = '\0';
    ref->pathLength = 0;
    ref->totalCost = 0;
    ref->mstEdgeCount = 0;
    ref->flowValue = 0;
    ref->bfsCount = 0;
    ref->dfsCount = 0;
    ref->componentCount = 0;
    ref->cycleExists = false;
    ref->cycleEdgeId = -1;
    ref->settleOrderLength = 0;
}

static void computeDegreesFromGraph(const Graph* g, int* degrees) {
    for (int v = 0; v < g->vertexCount(); ++v) {
        int count = 0;
        AdjNode* curr = g->getNeighbours(v);
        while (curr != nullptr) {
            ++count;
            curr = curr->next;
        }
        degrees[v] = count;
    }
}

static MissionData* buildMission1_1() {
    const int V_COUNT = 6;
    const int E_COUNT = 7;
    const char* V_LABELS[V_COUNT] = {"A", "B", "C", "D", "E", "F"};
    const float V_X[V_COUNT] = {150.0f, 330.0f, 280.0f, 520.0f, 500.0f, 680.0f};
    const float V_Y[V_COUNT] = {180.0f, 140.0f, 360.0f, 170.0f, 380.0f, 340.0f};
    const int E_FROM[E_COUNT] = {0, 0, 1, 1, 2, 3, 4};
    const int E_TO[E_COUNT] = {1, 2, 2, 3, 4, 4, 5};
    const int Q_ANSWERS[3] = {2, 2, 2};

    MissionData* m = new MissionData;
    m->graph = new Graph(false);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], 1, 0);
    }

    copyStr(m->missionTitle, 64, "1.1 Map the City");
    copyStr(m->missionText, 512,
            "Inspect the city district network. Click vertices to check their degree and neighbours, "
            "switch between List/Matrix/Edges in the State Panel, and answer the 3 questions.");
    m->algorithmType = ALGO_REPRESENTATION;
    m->startVertex = 0;
    m->endVertex = 5;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    for (int i = 0; i < 3; ++i) {
        m->referenceAnswer->questionAnswers[i] = Q_ANSWERS[i];
    }
    copyStr(m->referenceAnswer->explanation, 512,
            "Adjacency List stores only existing edges (O(V+E) space), ideal for sparse city networks. "
            "Adjacency Matrix uses O(V^2) space for O(1) edge lookup. "
            "Edge List stores all edges as pairs (O(E) space), useful for Kruskal's MST.");

    return m;
}

static MissionData* buildMission1_2() {
    const int V_COUNT = 8;
    const int E_COUNT = 7;
    const char* V_LABELS[V_COUNT] = {"A", "B", "C", "D", "E", "F", "G", "H"};
    const float V_X[V_COUNT] = {120.0f, 260.0f, 260.0f, 410.0f, 540.0f, 580.0f, 670.0f, 740.0f};
    const float V_Y[V_COUNT] = {220.0f, 130.0f, 320.0f, 220.0f, 220.0f, 410.0f, 330.0f, 450.0f};
    const int E_FROM[E_COUNT] = {0, 0, 1, 2, 3, 5, 6};
    const int E_TO[E_COUNT] = {1, 2, 3, 3, 4, 6, 7};
    const int REF_BFS[5] = {0, 1, 2, 3, 4};
    const int REF_DFS[5] = {0, 1, 3, 2, 4};

    MissionData* m = new MissionData;
    m->graph = new Graph(false);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], 1, 0);
    }

    copyStr(m->missionTitle, 64, "1.2 Scout the Districts");
    copyStr(m->missionText, 512,
            "Switch between BFS and DFS from district A. Click the next vertex to advance, "
            "or use Step/Run. Observe the 2 connected components and the cycle A-B-D-C.");
    m->algorithmType = ALGO_BFS_DFS;
    m->startVertex = 0;
    m->endVertex = 4;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    m->referenceAnswer->bfsCount = 5;
    m->referenceAnswer->dfsCount = 5;
    for (int i = 0; i < 5; ++i) {
        m->referenceAnswer->bfsOrder[i] = REF_BFS[i];
        m->referenceAnswer->dfsOrder[i] = REF_DFS[i];
    }
    m->referenceAnswer->componentCount = 2;
    m->referenceAnswer->cycleExists = true;
    m->referenceAnswer->cycleEdgeId = 1;
    copyStr(m->referenceAnswer->explanation, 512,
            "BFS (O(V+E)) explores in layers using a queue: A, B, C, D, E. "
            "DFS (O(V+E)) explores deeply using a stack: A, B, D, C, E, and detects the back-edge C-A (cycle). "
            "Running traversal from unvisited vertices finds 2 connected components: {A..E} and {F..H}.");

    return m;
}

static MissionData* buildMission2_1() {
    const int V_COUNT = 8;
    const int E_COUNT = 11;
    const char* V_LABELS[V_COUNT] = {"Vault", "A", "B", "C", "D", "E", "F", "Airfield"};
    const float V_X[V_COUNT] = {90.0f, 230.0f, 230.0f, 410.0f, 410.0f, 410.0f, 590.0f, 725.0f};
    const float V_Y[V_COUNT] = {300.0f, 155.0f, 445.0f, 140.0f, 300.0f, 460.0f, 215.0f, 340.0f};
    const int E_FROM[E_COUNT] = {0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 6};
    const int E_TO[E_COUNT] = {1, 2, 3, 4, 4, 5, 6, 3, 6, 7, 7};
    const int E_WEIGHT[E_COUNT] = {2, 5, 8, 4, 1, 4, 2, 3, 7, 6, 3};
    const int REF_PATH[6] = {0, 1, 4, 3, 6, 7};
    const int REF_SETTLE[8] = {0, 1, 2, 4, 3, 5, 6, 7};

    MissionData* m = new MissionData;
    m->graph = new Graph(true);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], E_WEIGHT[i], 0);
    }

    copyStr(m->missionTitle, 64, "2.1 Fastest Escape");
    copyStr(m->missionText, 512,
            "Find the fastest escape from the Vault to the Airfield. Click the unsettled vertex "
            "with the smallest tentative distance, then confirm the shortest path.");
    m->algorithmType = ALGO_DIJKSTRA;
    m->startVertex = 0;
    m->endVertex = 7;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    m->referenceAnswer->pathLength = 6;
    for (int i = 0; i < 6; ++i) {
        m->referenceAnswer->pathVertices[i] = REF_PATH[i];
    }
    m->referenceAnswer->totalCost = 14;
    m->referenceAnswer->settleOrderLength = 8;
    for (int i = 0; i < 8; ++i) {
        m->referenceAnswer->settleOrder[i] = REF_SETTLE[i];
    }
    copyStr(m->referenceAnswer->explanation, 512,
            "Dijkstra (O((V+E) log V) with a binary min-heap) settles vertices in increasing order of shortest "
            "distance: Vault(0), A(2), B(5), D(6), C(9), E(9), F(11), Airfield(14). "
            "The optimal route Vault -> A -> D -> C -> F -> Airfield costs 14, beating the 3-hop route (15).");

    return m;
}

static MissionData* buildMission2_2() {
    const int V_COUNT = 7;
    const int E_COUNT = 9;
    const char* V_LABELS[V_COUNT] = {"Vault", "A", "B", "C", "D", "E", "Airfield"};
    const float V_X[V_COUNT] = {90.0f, 240.0f, 240.0f, 430.0f, 430.0f, 580.0f, 725.0f};
    const float V_Y[V_COUNT] = {300.0f, 160.0f, 440.0f, 160.0f, 440.0f, 300.0f, 300.0f};
    const int E_FROM[E_COUNT] = {0, 0, 1, 1, 2, 2, 3, 4, 5};
    const int E_TO[E_COUNT] = {1, 2, 3, 4, 3, 4, 5, 5, 6};
    const int E_WEIGHT[E_COUNT] = {6, 7, 5, -4, -3, 9, 2, 7, 3};
    const int REF_PATH[5] = {0, 2, 3, 5, 6};

    MissionData* m = new MissionData;
    m->graph = new Graph(true);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], E_WEIGHT[i], 0);
    }

    copyStr(m->missionTitle, 64, "2.2 Toll Trap");
    copyStr(m->missionText, 512,
            "Step through Bellman-Ford (V-1 passes) to handle negative toll-rebate edges "
            "and check for any reachable negative cycle from the Vault.");
    m->algorithmType = ALGO_BELLMAN_FORD;
    m->startVertex = 0;
    m->endVertex = 6;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    m->referenceAnswer->pathLength = 5;
    for (int i = 0; i < 5; ++i) {
        m->referenceAnswer->pathVertices[i] = REF_PATH[i];
    }
    m->referenceAnswer->totalCost = 9;
    m->referenceAnswer->cycleExists = false;
    copyStr(m->referenceAnswer->explanation, 512,
            "Bellman-Ford (O(VE)) relaxes all edges V-1 times, safely handling negative weights (-4, -3) "
            "without altering edge weights. Pass V checks for reachable negative cycles (none here). "
            "Optimal path: Vault -> B -> C -> E -> Airfield with total cost 9.");

    return m;
}

static MissionData* buildMission3_1() {
    const int V_COUNT = 7;
    const int E_COUNT = 10;
    const char* V_LABELS[V_COUNT] = {"A", "B", "C", "D", "E", "F", "G"};
    const float V_X[V_COUNT] = {110.0f, 260.0f, 260.0f, 430.0f, 430.0f, 610.0f, 690.0f};
    const float V_Y[V_COUNT] = {200.0f, 120.0f, 380.0f, 230.0f, 440.0f, 150.0f, 370.0f};
    const int E_FROM[E_COUNT] = {0, 0, 1, 1, 1, 2, 3, 3, 4, 5};
    const int E_TO[E_COUNT] = {1, 2, 2, 3, 5, 3, 4, 5, 6, 6};
    const int E_WEIGHT[E_COUNT] = {4, 2, 5, 3, 7, 6, 1, 5, 4, 6};
    const int REF_MST[6] = {6, 1, 3, 0, 8, 7};

    MissionData* m = new MissionData;
    m->graph = new Graph(false);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], E_WEIGHT[i], 0);
    }

    copyStr(m->missionTitle, 64, "3.1 Build the Tunnel");
    copyStr(m->missionText, 512,
            "Build a minimum-cost tunnel network connecting all 7 districts. "
            "Click safe edges in nondecreasing weight order (Kruskal + Union-Find), or use Step / Run.");
    m->algorithmType = ALGO_KRUSKAL;
    m->startVertex = 0;
    m->endVertex = 6;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    m->referenceAnswer->mstEdgeCount = 6;
    for (int i = 0; i < 6; ++i) {
        m->referenceAnswer->mstEdges[i] = REF_MST[i];
    }
    m->referenceAnswer->totalCost = 19;
    copyStr(m->referenceAnswer->explanation, 512,
            "Kruskal's algorithm (O(E log E)) sorts edges by weight and uses Union-Find with path compression "
            "to accept edges connecting different components while skipping cycles (like B-C w=5). "
            "The 6 MST edges connect all 7 districts with minimum total weight 19.");

    return m;
}

static MissionData* buildMission3_2() {
    const int V_COUNT = 7;
    const int E_COUNT = 11;
    const char* V_LABELS[V_COUNT] = {"Plant", "A", "B", "C", "D", "E", "F"};
    const float V_X[V_COUNT] = {100.0f, 250.0f, 250.0f, 430.0f, 560.0f, 560.0f, 710.0f};
    const float V_Y[V_COUNT] = {300.0f, 140.0f, 440.0f, 290.0f, 140.0f, 440.0f, 290.0f};
    const int E_FROM[E_COUNT] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 5};
    const int E_TO[E_COUNT] = {1, 2, 3, 3, 4, 3, 5, 4, 5, 6, 6};
    const int E_WEIGHT[E_COUNT] = {3, 5, 7, 2, 6, 4, 8, 4, 3, 2, 5};
    const int REF_MST[6] = {0, 3, 8, 5, 7, 9};

    MissionData* m = new MissionData;
    m->graph = new Graph(false);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], E_WEIGHT[i], 0);
    }

    copyStr(m->missionTitle, 64, "3.2 Power the District");
    copyStr(m->missionText, 512,
            "Grow a Minimum Spanning Tree from the Plant using Prim's algorithm. "
            "Click the cheapest blue crossing edge to expand the power grid, or use Step / Run.");
    m->algorithmType = ALGO_PRIM;
    m->startVertex = 0;
    m->endVertex = 6;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    m->referenceAnswer->mstEdgeCount = 6;
    for (int i = 0; i < 6; ++i) {
        m->referenceAnswer->mstEdges[i] = REF_MST[i];
    }
    m->referenceAnswer->totalCost = 18;
    copyStr(m->referenceAnswer->explanation, 512,
            "Prim's algorithm (O(E log V) with a binary min-heap) grows a single tree from Plant by "
            "repeatedly selecting the cheapest crossing edge to an unvisited vertex: "
            "Plant-A(3), A-C(2), C-E(3), B-C(4), C-D(4), D-F(2) = total weight 18.");

    return m;
}

static MissionData* buildMission4_1() {
    const int V_COUNT = 6;
    const int E_COUNT = 7;
    const char* V_LABELS[V_COUNT] = {"Scout", "Hack", "Disable", "Breach", "Grab", "Escape"};
    const float V_X[V_COUNT] = {90.0f, 220.0f, 350.0f, 480.0f, 600.0f, 725.0f};
    const float V_Y[V_COUNT] = {290.0f, 170.0f, 390.0f, 170.0f, 390.0f, 280.0f};
    const int E_FROM[E_COUNT] = {0, 0, 1, 1, 2, 3, 4};
    const int E_TO[E_COUNT] = {1, 2, 2, 3, 3, 4, 5};

    MissionData* m = new MissionData;
    m->graph = new Graph(true);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], 1, 0);
    }

    copyStr(m->missionTitle, 64, "4.1 Schedule the Heist");
    copyStr(m->missionText, 512,
            "Produce a valid topological ordering of the heist tasks (DAG) using Kahn's algorithm. "
            "Click the next zero in-degree task, or use Step / Run.");
    m->algorithmType = ALGO_TOPO;
    m->startVertex = 0;
    m->endVertex = 5;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    m->referenceAnswer->pathLength = 6;
    for (int i = 0; i < 6; ++i) {
        m->referenceAnswer->pathVertices[i] = i;
    }
    m->referenceAnswer->cycleExists = false;
    copyStr(m->referenceAnswer->explanation, 512,
            "Kahn's algorithm (O(V+E)) repeatedly outputs a vertex with in-degree 0 and decrements "
            "the in-degrees of its outgoing neighbours. Unique order: Scout -> Hack -> Disable -> Breach -> Grab -> Escape.");

    return m;
}

static MissionData* buildMission4_2() {
    const int V_COUNT = 6;
    const int E_COUNT = 6;
    const char* V_LABELS[V_COUNT] = {"A", "B", "C", "D", "E", "F"};
    const float V_X[V_COUNT] = {150.0f, 350.0f, 350.0f, 150.0f, 540.0f, 690.0f};
    const float V_Y[V_COUNT] = {170.0f, 170.0f, 380.0f, 380.0f, 380.0f, 260.0f};
    const int E_FROM[E_COUNT] = {0, 1, 2, 3, 2, 4};
    const int E_TO[E_COUNT] = {1, 2, 3, 0, 4, 5};
    const int REF_COLOUR[6] = {0, 1, 0, 1, 1, 0};

    MissionData* m = new MissionData;
    m->graph = new Graph(false);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], 1, 0);
    }

    copyStr(m->missionTitle, 64, "4.2 Crew Assignment");
    copyStr(m->missionText, 512,
            "Two-colour the crew network using Bipartite BFS so no two connected agents share a team. "
            "Use 'Odd-Cycle Demo' to inspect a non-bipartite conflict.");
    m->algorithmType = ALGO_BIPARTITE;
    m->startVertex = 0;
    m->endVertex = 5;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    for (int i = 0; i < 6; ++i) {
        m->referenceAnswer->pathVertices[i] = REF_COLOUR[i];
    }
    m->referenceAnswer->pathLength = 6;
    m->referenceAnswer->cycleExists = false;
    copyStr(m->referenceAnswer->explanation, 512,
            "Bipartite BFS (O(V+E)) alternates colours (Group A / Group B) across edges. "
            "Group A: {A, C, F}, Group B: {B, D, E}. Any odd cycle creates a same-colour conflict edge.");

    return m;
}

MissionData* LevelManager::loadMission4_2NonBipartite() {
    const int V_COUNT = 5;
    const int E_COUNT = 5;
    const char* V_LABELS[V_COUNT] = {"A", "B", "C", "D", "E"};
    const float V_X[V_COUNT] = {180.0f, 340.0f, 260.0f, 500.0f, 660.0f};
    const float V_Y[V_COUNT] = {180.0f, 180.0f, 370.0f, 260.0f, 260.0f};
    const int E_FROM[E_COUNT] = {0, 1, 2, 1, 3};
    const int E_TO[E_COUNT] = {1, 2, 0, 3, 4};

    MissionData* m = new MissionData;
    m->graph = new Graph(false);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], 1, 0);
    }

    copyStr(m->missionTitle, 64, "4.2 Crew Assignment (Odd Cycle)");
    copyStr(m->missionText, 512,
            "Non-bipartite demo: triangle A-B-C forms an odd cycle. Step or Run Bipartite BFS to see the conflict edge.");
    m->algorithmType = ALGO_BIPARTITE;
    m->startVertex = 0;
    m->endVertex = 4;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    m->referenceAnswer->cycleExists = true;
    m->referenceAnswer->cycleEdgeId = 2;
    copyStr(m->referenceAnswer->explanation, 512,
            "An odd cycle (A-B-C) cannot be 2-coloured: BFS detects a same-colour conflict edge.");
    return m;
}

static MissionData* buildMission5_1() {
    const int V_COUNT = 8;
    const int E_COUNT = 9;
    const char* V_LABELS[V_COUNT] = {"A", "B", "C", "D", "E", "F", "G", "H"};
    const float V_X[V_COUNT] = {100.0f, 100.0f, 250.0f, 400.0f, 540.0f, 660.0f, 660.0f, 755.0f};
    const float V_Y[V_COUNT] = {180.0f, 380.0f, 280.0f, 280.0f, 280.0f, 170.0f, 390.0f, 170.0f};
    const int E_FROM[E_COUNT] = {0, 1, 2, 2, 3, 4, 5, 6, 5};
    const int E_TO[E_COUNT] = {1, 2, 0, 3, 4, 5, 6, 4, 7};

    MissionData* m = new MissionData;
    m->graph = new Graph(false);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], 1, 0);
    }

    copyStr(m->missionTitle, 64, "5.1 Find the Weak Point");
    copyStr(m->missionText, 512,
            "Identify all bridges and articulation points using Tarjan's DFS (disc and low values). "
            "Use Step or Run, then click Confirm Weak Points.");
    m->algorithmType = ALGO_BRIDGES;
    m->startVertex = 0;
    m->endVertex = 7;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    m->referenceAnswer->refBridges[3] = true;
    m->referenceAnswer->refBridges[4] = true;
    m->referenceAnswer->refBridges[8] = true;
    m->referenceAnswer->refArtic[2] = true;
    m->referenceAnswer->refArtic[3] = true;
    m->referenceAnswer->refArtic[4] = true;
    m->referenceAnswer->refArtic[5] = true;
    copyStr(m->referenceAnswer->explanation, 512,
            "Tarjan's DFS (O(V+E)) tracks discovery time disc[u] and lowest reachable ancestor low[u]. "
            "Edge (u,v) is a bridge if low[v] > disc[u]: C-D, D-E, F-H. "
            "Articulation points (cut vertices) are C, D, E, F.");

    return m;
}

static MissionData* buildMission5_2() {
    const int V_COUNT = 6;
    const int E_COUNT = 8;
    const char* V_LABELS[V_COUNT] = {"Vault", "A", "B", "C", "D", "Airfield"};
    const float V_X[V_COUNT] = {90.0f, 280.0f, 280.0f, 500.0f, 500.0f, 720.0f};
    const float V_Y[V_COUNT] = {300.0f, 160.0f, 440.0f, 160.0f, 440.0f, 300.0f};
    const int E_FROM[E_COUNT] = {0, 0, 1, 1, 2, 3, 3, 4};
    const int E_TO[E_COUNT] = {1, 2, 2, 3, 4, 4, 5, 5};
    const int E_CAP[E_COUNT] = {10, 8, 2, 7, 9, 3, 6, 10};

    MissionData* m = new MissionData;
    m->graph = new Graph(true);
    for (int i = 0; i < V_COUNT; ++i) {
        m->graph->addVertex(V_LABELS[i], V_X[i], V_Y[i]);
    }
    for (int i = 0; i < E_COUNT; ++i) {
        m->graph->addEdge(E_FROM[i], E_TO[i], 1, E_CAP[i]);
    }

    copyStr(m->missionTitle, 64, "5.2 Escape Capacity");
    copyStr(m->missionText, 512,
            "Compute maximum escape flow from Vault to Airfield using Edmonds-Karp (BFS augmenting paths). "
            "Observe flow/capacity and min-cut equality, then click Confirm Flow.");
    m->algorithmType = ALGO_MAXFLOW;
    m->startVertex = 0;
    m->endVertex = 5;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    m->referenceAnswer->flowValue = 16;
    m->referenceAnswer->totalCost = 16;
    copyStr(m->referenceAnswer->explanation, 512,
            "Edmonds-Karp (O(VE^2)) finds shortest augmenting paths via BFS over residual capacities "
            "(including reverse edges). Max-flow = 16 equals the min-cut capacity across edges A->C(7) + B->D(9) = 16.");

    return m;
}

static MissionData* buildPlaceholderMission(int act, int mission) {
    MissionData* m = new MissionData;
    m->graph = new Graph(false);
    m->graph->addVertex("A", 200.0f, 260.0f);
    m->graph->addVertex("B", 410.0f, 180.0f);
    m->graph->addVertex("C", 600.0f, 320.0f);
    m->graph->addEdge(0, 1, 1, 0);
    m->graph->addEdge(1, 2, 1, 0);

    m->missionTitle[0] = static_cast<char>('0' + act);
    m->missionTitle[1] = '.';
    m->missionTitle[2] = static_cast<char>('0' + mission);
    m->missionTitle[3] = ' ';
    m->missionTitle[4] = '\0';
    copyStr(m->missionTitle + 4, 60, "Coming Soon");

    copyStr(m->missionText, 512, "TODO: implemented in a later slice.");
    m->algorithmType = ALGO_REPRESENTATION;
    m->startVertex = 0;
    m->endVertex = 2;

    m->referenceAnswer = new ReferenceAnswer;
    initReferenceAnswer(m->referenceAnswer);
    computeDegreesFromGraph(m->graph, m->referenceAnswer->degrees);
    copyStr(m->referenceAnswer->explanation, 512, "TODO: implemented in a later slice.");
    return m;
}

MissionData* LevelManager::loadMission(int act, int mission) {
    if (act < 1 || act > 5 || mission < 1 || mission > 2) {
        return nullptr;
    }
    if (act == 1 && mission == 1) {
        return buildMission1_1();
    }
    if (act == 1 && mission == 2) {
        return buildMission1_2();
    }
    if (act == 2 && mission == 1) {
        return buildMission2_1();
    }
    if (act == 2 && mission == 2) {
        return buildMission2_2();
    }
    if (act == 3 && mission == 1) {
        return buildMission3_1();
    }
    if (act == 3 && mission == 2) {
        return buildMission3_2();
    }
    if (act == 4 && mission == 1) {
        return buildMission4_1();
    }
    if (act == 4 && mission == 2) {
        return buildMission4_2();
    }
    if (act == 5 && mission == 1) {
        return buildMission5_1();
    }
    if (act == 5 && mission == 2) {
        return buildMission5_2();
    }
    return buildPlaceholderMission(act, mission);
}

void LevelManager::freeMission(MissionData* m) {
    if (m == nullptr) {
        return;
    }
    delete m->graph;
    delete m->referenceAnswer;
    delete m;
}

const char* LevelManager::getQuestionText(int index) {
    const char* questions[3] = {
        "1. What is the degree of vertex B?",
        "2. Which vertex is a neighbour of F?",
        "3. How many edges are in this graph?"
    };
    if (index < 0 || index >= 3) {
        return "";
    }
    return questions[index];
}

int LevelManager::getQuestionOptionCount(int index) {
    if (index < 0 || index >= 3) {
        return 0;
    }
    return 4;
}

const char* LevelManager::getOptionText(int questionIndex, int optionIndex) {
    const char* options[3][4] = {
        {"1", "2", "3", "4"},
        {"A", "C", "E", "D"},
        {"5", "6", "7", "8"}
    };
    if (questionIndex < 0 || questionIndex >= 3 || optionIndex < 0 || optionIndex >= 4) {
        return "";
    }
    return options[questionIndex][optionIndex];
}
