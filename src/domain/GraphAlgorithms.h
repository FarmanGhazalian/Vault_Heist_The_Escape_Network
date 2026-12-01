#ifndef GRAPH_ALGORITHMS_H
#define GRAPH_ALGORITHMS_H

#include "Graph.h"
#include "StateSnapshot.h"

class GraphAlgorithms {
public:
    static StateSnapshotList* runBFS(Graph* g, int startVertex);
    static StateSnapshotList* runDFS(Graph* g, int startVertex);
    static int countComponents(Graph* g, int* componentOf);
    static StateSnapshotList* runDijkstra(Graph* g, int source);
    static int reconstructPath(const int* parentMap, int source, int target, int* outPath);
    static StateSnapshotList* runBellmanFord(Graph* g, int source);
    static int findParent(int* parent, int x);
    static bool unionSets(int* parent, int* rank, int a, int b);
    static StateSnapshotList* runKruskal(Graph* g);
    static StateSnapshotList* runPrim(Graph* g, int startVertex);
    static StateSnapshotList* runKahnTopologicalSort(Graph* g);
    static StateSnapshotList* runBipartiteBFS(Graph* g);
    static StateSnapshotList* runBridgesArticulation(Graph* g);
    static StateSnapshotList* runEdmondsKarp(Graph* g, int source, int sink);
};

#endif
