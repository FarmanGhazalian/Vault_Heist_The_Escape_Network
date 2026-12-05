#include <iostream>
#include "domain/Graph.h"
#include "domain/GraphAlgorithms.h"
#include "domain/StateSnapshot.h"
#include "application/LevelManager.h"
#include "application/ScoreManager.h"
#include "application/Validator.h"

static int g_totalChecks = 0;
static int g_passedChecks = 0;
static int g_failedChecks = 0;

static bool checkImpl(bool cond, const char* desc) {
    ++g_totalChecks;
    if (cond) {
        ++g_passedChecks;
        std::cout << "[PASS] " << desc << "\n";
        return true;
    }
    ++g_failedChecks;
    std::cout << "[FAIL] " << desc << "\n";
    return false;
}

#define CHECK(cond, desc) checkImpl((cond), (desc))

static void allFreeList(StateSnapshotList* list) {
    if (list != nullptr) {
        delete[] list->snapshots;
        delete list;
    }
}

static void graphPrintAdjacencyList(const Graph* g) {
    for (int v = 0; v < g->vertexCount(); ++v) {
        const Vertex* vert = g->getVertex(v);
        std::cout << vert->id << " (" << vert->label << "):";
        AdjNode* curr = g->getNeighbours(v);
        if (curr == nullptr) {
            std::cout << " [none]";
        }
        while (curr != nullptr) {
            std::cout << " -> " << curr->to
                      << " (w=" << curr->weight
                      << ", cap=" << curr->capacity
                      << ", eid=" << curr->edgeId << ")";
            curr = curr->next;
        }
        std::cout << "\n";
    }
}

static int primSumEdgeWeights(const Graph* g, const int* edges, int count) {
    int total = 0;
    for (int i = 0; i < count; ++i) {
        total += g->getEdge(edges[i])->weight;
    }
    return total;
}

static void testGraph() {
    std::cout << "\n=== Group 1: testGraph (Slice 1) ===\n";

    Graph* directedGraph = new Graph(true);
    int v0 = directedGraph->addVertex("Vault", 100.0f, 100.0f);
    int v1 = directedGraph->addVertex("Docks", 250.0f, 100.0f);
    int v2 = directedGraph->addVertex("Metro", 250.0f, 250.0f);
    int v3 = directedGraph->addVertex("Plaza", 400.0f, 150.0f);
    int v4 = directedGraph->addVertex("Airfield", 550.0f, 200.0f);

    CHECK(directedGraph->vertexCount() == 5, "Directed graph vertex count is 5");

    directedGraph->addEdge(v0, v1, 4, 10);
    directedGraph->addEdge(v0, v2, 2, 8);
    directedGraph->addEdge(v1, v3, 5, 6);
    directedGraph->addEdge(v2, v1, 1, 4);
    directedGraph->addEdge(v2, v4, 7, 5);
    directedGraph->addEdge(v3, v4, 3, 9);

    CHECK(directedGraph->edgeCount() == 6, "Directed graph edge count is 6");
    CHECK(directedGraph->directed() == true, "Directed graph flag is true");

    graphPrintAdjacencyList(directedGraph);
    delete directedGraph;

    Graph* undirectedGraph = new Graph(false);
    int u0 = undirectedGraph->addVertex("A", 0.0f, 0.0f);
    int u1 = undirectedGraph->addVertex("B", 1.0f, 0.0f);
    int u2 = undirectedGraph->addVertex("C", 2.0f, 0.0f);

    undirectedGraph->addEdge(u0, u1, 3, 0);
    undirectedGraph->addEdge(u1, u2, 5, 0);

    CHECK(undirectedGraph->vertexCount() == 3, "Undirected graph vertex count is 3");
    CHECK(undirectedGraph->edgeCount() == 2, "Undirected graph edge count is 2");
    CHECK(undirectedGraph->directed() == false, "Undirected graph flag is false");

    AdjNode* n1 = undirectedGraph->getNeighbours(u1);
    CHECK(n1 != nullptr && n1->to == u0, "Undirected B neighbour 1 is A");
    CHECK(n1->next != nullptr && n1->next->to == u2, "Undirected B neighbour 2 is C");
    CHECK(n1->next->next == nullptr, "Undirected B has exactly 2 neighbours");

    graphPrintAdjacencyList(undirectedGraph);
    delete undirectedGraph;

    StateSnapshotList* list = new StateSnapshotList;
    list->capacity = 2;
    list->count = 0;
    list->snapshots = new StateSnapshot[list->capacity];

    StateSnapshot& s0 = list->snapshots[list->count++];
    s0.stepType = STEP_INIT;
    s0.visitedCount = 1;
    s0.visitedVertices[0] = 0;
    s0.highlightVertex = 0;
    s0.highlightEdge = -1;
    s0.queueSize = 1;
    s0.queueContents[0] = 0;
    s0.hasError = false;
    s0.errorMessage[0] = '\0';
    for (int i = 0; i < MAX_V; ++i) {
        s0.distances[i] = (i == 0) ? 0 : INF_DIST;
        s0.parentMap[i] = -1;
    }

    CHECK(list->count == 1, "Snapshot list count is 1");
    CHECK(list->snapshots[0].stepType == STEP_INIT, "Snapshot 0 stepType is STEP_INIT");
    CHECK(list->snapshots[0].distances[0] == 0, "Snapshot 0 distance[0] is 0");
    CHECK(list->snapshots[0].distances[1] == INF_DIST, "Snapshot 0 distance[1] is INF_DIST");

    delete[] list->snapshots;
    delete list;
}

