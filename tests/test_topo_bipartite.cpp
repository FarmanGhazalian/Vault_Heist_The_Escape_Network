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
        check(ok, "Test 1: DAG topological sort and validator", failures);
        freeList(list);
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
        check(ok, "Test 2: Directed cycle detected by Kahn's algorithm", failures);
        freeList(list);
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
        check(ok, "Test 3: Mission 4.1 unique topological order and Validator", failures);
        freeList(list);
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
        check(ok, "Test 4: Disconnected even-cycle bipartite check", failures);
        freeList(list);
        delete g;
    }

    {
        MissionData* mGood = LevelManager::loadMission(4, 2);
        StateSnapshotList* listGood = GraphAlgorithms::runBipartiteBFS(mGood->graph);
        const StateSnapshot& finGood = listGood->snapshots[listGood->count - 1];
        ValidationResult vrGood = Validator::validateBipartite(
            mGood->graph, finGood.colour, finGood.cycleFound, mGood->referenceAnswer);
        bool ok = !finGood.hasError && !finGood.cycleFound && vrGood.valid;
        freeList(listGood);
        LevelManager::freeMission(mGood);

        MissionData* mOdd = LevelManager::loadMission4_2NonBipartite();
        StateSnapshotList* listOdd = GraphAlgorithms::runBipartiteBFS(mOdd->graph);
        const StateSnapshot& finOdd = listOdd->snapshots[listOdd->count - 1];
        ValidationResult vrOdd = Validator::validateBipartite(
            mOdd->graph, finOdd.colour, finOdd.cycleFound, mOdd->referenceAnswer);
        ok = ok && finOdd.hasError && finOdd.cycleFound && finOdd.cycleEdge >= 0 && vrOdd.valid;
        freeList(listOdd);
        LevelManager::freeMission(mOdd);

        check(ok, "Test 5: Mission 4.2 bipartite and odd-cycle conflict cases", failures);
    }

    if (failures > 0) {
        std::cout << failures << " test(s) FAILED.\n";
        return 1;
    }
    std::cout << "All 5 Slice 9 Topo + Bipartite tests PASSED.\n";
    return 0;
}
