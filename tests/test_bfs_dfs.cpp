#include <iostream>
#include <cassert>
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

int main() {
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
    assert(bfsList != nullptr && bfsList->count > 0);
    const StateSnapshot& bfsFinal = bfsList->snapshots[bfsList->count - 1];
    assert(bfsFinal.stepType == STEP_DONE);
    assert(!bfsFinal.hasError);
    assert(bfsFinal.visitedCount == 5);
    int expectedBfs[5] = {0, 1, 2, 3, 4};
    for (int i = 0; i < 5; ++i) {
        assert(bfsFinal.visitedVertices[i] == expectedBfs[i]);
    }
    assert(bfsFinal.distances[0] == 0);
    assert(bfsFinal.distances[1] == 1);
    assert(bfsFinal.distances[2] == 1);
    assert(bfsFinal.distances[3] == 2);
    assert(bfsFinal.distances[4] == 3);
    assert(bfsFinal.parentMap[0] == -1);
    assert(bfsFinal.parentMap[1] == 0);
    assert(bfsFinal.parentMap[2] == 0);
    assert(bfsFinal.parentMap[3] == 1);
    assert(bfsFinal.parentMap[4] == 3);

    ReferenceAnswer dummyRef;
    dummyRef.componentCount = 1;
    ValidationResult vrBfs = Validator::validateTraversal(g, bfsFinal.visitedVertices, bfsFinal.visitedCount, bfsFinal.parentMap, 0, &dummyRef);
    assert(vrBfs.valid);
    freeList(bfsList);

    StateSnapshotList* dfsList = GraphAlgorithms::runDFS(g, 0);
    assert(dfsList != nullptr && dfsList->count > 0);
    const StateSnapshot& dfsFinal = dfsList->snapshots[dfsList->count - 1];
    assert(dfsFinal.stepType == STEP_DONE);
    assert(dfsFinal.visitedCount == 5);
    int expectedDfs[5] = {0, 1, 3, 2, 4};
    for (int i = 0; i < 5; ++i) {
        assert(dfsFinal.visitedVertices[i] == expectedDfs[i]);
    }
    assert(dfsFinal.cycleFound == true);
    assert(dfsFinal.cycleEdge == 1);
    ValidationResult vrDfs = Validator::validateTraversal(g, dfsFinal.visitedVertices, dfsFinal.visitedCount, dfsFinal.parentMap, 0, &dummyRef);
    assert(vrDfs.valid);
    freeList(dfsList);
    delete g;

    Graph* tree = new Graph(false);
    tree->addVertex("A");
    tree->addVertex("B");
    tree->addVertex("C");
    tree->addEdge(0, 1, 1, 0);
    tree->addEdge(1, 2, 1, 0);
    StateSnapshotList* treeDfs = GraphAlgorithms::runDFS(tree, 0);
    assert(treeDfs->snapshots[treeDfs->count - 1].cycleFound == false);
    int compTree[MAX_V];
    assert(GraphAlgorithms::countComponents(tree, compTree) == 1);
    freeList(treeDfs);
    delete tree;

    Graph* single = new Graph(false);
    single->addVertex("S");
    StateSnapshotList* singleBfs = GraphAlgorithms::runBFS(single, 0);
    assert(singleBfs->snapshots[singleBfs->count - 1].visitedCount == 1);
    assert(singleBfs->snapshots[singleBfs->count - 1].visitedVertices[0] == 0);
    freeList(singleBfs);
    delete single;

    MissionData* m12 = LevelManager::loadMission(1, 2);
    assert(m12 != nullptr);
    int comp12[MAX_V];
    int cCount = GraphAlgorithms::countComponents(m12->graph, comp12);
    assert(cCount == m12->referenceAnswer->componentCount);

    StateSnapshotList* m12Bfs = GraphAlgorithms::runBFS(m12->graph, m12->startVertex);
    const StateSnapshot& m12BfsFinal = m12Bfs->snapshots[m12Bfs->count - 1];
    assert(m12BfsFinal.visitedCount == m12->referenceAnswer->bfsCount);
    for (int i = 0; i < m12BfsFinal.visitedCount; ++i) {
        assert(m12BfsFinal.visitedVertices[i] == m12->referenceAnswer->bfsOrder[i]);
    }
    assert(Validator::validateTraversal(m12->graph, m12BfsFinal.visitedVertices, m12BfsFinal.visitedCount, m12BfsFinal.parentMap, m12->startVertex, m12->referenceAnswer).valid);
    freeList(m12Bfs);

    StateSnapshotList* m12Dfs = GraphAlgorithms::runDFS(m12->graph, m12->startVertex);
    const StateSnapshot& m12DfsFinal = m12Dfs->snapshots[m12Dfs->count - 1];
    assert(m12DfsFinal.visitedCount == m12->referenceAnswer->dfsCount);
    for (int i = 0; i < m12DfsFinal.visitedCount; ++i) {
        assert(m12DfsFinal.visitedVertices[i] == m12->referenceAnswer->dfsOrder[i]);
    }
    assert(m12DfsFinal.cycleFound == m12->referenceAnswer->cycleExists);
    assert(m12DfsFinal.cycleEdge == m12->referenceAnswer->cycleEdgeId);
    freeList(m12Dfs);
    LevelManager::freeMission(m12);

    StateSnapshotList* errList = GraphAlgorithms::runBFS(nullptr, 0);
    assert(errList->count == 1 && errList->snapshots[0].hasError);
    freeList(errList);

    std::cout << "All Slice 4 headless BFS/DFS/Components/Cycle/Validator tests passed.\n";
    return 0;
}
