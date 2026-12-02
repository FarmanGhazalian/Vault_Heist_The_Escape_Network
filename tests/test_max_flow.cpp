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
        check(ok, "Test 1: Residual reverse-edge augmenting path", failures);
        freeList(list);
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

        check(ok, "Test 2: Mission 5.2 max-flow == min-cut and Validator checks", failures);
        freeList(list);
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
        check(ok, "Test 3: Unreachable sink yields 0 max-flow", failures);
        freeList(list);
        delete g;
    }

    {
        StateSnapshotList* errNull = GraphAlgorithms::runEdmondsKarp(nullptr, 0, 1);
        bool ok = errNull != nullptr && errNull->count == 1 && errNull->snapshots[0].hasError;
        freeList(errNull);

        Graph* undir = new Graph(false);
        undir->addVertex("S");
        undir->addVertex("T");
        undir->addEdge(0, 1, 1, 5);
        StateSnapshotList* errUndir = GraphAlgorithms::runEdmondsKarp(undir, 0, 1);
        ok = ok && errUndir != nullptr && errUndir->count == 1 && errUndir->snapshots[0].hasError;
        freeList(errUndir);
        delete undir;

        check(ok, "Test 4: Null and undirected graphs rejected", failures);
    }

    if (failures > 0) {
        std::cout << failures << " test(s) FAILED.\n";
        return 1;
    }
    std::cout << "All 4 Slice 11 Edmonds-Karp Max Flow tests PASSED.\n";
    return 0;
}
