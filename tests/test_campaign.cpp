#include <iostream>
#include "domain/Graph.h"
#include "domain/GraphAlgorithms.h"
#include "domain/StateSnapshot.h"
#include "application/LevelManager.h"
#include "application/ScoreManager.h"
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
    ScoreManager sm;

    check(sm.isUnlocked(1, 1) && !sm.isUnlocked(1, 2) && sm.getTotalStars() == 0,
          "Initial campaign state: only 1.1 unlocked", failures);

    {
        MissionData* m = LevelManager::loadMission(1, 1);
        int ans[3] = {2, 2, 2};
        ValidationResult vr = Validator::validateRepresentation(ans, m->referenceAnswer);
        int stars = sm.computeStars(vr.valid, 0);
        sm.setStars(1, 1, stars);
        check(vr.valid && stars == 3 && sm.isUnlocked(1, 2), "Mission 1.1 -> unlocks 1.2", failures);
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
        check(vr.valid && stars == 3 && sm.isUnlocked(2, 1), "Mission 1.2 -> unlocks 2.1", failures);
        freeList(list);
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
        check(vr.valid && vr.optimal && stars == 3 && sm.isUnlocked(2, 2), "Mission 2.1 -> unlocks 2.2", failures);
        freeList(list);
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
        check(vr.valid && vr.optimal && stars == 3 && sm.isUnlocked(3, 1), "Mission 2.2 -> unlocks 3.1", failures);
        freeList(list);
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
        check(vr.valid && vr.optimal && stars == 3 && sm.isUnlocked(3, 2), "Mission 3.1 -> unlocks 3.2", failures);
        freeList(list);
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
        check(vr.valid && vr.optimal && stars == 3 && sm.isUnlocked(4, 1), "Mission 3.2 -> unlocks 4.1", failures);
        freeList(list);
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
        check(vr.valid && stars == 3 && sm.isUnlocked(4, 2), "Mission 4.1 -> unlocks 4.2", failures);
        freeList(list);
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
        check(vr.valid && stars == 3 && sm.isUnlocked(5, 1), "Mission 4.2 -> unlocks 5.1", failures);
        freeList(list);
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
        check(vr.valid && stars == 3 && sm.isUnlocked(5, 2), "Mission 5.1 -> unlocks 5.2", failures);
        freeList(list);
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
        check(vr.valid && vr.optimal && stars == 3, "Mission 5.2 validated", failures);
        freeList(list);
        LevelManager::freeMission(m);
    }

    check(sm.getTotalStars() == 30 && sm.getCompletedCount() == 10,
          "Full campaign cleared: 30/30 stars, 10/10 missions", failures);

    if (failures > 0) {
        std::cout << failures << " test(s) FAILED.\n";
        return 1;
    }
    std::cout << "All 12 Slice 12 Campaign Integration checks PASSED.\n";
    return 0;
}
