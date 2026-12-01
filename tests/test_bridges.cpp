#include <iostream>
#include "domain/Graph.h"
#include "domain/GraphAlgorithms.h"
#include "domain/StateSnapshot.h"
#include "application/LevelManager.h"
#include "application/Validator.h"

static void freeList(StateSnapshotList* list) {
    if (list != nullptr) {
        delete[] list->snapshots;
        delete list;
    }
}

static bool check(bool cond, const char* name, int& failures) {
    if (cond) {
        std::cout << "PASS: " << name << "\n";
        return true;
    }
    std::cout << "FAIL: " << name << "\n";
    ++failures;
    return false;
}

int main() {
    int failures = 0;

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
        check(ok, "Test 1: Path graph bridges and articulation points", failures);
        freeList(list);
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
        check(ok, "Test 2: Simple cycle has 0 bridges and 0 articulation points", failures);
        freeList(list);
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
        check(ok, "Test 3: K4 has no cut vertex and no bridges", failures);
        freeList(list);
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

        check(ok, "Test 4: Mission 5.1 reference and BFS component-removal Validator", failures);
        freeList(list);
        LevelManager::freeMission(m);
    }

    {
        StateSnapshotList* errNull = GraphAlgorithms::runBridgesArticulation(nullptr);
        bool ok = errNull != nullptr && errNull->count == 1 && errNull->snapshots[0].hasError;
        freeList(errNull);
        check(ok, "Test 5: Null graph error snapshot", failures);
    }

    if (failures > 0) {
        std::cout << failures << " test(s) FAILED.\n";
        return 1;
    }
    std::cout << "All 5 Slice 10 Bridges + Articulation tests PASSED.\n";
    return 0;
}