static void testBfsDfs() {
    std::cout << "\n=== Group 2: testBfsDfs (Slice 4) ===\n";

    Graph* g = new Graph(false);
    for (int i = 0; i < 5; ++i) {
        char lbl[2] = {static_cast<char>('A' + i), '\0'};
        g->addVertex(lbl, 0.0f, 0.0f);
    }
    g->addEdge(0, 1, 1, 0);
    g->addEdge(0, 2, 1, 0);
    g->addEdge(1, 3, 1, 0);
    g->addEdge(2, 3, 1, 0);
    g->addEdge(3, 4, 1, 0);

    StateSnapshotList* bfsList = GraphAlgorithms::runBFS(g, 0);
    CHECK(bfsList != nullptr && bfsList->count > 0, "BFS returns non-empty snapshot list");
    const StateSnapshot& bfsFinal = bfsList->snapshots[bfsList->count - 1];
    CHECK(bfsFinal.stepType == STEP_DONE, "BFS final stepType is STEP_DONE");
    CHECK(!bfsFinal.hasError, "BFS final hasError is false");
    CHECK(bfsFinal.visitedCount == 5, "BFS visitedCount is 5");
    int expectedBfs[5] = {0, 1, 2, 3, 4};
    for (int i = 0; i < 5; ++i) {
        CHECK(bfsFinal.visitedVertices[i] == expectedBfs[i], "BFS visit order element matches");
    }
    CHECK(bfsFinal.distances[0] == 0, "BFS dist[0] == 0");
    CHECK(bfsFinal.distances[1] == 1, "BFS dist[1] == 1");
    CHECK(bfsFinal.distances[2] == 1, "BFS dist[2] == 1");
    CHECK(bfsFinal.distances[3] == 2, "BFS dist[3] == 2");
    CHECK(bfsFinal.distances[4] == 3, "BFS dist[4] == 3");
    CHECK(bfsFinal.parentMap[0] == -1, "BFS parent[0] == -1");
    CHECK(bfsFinal.parentMap[1] == 0, "BFS parent[1] == 0");
    CHECK(bfsFinal.parentMap[2] == 0, "BFS parent[2] == 0");
    CHECK(bfsFinal.parentMap[3] == 1, "BFS parent[3] == 1");
    CHECK(bfsFinal.parentMap[4] == 3, "BFS parent[4] == 3");

    ReferenceAnswer dummyRef;
    dummyRef.componentCount = 1;
    ValidationResult vrBfs = Validator::validateTraversal(
        g, bfsFinal.visitedVertices, bfsFinal.visitedCount, bfsFinal.parentMap, 0, &dummyRef);
    CHECK(vrBfs.valid, "Validator accepts BFS traversal");
    allFreeList(bfsList);

    StateSnapshotList* dfsList = GraphAlgorithms::runDFS(g, 0);
    CHECK(dfsList != nullptr && dfsList->count > 0, "DFS returns non-empty snapshot list");
    const StateSnapshot& dfsFinal = dfsList->snapshots[dfsList->count - 1];
    CHECK(dfsFinal.stepType == STEP_DONE, "DFS final stepType is STEP_DONE");
    CHECK(dfsFinal.visitedCount == 5, "DFS visitedCount is 5");
    int expectedDfs[5] = {0, 1, 3, 2, 4};
    for (int i = 0; i < 5; ++i) {
        CHECK(dfsFinal.visitedVertices[i] == expectedDfs[i], "DFS visit order element matches");
    }
    CHECK(dfsFinal.cycleFound == true, "DFS detects undirected cycle");
    CHECK(dfsFinal.cycleEdge == 1, "DFS cycleEdge is 1");
    ValidationResult vrDfs = Validator::validateTraversal(
        g, dfsFinal.visitedVertices, dfsFinal.visitedCount, dfsFinal.parentMap, 0, &dummyRef);
    CHECK(vrDfs.valid, "Validator accepts DFS traversal");
    allFreeList(dfsList);
    delete g;

    Graph* tree = new Graph(false);
    tree->addVertex("A");
    tree->addVertex("B");
    tree->addVertex("C");
    tree->addEdge(0, 1, 1, 0);
    tree->addEdge(1, 2, 1, 0);
    StateSnapshotList* treeDfs = GraphAlgorithms::runDFS(tree, 0);
    CHECK(treeDfs->snapshots[treeDfs->count - 1].cycleFound == false, "Tree DFS cycleFound is false");
    int compTree[MAX_V];
    CHECK(GraphAlgorithms::countComponents(tree, compTree) == 1, "Tree has 1 component");
    allFreeList(treeDfs);
    delete tree;

    Graph* single = new Graph(false);
    single->addVertex("S");
    StateSnapshotList* singleBfs = GraphAlgorithms::runBFS(single, 0);
    CHECK(singleBfs->snapshots[singleBfs->count - 1].visitedCount == 1, "Single-vertex BFS visitedCount is 1");
    CHECK(singleBfs->snapshots[singleBfs->count - 1].visitedVertices[0] == 0, "Single-vertex BFS visits vertex 0");
    allFreeList(singleBfs);
    delete single;

    MissionData* m12 = LevelManager::loadMission(1, 2);
    CHECK(m12 != nullptr, "Mission 1.2 loads");
    int comp12[MAX_V];
    int cCount = GraphAlgorithms::countComponents(m12->graph, comp12);
    CHECK(cCount == m12->referenceAnswer->componentCount, "Mission 1.2 componentCount matches");

    StateSnapshotList* m12Bfs = GraphAlgorithms::runBFS(m12->graph, m12->startVertex);
    const StateSnapshot& m12BfsFinal = m12Bfs->snapshots[m12Bfs->count - 1];
    CHECK(m12BfsFinal.visitedCount == m12->referenceAnswer->bfsCount, "Mission 1.2 BFS count matches");
    for (int i = 0; i < m12BfsFinal.visitedCount; ++i) {
        CHECK(m12BfsFinal.visitedVertices[i] == m12->referenceAnswer->bfsOrder[i], "Mission 1.2 BFS order matches");
    }
    CHECK(Validator::validateTraversal(
        m12->graph, m12BfsFinal.visitedVertices, m12BfsFinal.visitedCount,
        m12BfsFinal.parentMap, m12->startVertex, m12->referenceAnswer).valid,
        "Mission 1.2 BFS validated");
    allFreeList(m12Bfs);

    StateSnapshotList* m12Dfs = GraphAlgorithms::runDFS(m12->graph, m12->startVertex);
    const StateSnapshot& m12DfsFinal = m12Dfs->snapshots[m12Dfs->count - 1];
    CHECK(m12DfsFinal.visitedCount == m12->referenceAnswer->dfsCount, "Mission 1.2 DFS count matches");
    for (int i = 0; i < m12DfsFinal.visitedCount; ++i) {
        CHECK(m12DfsFinal.visitedVertices[i] == m12->referenceAnswer->dfsOrder[i], "Mission 1.2 DFS order matches");
    }
    CHECK(m12DfsFinal.cycleFound == m12->referenceAnswer->cycleExists, "Mission 1.2 DFS cycleFound matches");
    CHECK(m12DfsFinal.cycleEdge == m12->referenceAnswer->cycleEdgeId, "Mission 1.2 DFS cycleEdge matches");
    allFreeList(m12Dfs);
    LevelManager::freeMission(m12);

    StateSnapshotList* errList = GraphAlgorithms::runBFS(nullptr, 0);
    CHECK(errList->count == 1 && errList->snapshots[0].hasError, "Null graph BFS returns error snapshot");
    allFreeList(errList);
}

