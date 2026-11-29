#ifndef GRAPH_ALGORITHMS_H
#define GRAPH_ALGORITHMS_H

#include "Graph.h"
#include "StateSnapshot.h"

// Pure static graph algorithm functions returning StateSnapshotList*.
// Caller owns and must free the returned StateSnapshotList* (and its snapshots[]).
class GraphAlgorithms {
public:
    static StateSnapshotList* runBFS(Graph* g, int startVertex);
    static StateSnapshotList* runDFS(Graph* g, int startVertex);
    static StateSnapshotList* runDijkstra(Graph* g, int source);
    static StateSnapshotList* runBellmanFord(Graph* g, int source);
    static StateSnapshotList* runKruskal(Graph* g);
    static StateSnapshotList* runPrim(Graph* g, int startVertex);
    static StateSnapshotList* runKahnTopologicalSort(Graph* g);
    static StateSnapshotList* runBipartiteBFS(Graph* g);
    static StateSnapshotList* runBridgesArticulation(Graph* g);
    static StateSnapshotList* runEdmondsKarp(Graph* g, int source, int sink);
};

#endif // GRAPH_ALGORITHMS_H
