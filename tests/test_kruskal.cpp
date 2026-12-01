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
        check(ok, "Test 1: Equal-weight edges MST (V-1, connected, acyclic)", failures);
        freeList(list);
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
        check(ok, "Test 2: Disconnected graph produces forest with error", failures);
        freeList(list);
        delete g;
    }

    {
        StateSnapshotList* errNull = GraphAlgorithms::runKruskal(nullptr);
        bool ok = errNull != nullptr && errNull->count == 1 && errNull->snapshots[0].hasError;
        freeList(errNull);

        Graph* dirG = new Graph(true);
        dirG->addVertex("A");
        dirG->addVertex("B");
        dirG->addEdge(0, 1, 2, 0);
        StateSnapshotList* errDir = GraphAlgorithms::runKruskal(dirG);
        ok = ok && errDir != nullptr && errDir->count == 1 && errDir->snapshots[0].hasError;
        freeList(errDir);
        delete dirG;
        check(ok, "Test 3: Null and directed graphs rejected", failures);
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

        check(ok, "Test 4: Mission 3.1 reference and Validator", failures);
        freeList(list);
        LevelManager::freeMission(m);
    }

    if (failures > 0) {
        std::cout << failures << " test(s) FAILED.\n";
        return 1;
    }
    std::cout << "All 4 Slice 7 Kruskal tests PASSED.\n";
    return 0;
}
