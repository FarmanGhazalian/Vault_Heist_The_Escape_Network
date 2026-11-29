#include <iostream>
#include <cassert>
#include "domain/Graph.h"
#include "domain/StateSnapshot.h"
#include "domain/GraphAlgorithms.h"

static void printAdjacencyList(const Graph* g) {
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

int main() {
    std::cout << "=== Test 1: 5-Vertex Directed Graph (6 edges) ===\n";
    Graph* directedGraph = new Graph(true);
    int v0 = directedGraph->addVertex("Vault", 100.0f, 100.0f);
    int v1 = directedGraph->addVertex("Docks", 250.0f, 100.0f);
    int v2 = directedGraph->addVertex("Metro", 250.0f, 250.0f);
    int v3 = directedGraph->addVertex("Plaza", 400.0f, 150.0f);
    int v4 = directedGraph->addVertex("Airfield", 550.0f, 200.0f);

    assert(directedGraph->vertexCount() == 5);

    directedGraph->addEdge(v0, v1, 4, 10);
    directedGraph->addEdge(v0, v2, 2, 8);
    directedGraph->addEdge(v1, v3, 5, 6);
    directedGraph->addEdge(v2, v1, 1, 4);
    directedGraph->addEdge(v2, v4, 7, 5);
    directedGraph->addEdge(v3, v4, 3, 9);

    assert(directedGraph->edgeCount() == 6);
    assert(directedGraph->directed() == true);

    printAdjacencyList(directedGraph);
    delete directedGraph;

    std::cout << "\n=== Test 2: Undirected Graph (both directions) ===\n";
    Graph* undirectedGraph = new Graph(false);
    int u0 = undirectedGraph->addVertex("A", 0.0f, 0.0f);
    int u1 = undirectedGraph->addVertex("B", 1.0f, 0.0f);
    int u2 = undirectedGraph->addVertex("C", 2.0f, 0.0f);

    undirectedGraph->addEdge(u0, u1, 3, 0);
    undirectedGraph->addEdge(u1, u2, 5, 0);

    assert(undirectedGraph->vertexCount() == 3);
    assert(undirectedGraph->edgeCount() == 2);
    assert(undirectedGraph->directed() == false);

    // Verify u1 has neighbours u0 and u2
    AdjNode* n1 = undirectedGraph->getNeighbours(u1);
    assert(n1 != nullptr && n1->to == u0);
    assert(n1->next != nullptr && n1->next->to == u2);
    assert(n1->next->next == nullptr);

    printAdjacencyList(undirectedGraph);
    delete undirectedGraph;

    std::cout << "\n=== Test 3: StateSnapshotList new/delete lifecycle ===\n";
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

    assert(list->count == 1);
    assert(list->snapshots[0].stepType == STEP_INIT);
    assert(list->snapshots[0].distances[0] == 0);
    assert(list->snapshots[0].distances[1] == INF_DIST);

    delete[] list->snapshots;
    delete list;

    std::cout << "All Slice 1 headless tests passed.\n";
    return 0;
}