static void testDijkstra() {
    std::cout << "\n=== Group 3: testDijkstra (Slice 5) ===\n";

    {
        Graph* g = new Graph(true);
        g->addVertex("S");
        g->addVertex("A");
        g->addVertex("B");
        g->addVertex("T");
        g->addEdge(0, 3, 10, 0);
        g->addEdge(0, 1, 2, 0);
        g->addEdge(1, 2, 3, 0);
        g->addEdge(2, 3, 2, 0);

        StateSnapshotList* list = GraphAlgorithms::runDijkstra(g, 0);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        bool ok = !fin.hasError && fin.stepType == STEP_DONE &&
                  fin.distances[0] == 0 && fin.distances[1] == 2 &&
                  fin.distances[2] == 5 && fin.distances[3] == 7 &&
                  fin.parentMap[0] == -1 && fin.parentMap[1] == 0 &&
                  fin.parentMap[2] == 1 && fin.parentMap[3] == 2 &&
                  fin.visitedCount == 4 &&
                  fin.visitedVertices[0] == 0 && fin.visitedVertices[1] == 1 &&
                  fin.visitedVertices[2] == 2 && fin.visitedVertices[3] == 3;
        int path[MAX_V];
        int plen = GraphAlgorithms::reconstructPath(fin.parentMap, 0, 3, path);
        ok = ok && plen == 4 && path[0] == 0 && path[1] == 1 && path[2] == 2 && path[3] == 3;
        CHECK(ok, "Dijkstra Test 1: Multiple candidate paths");
        allFreeList(list);
        delete g;
    }

    {
        Graph* g = new Graph(true);
        g->addVertex("S");
        g->addVertex("A");
        g->addVertex("U");
        g->addEdge(0, 1, 4, 0);

        StateSnapshotList* list = GraphAlgorithms::runDijkstra(g, 0);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        int path[MAX_V];
        int plen = GraphAlgorithms::reconstructPath(fin.parentMap, 0, 2, path);
        bool ok = fin.distances[2] == INF_DIST && fin.parentMap[2] == -1 && plen == 0;
        CHECK(ok, "Dijkstra Test 2: Unreachable vertex");
        allFreeList(list);
        delete g;
    }

    {
        Graph* g = new Graph(true);
        g->addVertex("S");
        g->addVertex("A");
        g->addVertex("B");
        g->addEdge(0, 1, 0, 0);
        g->addEdge(1, 2, 5, 0);

        StateSnapshotList* list = GraphAlgorithms::runDijkstra(g, 0);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        bool ok = !fin.hasError && fin.distances[0] == 0 && fin.distances[1] == 0 && fin.distances[2] == 5;
        CHECK(ok, "Dijkstra Test 3: Zero-weight edge");
        allFreeList(list);
        delete g;
    }

    {
        Graph* g = new Graph(true);
        g->addVertex("S");
        g->addVertex("A");
        g->addEdge(0, 1, -3, 0);

        StateSnapshotList* list = GraphAlgorithms::runDijkstra(g, 0);
        bool ok = list != nullptr && list->count == 1 &&
                  list->snapshots[0].stepType == STEP_ERROR &&
                  list->snapshots[0].hasError;
        CHECK(ok, "Dijkstra Test 4: Negative edge rejected");
        allFreeList(list);
        delete g;
    }

    {
        StateSnapshotList* nullList = GraphAlgorithms::runDijkstra(nullptr, 0);
        bool ok = nullList != nullptr && nullList->count == 1 && nullList->snapshots[0].hasError;
        allFreeList(nullList);

        Graph* single = new Graph(true);
        single->addVertex("S");
        StateSnapshotList* badSrc = GraphAlgorithms::runDijkstra(single, 5);
        ok = ok && badSrc != nullptr && badSrc->count == 1 && badSrc->snapshots[0].hasError;
        allFreeList(badSrc);

        StateSnapshotList* singleOk = GraphAlgorithms::runDijkstra(single, 0);
        const StateSnapshot& fin = singleOk->snapshots[singleOk->count - 1];
        ok = ok && !fin.hasError && fin.distances[0] == 0 && fin.visitedCount == 1;
        allFreeList(singleOk);
        delete single;
        CHECK(ok, "Dijkstra Test 5: Null/invalid source and single-vertex");
    }

    {
        Graph* g = new Graph(true);
        g->addVertex("A");
        g->addVertex("B");
        g->addEdge(0, 1, 3, 0);

        StateSnapshotList* list = GraphAlgorithms::runDijkstra(g, 1);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        bool ok = fin.distances[1] == 0 && fin.distances[0] == INF_DIST;
        CHECK(ok, "Dijkstra Test 6: Directed edge direction respected");
        allFreeList(list);
        delete g;
    }

    {
        MissionData* m = LevelManager::loadMission(2, 1);
        bool ok = (m != nullptr);
        StateSnapshotList* list = GraphAlgorithms::runDijkstra(m->graph, m->startVertex);
        const StateSnapshot& fin = list->snapshots[list->count - 1];

        ok = ok && !fin.hasError && fin.distances[m->endVertex] == m->referenceAnswer->totalCost;
        ok = ok && fin.visitedCount == m->referenceAnswer->settleOrderLength;
        for (int i = 0; i < fin.visitedCount; ++i) {
            ok = ok && (fin.visitedVertices[i] == m->referenceAnswer->settleOrder[i]);
        }

        int path[MAX_V];
        int plen = GraphAlgorithms::reconstructPath(fin.parentMap, m->startVertex, m->endVertex, path);
        ok = ok && plen == m->referenceAnswer->pathLength;
        for (int i = 0; i < plen; ++i) {
            ok = ok && (path[i] == m->referenceAnswer->pathVertices[i]);
        }

        ValidationResult vrGood = Validator::validateShortestPath(
            path, plen, fin.distances[m->endVertex], m->graph, m->startVertex, m->endVertex, m->referenceAnswer);
        ok = ok && vrGood.valid && vrGood.optimal && vrGood.costRatio == 1.0f;

        int badEdgePath[3] = {0, 5, 7};
        ValidationResult vrBadEdge = Validator::validateShortestPath(
            badEdgePath, 3, 10, m->graph, m->startVertex, m->endVertex, m->referenceAnswer);
        ok = ok && !vrBadEdge.valid;

        int longerPath[4] = {0, 2, 5, 7};
        ValidationResult vrLonger = Validator::validateShortestPath(
            longerPath, 4, 15, m->graph, m->startVertex, m->endVertex, m->referenceAnswer);
        ok = ok && vrLonger.valid && !vrLonger.optimal && vrLonger.costRatio > 1.0f;

        ValidationResult vrBadDist = Validator::validateShortestPath(
            path, plen, 99, m->graph, m->startVertex, m->endVertex, m->referenceAnswer);
        ok = ok && !vrBadDist.valid;

        CHECK(ok, "Dijkstra Test 7: Mission 2.1 reference and Validator");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        ScoreManager sm;
        sm.startRouteMission(10);
        bool ok = (sm.getHeatCapacity() == 17);
        sm.startRouteMission(11);
        ok = ok && (sm.getHeatCapacity() == 19);
        sm.startRouteMission(1);
        ok = ok && (sm.getHeatCapacity() == 4);

        sm.startRouteMission(10);
        sm.addHeat(17);
        ok = ok && !sm.isOver();
        sm.addHeat(1);
        ok = ok && sm.isOver();
        ok = ok && (sm.computeStars(true, true, 10, 10, 0) == 0);

        sm.startRouteMission(10);
        sm.addHeat(10);
        ok = ok && (sm.computeStars(true, true, 10, 10, 0) == 3);
        ok = ok && (sm.computeStars(true, false, 12, 10, 1) == 2);
        ok = ok && (sm.computeStars(true, false, 15, 10, 0) == 1);
        ok = ok && (sm.computeStars(false, false, 10, 10, 0) == 0);

        CHECK(ok, "Dijkstra Test 8: ScoreManager heat capacity and stars");
    }
}

