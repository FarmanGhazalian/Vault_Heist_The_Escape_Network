#include <iostream>
#include "domain/Graph.h"
#include "domain/GraphAlgorithms.h"
#include "domain/StateSnapshot.h"
#include "application/LevelManager.h"
#include "application/Validator.h"
#include "application/ScoreManager.h"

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
        check(ok, "Test 1: Multiple candidate paths", failures);
        freeList(list);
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
        check(ok, "Test 2: Unreachable vertex", failures);
        freeList(list);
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
        check(ok, "Test 3: Zero-weight edge", failures);
        freeList(list);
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
        check(ok, "Test 4: Negative edge rejected", failures);
        freeList(list);
        delete g;
    }

    {
        StateSnapshotList* nullList = GraphAlgorithms::runDijkstra(nullptr, 0);
        bool ok = nullList != nullptr && nullList->count == 1 && nullList->snapshots[0].hasError;
        freeList(nullList);

        Graph* single = new Graph(true);
        single->addVertex("S");
        StateSnapshotList* badSrc = GraphAlgorithms::runDijkstra(single, 5);
        ok = ok && badSrc != nullptr && badSrc->count == 1 && badSrc->snapshots[0].hasError;
        freeList(badSrc);

        StateSnapshotList* singleOk = GraphAlgorithms::runDijkstra(single, 0);
        const StateSnapshot& fin = singleOk->snapshots[singleOk->count - 1];
        ok = ok && !fin.hasError && fin.distances[0] == 0 && fin.visitedCount == 1;
        freeList(singleOk);
        delete single;
        check(ok, "Test 5: Null/invalid source and single-vertex", failures);
    }

    {
        Graph* g = new Graph(true);
        g->addVertex("A");
        g->addVertex("B");
        g->addEdge(0, 1, 3, 0);

        StateSnapshotList* list = GraphAlgorithms::runDijkstra(g, 1);
        const StateSnapshot& fin = list->snapshots[list->count - 1];
        bool ok = fin.distances[1] == 0 && fin.distances[0] == INF_DIST;
        check(ok, "Test 6: Directed edge direction respected", failures);
        freeList(list);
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

        check(ok, "Test 7: Mission 2.1 reference and Validator", failures);
        freeList(list);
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

        check(ok, "Test 8: ScoreManager heat capacity and stars", failures);
    }

    if (failures > 0) {
        std::cout << failures << " test(s) FAILED.\n";
        return 1;
    }
    std::cout << "All 8 Slice 5 Dijkstra tests PASSED.\n";
    return 0;
}
