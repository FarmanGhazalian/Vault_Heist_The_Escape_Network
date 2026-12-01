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
        check(ok, "Test 1: Negative edge without negative cycle", failures);
        freeList(list);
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
        check(ok, "Test 2: Source-reachable negative cycle detected", failures);
        freeList(list);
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
        check(ok, "Test 3: Unreachable negative cycle not reported", failures);
        freeList(list);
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

        check(ok, "Test 4: Mission 2.2 reference and Validator", failures);
        freeList(list);
        LevelManager::freeMission(m);
    }

    {
        StateSnapshotList* err = GraphAlgorithms::runBellmanFord(nullptr, 0);
        bool ok = err != nullptr && err->count == 1 && err->snapshots[0].hasError;
        freeList(err);
        check(ok, "Test 5: Null graph error snapshot", failures);
    }

    if (failures > 0) {
        std::cout << failures << " test(s) FAILED.\n";
        return 1;
    }
    std::cout << "All 5 Slice 6 Bellman-Ford tests PASSED.\n";
    return 0;
}