static void testBellmanFord() {
    std::cout << "\n=== Group 4: testBellmanFord (Slice 6) ===\n";

    {
        Graph* g = new Graph(true);
        g->addVertex("S");
        g->addVertex("A");
        g->addVertex("B");
        g->addVertex("T");
        g->addEdge(0, 1, 5, 0);
        g->addEdge(0, 2, 2, 0);
        g->addEdge(1, 3, -4, 0);
        g->addEdge(2, 3, 3, 0);

        StateSnapshotList* list = GraphAlgorithms::runBellmanFord(g, 0);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        bool ok = !fin.hasError && !fin.cycleFound &&
                  fin.distances[0] == 0 && fin.distances[1] == 5 &&
                  fin.distances[2] == 2 && fin.distances[3] == 1 &&
                  fin.parentMap[3] == 1;
        CHECK(ok, "Bellman-Ford Test 1: Negative edge without negative cycle");
        allFreeList(list);
        delete g;
    }

    {
        Graph* g = new Graph(true);
        g->addVertex("S");
        g->addVertex("A");
        g->addVertex("B");
        g->addEdge(0, 1, 2, 0);
        g->addEdge(1, 2, 3, 0);
        g->addEdge(2, 1, -6, 0);

        StateSnapshotList* list = GraphAlgorithms::runBellmanFord(g, 0);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        bool ok = fin.hasError && fin.cycleFound && fin.cycleEdge >= 0;
        CHECK(ok, "Bellman-Ford Test 2: Source-reachable negative cycle detected");
        allFreeList(list);
        delete g;
    }

    {
        Graph* g = new Graph(true);
        g->addVertex("S");
        g->addVertex("A");
        g->addVertex("X");
        g->addVertex("Y");
        g->addEdge(0, 1, 4, 0);
        g->addEdge(2, 3, 1, 0);
        g->addEdge(3, 2, -5, 0);

        StateSnapshotList* list = GraphAlgorithms::runBellmanFord(g, 0);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        bool ok = !fin.hasError && !fin.cycleFound &&
                  fin.distances[0] == 0 && fin.distances[1] == 4 &&
                  fin.distances[2] == INF_DIST && fin.distances[3] == INF_DIST;
        CHECK(ok, "Bellman-Ford Test 3: Unreachable negative cycle not reported");
        allFreeList(list);
        delete g;
    }

    {
        MissionData* m = LevelManager::loadMission(2, 2);
        bool ok = (m != nullptr);
        StateSnapshotList* list = GraphAlgorithms::runBellmanFord(m->graph, m->startVertex);
        const StateSnapshot& fin = list->snapshots[list->count - 1];

        ok = ok && !fin.hasError && !fin.cycleFound;
        ok = ok && fin.distances[0] == 0 && fin.distances[1] == 6 &&
             fin.distances[2] == 7 && fin.distances[3] == 4 &&
             fin.distances[4] == 2 && fin.distances[5] == 6 &&
             fin.distances[6] == m->referenceAnswer->totalCost;

        int path[MAX_V];
        int plen = GraphAlgorithms::reconstructPath(fin.parentMap, m->startVertex, m->endVertex, path);
        ok = ok && plen == m->referenceAnswer->pathLength;
        for (int i = 0; i < plen; ++i) {
            ok = ok && (path[i] == m->referenceAnswer->pathVertices[i]);
        }

        ValidationResult vr = Validator::validateBellmanFord(
            m->graph, m->startVertex, m->endVertex,
            fin.distances, fin.parentMap, fin.cycleFound, m->referenceAnswer);
        ok = ok && vr.valid && vr.optimal;

        ValidationResult vrBadCycle = Validator::validateBellmanFord(
            m->graph, m->startVertex, m->endVertex,
            fin.distances, fin.parentMap, true, m->referenceAnswer);
        ok = ok && !vrBadCycle.valid;

        CHECK(ok, "Bellman-Ford Test 4: Mission 2.2 reference and Validator");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        StateSnapshotList* err = GraphAlgorithms::runBellmanFord(nullptr, 0);
        bool ok = err != nullptr && err->count == 1 && err->snapshots[0].hasError;
        allFreeList(err);
        CHECK(ok, "Bellman-Ford Test 5: Null graph error snapshot");
    }
}

static void testKruskal() {
    std::cout << "\n=== Group 5: testKruskal (Slice 7) ===\n";

    {
        Graph* g = new Graph(false);
        g->addVertex("A");
        g->addVertex("B");
        g->addVertex("C");
        g->addVertex("D");
        g->addEdge(0, 1, 2, 0);
        g->addEdge(1, 2, 2, 0);
        g->addEdge(2, 3, 2, 0);
        g->addEdge(0, 3, 5, 0);
        g->addEdge(0, 2, 4, 0);

        StateSnapshotList* list = GraphAlgorithms::runKruskal(g);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        int totalW = 0;
        for (int i = 0; i < fin.mstEdgeCount; ++i) {
            totalW += g->getEdge(fin.mstEdges[i])->weight;
        }
        ReferenceAnswer ref;
        ref.totalCost = 6;
        ValidationResult vr = Validator::validateMST(g, fin.mstEdges, fin.mstEdgeCount, &ref);
        bool ok = !fin.hasError && fin.mstEdgeCount == 3 && totalW == 6 && vr.valid && vr.optimal;
        CHECK(ok, "Kruskal Test 1: Equal-weight edges MST (V-1, connected, acyclic)");
        allFreeList(list);
        delete g;
    }

    {
        Graph* g = new Graph(false);
        g->addVertex("A");
        g->addVertex("B");
        g->addVertex("C");
        g->addVertex("D");
        g->addEdge(0, 1, 3, 0);
        g->addEdge(2, 3, 5, 0);

        StateSnapshotList* list = GraphAlgorithms::runKruskal(g);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ReferenceAnswer ref;
        ref.totalCost = 8;
        ValidationResult vr = Validator::validateMST(g, fin.mstEdges, fin.mstEdgeCount, &ref);
        bool ok = fin.hasError && fin.mstEdgeCount == 2 && !vr.valid;
        CHECK(ok, "Kruskal Test 2: Disconnected graph produces forest with error");
        allFreeList(list);
        delete g;
    }

    {
        StateSnapshotList* errNull = GraphAlgorithms::runKruskal(nullptr);
        bool ok = errNull != nullptr && errNull->count == 1 && errNull->snapshots[0].hasError;
        allFreeList(errNull);

        Graph* dirG = new Graph(true);
        dirG->addVertex("A");
        dirG->addVertex("B");
        dirG->addEdge(0, 1, 2, 0);
        StateSnapshotList* errDir = GraphAlgorithms::runKruskal(dirG);
        ok = ok && errDir != nullptr && errDir->count == 1 && errDir->snapshots[0].hasError;
        allFreeList(errDir);
        delete dirG;
        CHECK(ok, "Kruskal Test 3: Null and directed graphs rejected");
    }

    {
        MissionData* m = LevelManager::loadMission(3, 1);
        bool ok = (m != nullptr);
        StateSnapshotList* list = GraphAlgorithms::runKruskal(m->graph);
        const StateSnapshot& fin = list->snapshots[list->count - 1];

        ok = ok && !fin.hasError && fin.mstEdgeCount == m->referenceAnswer->mstEdgeCount;
        int totalW = 0;
        for (int i = 0; i < fin.mstEdgeCount; ++i) {
            ok = ok && (fin.mstEdges[i] == m->referenceAnswer->mstEdges[i]);
            totalW += m->graph->getEdge(fin.mstEdges[i])->weight;
        }
        ok = ok && (totalW == m->referenceAnswer->totalCost);

        ValidationResult vrGood = Validator::validateMST(
            m->graph, fin.mstEdges, fin.mstEdgeCount, m->referenceAnswer);
        ok = ok && vrGood.valid && vrGood.optimal;

        int badCycleEdges[6] = {0, 1, 2, 3, 6, 8};
        ValidationResult vrCycle = Validator::validateMST(m->graph, badCycleEdges, 6, m->referenceAnswer);
        ok = ok && !vrCycle.valid;

        int badCountEdges[5] = {6, 1, 3, 0, 8};
        ValidationResult vrCount = Validator::validateMST(m->graph, badCountEdges, 5, m->referenceAnswer);
        ok = ok && !vrCount.valid;

        CHECK(ok, "Kruskal Test 4: Mission 3.1 reference and Validator");
        allFreeList(list);
        LevelManager::freeMission(m);
    }
}

