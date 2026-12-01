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

static int sumEdgeWeights(const Graph* g, const int* edges, int count) {
    int total = 0;
    for (int i = 0; i < count; ++i) {
        total += g->getEdge(edges[i])->weight;
    }
    return total;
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
        g->addEdge(0, 1, 1, 0);
        g->addEdge(0, 2, 4, 0);
        g->addEdge(1, 2, 2, 0);
        g->addEdge(1, 3, 5, 0);
        g->addEdge(2, 3, 3, 0);

        StateSnapshotList* primList = GraphAlgorithms::runPrim(g, 0);
        StateSnapshotList* kruskalList = GraphAlgorithms::runKruskal(g);
        const StateSnapshot& pFin = primList->snapshots[primList->count - 1];
        const StateSnapshot& kFin = kruskalList->snapshots[kruskalList->count - 1];

        int pW = sumEdgeWeights(g, pFin.mstEdges, pFin.mstEdgeCount);
        int kW = sumEdgeWeights(g, kFin.mstEdges, kFin.mstEdgeCount);
        ReferenceAnswer ref;
        ref.totalCost = 6;
        ValidationResult vr = Validator::validateMST(g, pFin.mstEdges, pFin.mstEdgeCount, &ref);
        bool ok = !pFin.hasError && pFin.mstEdgeCount == 3 && pW == 6 && pW == kW && vr.valid && vr.optimal;
        check(ok, "Test 1: Prim MST matches Kruskal on small graph", failures);
        freeList(primList);
        freeList(kruskalList);
        delete g;
    }

    {
        MissionData* m = LevelManager::loadMission(3, 2);
        bool ok = (m != nullptr);
        StateSnapshotList* primList = GraphAlgorithms::runPrim(m->graph, m->startVertex);
        StateSnapshotList* kruskalList = GraphAlgorithms::runKruskal(m->graph);
        const StateSnapshot& pFin = primList->snapshots[primList->count - 1];
        const StateSnapshot& kFin = kruskalList->snapshots[kruskalList->count - 1];

        int pW = sumEdgeWeights(m->graph, pFin.mstEdges, pFin.mstEdgeCount);
        int kW = sumEdgeWeights(m->graph, kFin.mstEdges, kFin.mstEdgeCount);

        ok = ok && !pFin.hasError && pFin.mstEdgeCount == m->referenceAnswer->mstEdgeCount;
        for (int i = 0; i < pFin.mstEdgeCount; ++i) {
            ok = ok && (pFin.mstEdges[i] == m->referenceAnswer->mstEdges[i]);
        }
        ok = ok && (pW == m->referenceAnswer->totalCost) && (pW == kW);

        ValidationResult vr = Validator::validateMST(
            m->graph, pFin.mstEdges, pFin.mstEdgeCount, m->referenceAnswer);
        ok = ok && vr.valid && vr.optimal;
        check(ok, "Test 2: Mission 3.2 Prim vs Kruskal cross-verification", failures);
        freeList(primList);
        freeList(kruskalList);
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
        check(ok, "Test 3: Disconnected graph sets error flag", failures);
        freeList(list);
        delete g;
    }

    {
        StateSnapshotList* errNull = GraphAlgorithms::runPrim(nullptr, 0);
        bool ok = errNull != nullptr && errNull->count == 1 && errNull->snapshots[0].hasError;
        freeList(errNull);

        Graph* dirG = new Graph(true);
        dirG->addVertex("A");
        dirG->addVertex("B");
        dirG->addEdge(0, 1, 2, 0);
        StateSnapshotList* errDir = GraphAlgorithms::runPrim(dirG, 0);
        ok = ok && errDir != nullptr && errDir->count == 1 && errDir->snapshots[0].hasError;
        freeList(errDir);

        StateSnapshotList* errStart = GraphAlgorithms::runPrim(dirG, 9);
        ok = ok && errStart != nullptr && errStart->count == 1 && errStart->snapshots[0].hasError;
        freeList(errStart);
        delete dirG;
        check(ok, "Test 4: Null, invalid start, directed graph rejected", failures);
    }

    if (failures > 0) {
        std::cout << failures << " test(s) FAILED.\n";
        return 1;
    }
    std::cout << "All 4 Slice 8 Prim tests PASSED.\n";
    return 0;
}