static void testPrim() {
    std::cout << "\n=== Group 6: testPrim (Slice 8) ===\n";

    {
        Graph* g = new Graph(false);
        g->addVertex("A");
        g->addVertex("B");
        g->addVertex("C");
        g->addVertex("D");
        g->addEdge(0, 1, 1, 0);
        g->addEdge(0, 2, 4, 0);
        g->addEdge(1, 2, 2, 0);
        g->addEdge(1, 3, 5, 0);
        g->addEdge(2, 3, 3, 0);

        StateSnapshotList* primList = GraphAlgorithms::runPrim(g, 0);
        StateSnapshotList* kruskalList = GraphAlgorithms::runKruskal(g);
        const StateSnapshot& pFin = primList->snapshots[primList->count - 1];
        const StateSnapshot& kFin = kruskalList->snapshots[kruskalList->count - 1];

        int pW = primSumEdgeWeights(g, pFin.mstEdges, pFin.mstEdgeCount);
        int kW = primSumEdgeWeights(g, kFin.mstEdges, kFin.mstEdgeCount);
        ReferenceAnswer ref;
        ref.totalCost = 6;
        ValidationResult vr = Validator::validateMST(g, pFin.mstEdges, pFin.mstEdgeCount, &ref);
        bool ok = !pFin.hasError && pFin.mstEdgeCount == 3 && pW == 6 && pW == kW && vr.valid && vr.optimal;
        CHECK(ok, "Prim Test 1: Prim MST matches Kruskal on small graph");
        allFreeList(primList);
        allFreeList(kruskalList);
        delete g;
    }

    {
        MissionData* m = LevelManager::loadMission(3, 2);
        bool ok = (m != nullptr);
        StateSnapshotList* primList = GraphAlgorithms::runPrim(m->graph, m->startVertex);
        StateSnapshotList* kruskalList = GraphAlgorithms::runKruskal(m->graph);
        const StateSnapshot& pFin = primList->snapshots[primList->count - 1];
        const StateSnapshot& kFin = kruskalList->snapshots[kruskalList->count - 1];

        int pW = primSumEdgeWeights(m->graph, pFin.mstEdges, pFin.mstEdgeCount);
        int kW = primSumEdgeWeights(m->graph, kFin.mstEdges, kFin.mstEdgeCount);

        ok = ok && !pFin.hasError && pFin.mstEdgeCount == m->referenceAnswer->mstEdgeCount;
        for (int i = 0; i < pFin.mstEdgeCount; ++i) {
            ok = ok && (pFin.mstEdges[i] == m->referenceAnswer->mstEdges[i]);
        }
        ok = ok && (pW == m->referenceAnswer->totalCost) && (pW == kW);

        ValidationResult vr = Validator::validateMST(
            m->graph, pFin.mstEdges, pFin.mstEdgeCount, m->referenceAnswer);
        ok = ok && vr.valid && vr.optimal;
        CHECK(ok, "Prim Test 2: Mission 3.2 Prim vs Kruskal cross-verification");
        allFreeList(primList);
        allFreeList(kruskalList);
        LevelManager::freeMission(m);
    }

    {
        Graph* g = new Graph(false);
        g->addVertex("A");
        g->addVertex("B");
        g->addVertex("C");
        g->addEdge(0, 1, 2, 0);

        StateSnapshotList* list = GraphAlgorithms::runPrim(g, 0);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        bool ok = fin.hasError && fin.mstEdgeCount == 1;
        CHECK(ok, "Prim Test 3: Disconnected graph sets error flag");
        allFreeList(list);
        delete g;
    }

    {
        StateSnapshotList* errNull = GraphAlgorithms::runPrim(nullptr, 0);
        bool ok = errNull != nullptr && errNull->count == 1 && errNull->snapshots[0].hasError;
        allFreeList(errNull);

        Graph* dirG = new Graph(true);
        dirG->addVertex("A");
        dirG->addVertex("B");
        dirG->addEdge(0, 1, 2, 0);
        StateSnapshotList* errDir = GraphAlgorithms::runPrim(dirG, 0);
        ok = ok && errDir != nullptr && errDir->count == 1 && errDir->snapshots[0].hasError;
        allFreeList(errDir);

        StateSnapshotList* errStart = GraphAlgorithms::runPrim(dirG, 9);
        ok = ok && errStart != nullptr && errStart->count == 1 && errStart->snapshots[0].hasError;
        allFreeList(errStart);
        delete dirG;
        CHECK(ok, "Prim Test 4: Null, invalid start, directed graph rejected");
    }
}

static void testTopoBipartite() {
    std::cout << "\n=== Group 7: testTopoBipartite (Slice 9) ===\n";

    {
        Graph* g = new Graph(true);
        g->addVertex("0");
        g->addVertex("1");
        g->addVertex("2");
        g->addVertex("3");
        g->addEdge(0, 1, 1, 0);
        g->addEdge(0, 2, 1, 0);
        g->addEdge(1, 3, 1, 0);
        g->addEdge(2, 3, 1, 0);

        StateSnapshotList* list = GraphAlgorithms::runKahnTopologicalSort(g);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ReferenceAnswer ref;
        ref.cycleExists = false;
        ValidationResult vr = Validator::validateTopological(g, fin.visitedVertices, fin.visitedCount, fin.cycleFound, &ref);
        bool ok = !fin.hasError && !fin.cycleFound && fin.visitedCount == 4 && vr.valid;

        int badOrder[4] = {3, 1, 2, 0};
        ValidationResult vrBad = Validator::validateTopological(g, badOrder, 4, false, &ref);
        ok = ok && !vrBad.valid;
        CHECK(ok, "Topo/Bipartite Test 1: DAG topological sort and validator");
        allFreeList(list);
        delete g;
    }

    {
        Graph* g = new Graph(true);
        g->addVertex("0");
        g->addVertex("1");
        g->addVertex("2");
        g->addEdge(0, 1, 1, 0);
        g->addEdge(1, 2, 1, 0);
        g->addEdge(2, 0, 1, 0);

        StateSnapshotList* list = GraphAlgorithms::runKahnTopologicalSort(g);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ReferenceAnswer ref;
        ref.cycleExists = true;
        ValidationResult vr = Validator::validateTopological(g, fin.visitedVertices, fin.visitedCount, fin.cycleFound, &ref);
        bool ok = fin.hasError && fin.cycleFound && fin.visitedCount < 3 && vr.valid;
        CHECK(ok, "Topo/Bipartite Test 2: Directed cycle detected by Kahn's algorithm");
        allFreeList(list);
        delete g;
    }

    {
        MissionData* m = LevelManager::loadMission(4, 1);
        bool ok = (m != nullptr);
        StateSnapshotList* list = GraphAlgorithms::runKahnTopologicalSort(m->graph);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ok = ok && !fin.hasError && !fin.cycleFound && fin.visitedCount == m->referenceAnswer->pathLength;
        for (int i = 0; i < fin.visitedCount; ++i) {
            ok = ok && (fin.visitedVertices[i] == m->referenceAnswer->pathVertices[i]);
        }
        ValidationResult vr = Validator::validateTopological(
            m->graph, fin.visitedVertices, fin.visitedCount, fin.cycleFound, m->referenceAnswer);
        ok = ok && vr.valid;
        CHECK(ok, "Topo/Bipartite Test 3: Mission 4.1 unique topological order and Validator");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        Graph* g = new Graph(false);
        for (int i = 0; i < 6; ++i) {
            char lbl[2] = {static_cast<char>('A' + i), '\0'};
            g->addVertex(lbl);
        }
        g->addEdge(0, 1, 1, 0);
        g->addEdge(1, 2, 1, 0);
        g->addEdge(2, 3, 1, 0);
        g->addEdge(3, 0, 1, 0);
        g->addEdge(4, 5, 1, 0);

        StateSnapshotList* list = GraphAlgorithms::runBipartiteBFS(g);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ReferenceAnswer ref;
        ref.cycleExists = false;
        ValidationResult vr = Validator::validateBipartite(g, fin.colour, fin.cycleFound, &ref);
        bool ok = !fin.hasError && !fin.cycleFound && vr.valid;

        int badCol[6] = {0, 0, 1, 0, 0, 1};
        ValidationResult vrBad = Validator::validateBipartite(g, badCol, false, &ref);
        ok = ok && !vrBad.valid;
        CHECK(ok, "Topo/Bipartite Test 4: Disconnected even-cycle bipartite check");
        allFreeList(list);
        delete g;
    }

    {
        MissionData* mGood = LevelManager::loadMission(4, 2);
        StateSnapshotList* listGood = GraphAlgorithms::runBipartiteBFS(mGood->graph);
        const StateSnapshot& finGood = listGood->snapshots[listGood->count - 1];
        ValidationResult vrGood = Validator::validateBipartite(
            mGood->graph, finGood.colour, finGood.cycleFound, mGood->referenceAnswer);
        bool ok = !finGood.hasError && !finGood.cycleFound && vrGood.valid;
        allFreeList(listGood);
        LevelManager::freeMission(mGood);

        MissionData* mOdd = LevelManager::loadMission4_2NonBipartite();
        StateSnapshotList* listOdd = GraphAlgorithms::runBipartiteBFS(mOdd->graph);
        const StateSnapshot& finOdd = listOdd->snapshots[listOdd->count - 1];
        ValidationResult vrOdd = Validator::validateBipartite(
            mOdd->graph, finOdd.colour, finOdd.cycleFound, mOdd->referenceAnswer);
        ok = ok && finOdd.hasError && finOdd.cycleFound && finOdd.cycleEdge >= 0 && vrOdd.valid;
        allFreeList(listOdd);
        LevelManager::freeMission(mOdd);

        CHECK(ok, "Topo/Bipartite Test 5: Mission 4.2 bipartite and odd-cycle conflict cases");
    }
}

static void testBridges() {
    std::cout << "\n=== Group 8: testBridges (Slice 10) ===\n";

    {
        Graph* g = new Graph(false);
        g->addVertex("0");
        g->addVertex("1");
        g->addVertex("2");
        g->addVertex("3");
        g->addEdge(0, 1, 1, 0);
        g->addEdge(1, 2, 1, 0);
        g->addEdge(2, 3, 1, 0);

        StateSnapshotList* list = GraphAlgorithms::runBridgesArticulation(g);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ReferenceAnswer ref;
        ValidationResult vr = Validator::validateBridgesArticulation(g, fin.isBridge, fin.isArticulation, &ref);
        bool ok = !fin.hasError && fin.isBridge[0] && fin.isBridge[1] && fin.isBridge[2] &&
                  !fin.isArticulation[0] && fin.isArticulation[1] && fin.isArticulation[2] && !fin.isArticulation[3] &&
                  vr.valid;
        CHECK(ok, "Bridges Test 1: Path graph bridges and articulation points");
        allFreeList(list);
        delete g;
    }

    {
        Graph* g = new Graph(false);
        for (int i = 0; i < 4; ++i) {
            char lbl[2] = {static_cast<char>('A' + i), '\0'};
            g->addVertex(lbl);
        }
        g->addEdge(0, 1, 1, 0);
        g->addEdge(1, 2, 1, 0);
        g->addEdge(2, 3, 1, 0);
        g->addEdge(3, 0, 1, 0);

        StateSnapshotList* list = GraphAlgorithms::runBridgesArticulation(g);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ReferenceAnswer ref;
        ValidationResult vr = Validator::validateBridgesArticulation(g, fin.isBridge, fin.isArticulation, &ref);
        bool ok = !fin.hasError && vr.valid;
        for (int e = 0; e < 4; ++e) ok = ok && !fin.isBridge[e];
        for (int v = 0; v < 4; ++v) ok = ok && !fin.isArticulation[v];
        CHECK(ok, "Bridges Test 2: Simple cycle has 0 bridges and 0 articulation points");
        allFreeList(list);
        delete g;
    }

    {
        Graph* g = new Graph(false);
        for (int i = 0; i < 4; ++i) {
            char lbl[2] = {static_cast<char>('A' + i), '\0'};
            g->addVertex(lbl);
        }
        for (int i = 0; i < 4; ++i) {
            for (int j = i + 1; j < 4; ++j) {
                g->addEdge(i, j, 1, 0);
            }
        }

        StateSnapshotList* list = GraphAlgorithms::runBridgesArticulation(g);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ReferenceAnswer ref;
        ValidationResult vr = Validator::validateBridgesArticulation(g, fin.isBridge, fin.isArticulation, &ref);
        bool ok = !fin.hasError && vr.valid;
        for (int e = 0; e < 6; ++e) ok = ok && !fin.isBridge[e];
        for (int v = 0; v < 4; ++v) ok = ok && !fin.isArticulation[v];
        CHECK(ok, "Bridges Test 3: K4 has no cut vertex and no bridges");
        allFreeList(list);
        delete g;
    }

    {
        MissionData* m = LevelManager::loadMission(5, 1);
        bool ok = (m != nullptr);
        StateSnapshotList* list = GraphAlgorithms::runBridgesArticulation(m->graph);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        for (int e = 0; e < m->graph->edgeCount(); ++e) {
            ok = ok && (fin.isBridge[e] == m->referenceAnswer->refBridges[e]);
        }
        for (int v = 0; v < m->graph->vertexCount(); ++v) {
            ok = ok && (fin.isArticulation[v] == m->referenceAnswer->refArtic[v]);
        }

        ValidationResult vrGood = Validator::validateBridgesArticulation(
            m->graph, fin.isBridge, fin.isArticulation, m->referenceAnswer);
        ok = ok && vrGood.valid;

        bool badBridge[MAX_E];
        for (int e = 0; e < MAX_E; ++e) badBridge[e] = fin.isBridge[e];
        badBridge[0] = true;
        ValidationResult vrBadB = Validator::validateBridgesArticulation(
            m->graph, badBridge, fin.isArticulation, m->referenceAnswer);
        ok = ok && !vrBadB.valid;

        bool badArtic[MAX_V];
        for (int v = 0; v < MAX_V; ++v) badArtic[v] = fin.isArticulation[v];
        badArtic[2] = false;
        ValidationResult vrBadA = Validator::validateBridgesArticulation(
            m->graph, fin.isBridge, badArtic, m->referenceAnswer);
        ok = ok && !vrBadA.valid;

        CHECK(ok, "Bridges Test 4: Mission 5.1 reference and BFS component-removal Validator");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        StateSnapshotList* errNull = GraphAlgorithms::runBridgesArticulation(nullptr);
        bool ok = errNull != nullptr && errNull->count == 1 && errNull->snapshots[0].hasError;
        allFreeList(errNull);
        CHECK(ok, "Bridges Test 5: Null graph error snapshot");
    }
}

static void testMaxFlow() {
    std::cout << "\n=== Group 9: testMaxFlow (Slice 11) ===\n";

    {
        Graph* g = new Graph(true);
        g->addVertex("S");
        g->addVertex("A");
        g->addVertex("B");
        g->addVertex("T");
        g->addEdge(0, 1, 1, 1);
        g->addEdge(0, 2, 1, 1);
        g->addEdge(1, 2, 1, 1);
        g->addEdge(1, 3, 1, 1);
        g->addEdge(2, 3, 1, 1);

        StateSnapshotList* list = GraphAlgorithms::runEdmondsKarp(g, 0, 3);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ReferenceAnswer ref;
        ref.flowValue = 2;
        ValidationResult vr = Validator::validateMaxFlow(g, 0, 3, fin.flowMatrix, fin.totalFlow, &ref);
        bool ok = !fin.hasError && fin.totalFlow == 2 && vr.valid;
        CHECK(ok, "MaxFlow Test 1: Residual reverse-edge augmenting path");
        allFreeList(list);
        delete g;
    }

    {
        MissionData* m = LevelManager::loadMission(5, 2);
        bool ok = (m != nullptr);
        StateSnapshotList* list = GraphAlgorithms::runEdmondsKarp(m->graph, m->startVertex, m->endVertex);
        const StateSnapshot& fin = list->snapshots[list->count - 1];

        ok = ok && !fin.hasError && fin.totalFlow == m->referenceAnswer->flowValue;
        ValidationResult vrGood = Validator::validateMaxFlow(
            m->graph, m->startVertex, m->endVertex, fin.flowMatrix, fin.totalFlow, m->referenceAnswer);
        ok = ok && vrGood.valid && vrGood.optimal;

        int badOverCap[MAX_V][MAX_V];
        for (int i = 0; i < MAX_V; ++i) {
            for (int j = 0; j < MAX_V; ++j) {
                badOverCap[i][j] = fin.flowMatrix[i][j];
            }
        }
        badOverCap[0][1] = 99;
        ValidationResult vrOver = Validator::validateMaxFlow(
            m->graph, m->startVertex, m->endVertex, badOverCap, fin.totalFlow, m->referenceAnswer);
        ok = ok && !vrOver.valid;

        int badCons[MAX_V][MAX_V];
        for (int i = 0; i < MAX_V; ++i) {
            for (int j = 0; j < MAX_V; ++j) {
                badCons[i][j] = fin.flowMatrix[i][j];
            }
        }
        badCons[1][3] -= 1;
        ValidationResult vrCons = Validator::validateMaxFlow(
            m->graph, m->startVertex, m->endVertex, badCons, fin.totalFlow, m->referenceAnswer);
        ok = ok && !vrCons.valid;

        CHECK(ok, "MaxFlow Test 2: Mission 5.2 max-flow == min-cut and Validator checks");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        Graph* g = new Graph(true);
        g->addVertex("S");
        g->addVertex("A");
        g->addVertex("T");
        g->addEdge(0, 1, 1, 5);

        StateSnapshotList* list = GraphAlgorithms::runEdmondsKarp(g, 0, 2);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ReferenceAnswer ref;
        ref.flowValue = 0;
        ValidationResult vr = Validator::validateMaxFlow(g, 0, 2, fin.flowMatrix, fin.totalFlow, &ref);
        bool ok = !fin.hasError && fin.totalFlow == 0 && vr.valid;
        CHECK(ok, "MaxFlow Test 3: Unreachable sink yields 0 max-flow");
        allFreeList(list);
        delete g;
    }

    {
        StateSnapshotList* errNull = GraphAlgorithms::runEdmondsKarp(nullptr, 0, 1);
        bool ok = errNull != nullptr && errNull->count == 1 && errNull->snapshots[0].hasError;
        allFreeList(errNull);

        Graph* undir = new Graph(false);
        undir->addVertex("S");
        undir->addVertex("T");
        undir->addEdge(0, 1, 1, 5);
        StateSnapshotList* errUndir = GraphAlgorithms::runEdmondsKarp(undir, 0, 1);
        ok = ok && errUndir != nullptr && errUndir->count == 1 && errUndir->snapshots[0].hasError;
        allFreeList(errUndir);
        delete undir;

        CHECK(ok, "MaxFlow Test 4: Null and undirected graphs rejected");
    }
}

static void testCampaign() {
    std::cout << "\n=== Group 10: testCampaign (Slice 12) ===\n";

    ScoreManager sm;

    CHECK(sm.isUnlocked(1, 1) && !sm.isUnlocked(1, 2) && sm.getTotalStars() == 0,
          "Initial campaign state: only 1.1 unlocked");

    {
        MissionData* m = LevelManager::loadMission(1, 1);
        int ans[3] = {2, 2, 2};
        ValidationResult vr = Validator::validateRepresentation(ans, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, 0);
        sm.setStars(1, 1, stars);
        CHECK(vr.valid && stars == 3 && sm.isUnlocked(1, 2), "Mission 1.1 -> unlocks 1.2");
        LevelManager::freeMission(m);
    }

    {
        MissionData* m = LevelManager::loadMission(1, 2);
        StateSnapshotList* list = GraphAlgorithms::runBFS(m->graph, m->startVertex);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ValidationResult vr = Validator::validateTraversal(
            m->graph, fin.visitedVertices, fin.visitedCount, fin.parentMap, m->startVertex, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, 0);
        sm.setStars(1, 2, stars);
        CHECK(vr.valid && stars == 3 && sm.isUnlocked(2, 1), "Mission 1.2 -> unlocks 2.1");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        MissionData* m = LevelManager::loadMission(2, 1);
        sm.startRouteMission(m->referenceAnswer->totalCost);
        StateSnapshotList* list = GraphAlgorithms::runDijkstra(m->graph, m->startVertex);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        int path[MAX_V];
        int plen = GraphAlgorithms::reconstructPath(fin.parentMap, m->startVertex, m->endVertex, path);
        int dist = fin.distances[m->endVertex];
        sm.addHeat(dist);
        ValidationResult vr = Validator::validateShortestPath(
            path, plen, dist, m->graph, m->startVertex, m->endVertex, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, vr.optimal, dist, m->referenceAnswer->totalCost, 0);
        sm.setStars(2, 1, stars);
        CHECK(vr.valid && vr.optimal && stars == 3 && sm.isUnlocked(2, 2), "Mission 2.1 -> unlocks 2.2");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        MissionData* m = LevelManager::loadMission(2, 2);
        sm.startRouteMission(m->referenceAnswer->totalCost);
        StateSnapshotList* list = GraphAlgorithms::runBellmanFord(m->graph, m->startVertex);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ValidationResult vr = Validator::validateBellmanFord(
            m->graph, m->startVertex, m->endVertex, fin.distances, fin.parentMap, fin.cycleFound, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, vr.optimal, fin.distances[m->endVertex], m->referenceAnswer->totalCost, 0);
        sm.setStars(2, 2, stars);
        CHECK(vr.valid && vr.optimal && stars == 3 && sm.isUnlocked(3, 1), "Mission 2.2 -> unlocks 3.1");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        MissionData* m = LevelManager::loadMission(3, 1);
        sm.startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runKruskal(m->graph);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ValidationResult vr = Validator::validateMST(m->graph, fin.mstEdges, fin.mstEdgeCount, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, 0);
        sm.setStars(3, 1, stars);
        CHECK(vr.valid && vr.optimal && stars == 3 && sm.isUnlocked(3, 2), "Mission 3.1 -> unlocks 3.2");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        MissionData* m = LevelManager::loadMission(3, 2);
        sm.startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runPrim(m->graph, m->startVertex);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ValidationResult vr = Validator::validateMST(m->graph, fin.mstEdges, fin.mstEdgeCount, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, 0);
        sm.setStars(3, 2, stars);
        CHECK(vr.valid && vr.optimal && stars == 3 && sm.isUnlocked(4, 1), "Mission 3.2 -> unlocks 4.1");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        MissionData* m = LevelManager::loadMission(4, 1);
        sm.startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runKahnTopologicalSort(m->graph);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ValidationResult vr = Validator::validateTopological(
            m->graph, fin.visitedVertices, fin.visitedCount, fin.cycleFound, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, 0);
        sm.setStars(4, 1, stars);
        CHECK(vr.valid && stars == 3 && sm.isUnlocked(4, 2), "Mission 4.1 -> unlocks 4.2");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        MissionData* m = LevelManager::loadMission(4, 2);
        sm.startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runBipartiteBFS(m->graph);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ValidationResult vr = Validator::validateBipartite(m->graph, fin.colour, fin.cycleFound, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, 0);
        sm.setStars(4, 2, stars);
        CHECK(vr.valid && stars == 3 && sm.isUnlocked(5, 1), "Mission 4.2 -> unlocks 5.1");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        MissionData* m = LevelManager::loadMission(5, 1);
        sm.startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runBridgesArticulation(m->graph);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ValidationResult vr = Validator::validateBridgesArticulation(
            m->graph, fin.isBridge, fin.isArticulation, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, 0);
        sm.setStars(5, 1, stars);
        CHECK(vr.valid && stars == 3 && sm.isUnlocked(5, 2), "Mission 5.1 -> unlocks 5.2");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    {
        MissionData* m = LevelManager::loadMission(5, 2);
        sm.startNonRouteMission();
        StateSnapshotList* list = GraphAlgorithms::runEdmondsKarp(m->graph, m->startVertex, m->endVertex);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        ValidationResult vr = Validator::validateMaxFlow(
            m->graph, m->startVertex, m->endVertex, fin.flowMatrix, fin.totalFlow, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, 0);
        sm.setStars(5, 2, stars);
        CHECK(vr.valid && vr.optimal && stars == 3, "Mission 5.2 validated");
        allFreeList(list);
        LevelManager::freeMission(m);
    }

    CHECK(sm.getTotalStars() == 30 && sm.getCompletedCount() == 10,
          "Full campaign cleared: 30/30 stars, 10/10 missions");
}

static int checkResetCounters() {
    g_totalChecks = 0;
    g_passedChecks = 0;
    g_failedChecks = 0;
    return 0;
}

int runAllHeadlessTests() {
    checkResetCounters();
    testGraph();
    testBfsDfs();
    testDijkstra();
    testBellmanFord();
    testKruskal();
    testPrim();
    testTopoBipartite();
    testBridges();
    testMaxFlow();
    testCampaign();

    std::cout << "\n========================================\n";
    std::cout << "Total checks:  " << g_totalChecks << "\n";
    std::cout << "Passed:        " << g_passedChecks << "\n";
    std::cout << "Failed:        " << g_failedChecks << "\n";
    std::cout << "========================================\n";

    return (g_failedChecks == 0) ? 0 : 1;
}

#ifndef BUILD_WITH_GAME
int main() {
    return runAllHeadlessTests();
}
#endif
