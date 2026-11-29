#ifndef STATE_SNAPSHOT_H
#define STATE_SNAPSHOT_H

// Domain-wide fixed bounds and sentinels (no <limits> or STL containers)
const int MAX_V = 25;
const int MAX_E = 60;
const int INF_DIST = 999999;

// Step types for StateSnapshot (no enum / enum class allowed)
const int STEP_INIT = 0;
const int STEP_VISIT = 1;
const int STEP_FRONTIER = 2;
const int STEP_RELAX = 3;
const int STEP_ACCEPT = 4;
const int STEP_REJECT = 5;
const int STEP_COMPLETE = 6;
const int STEP_ERROR = 7;

// Plain data struct capturing a single meaningful step of an algorithm.
// Fixed-size arrays are used per AGENTS.md Section 5 to avoid STL and raw 2D pointer leaks.
struct StateSnapshot {
    int stepType;

    int visitedCount;
    int visitedVertices[MAX_V];

    int highlightVertex; // -1 if none
    int highlightEdge;   // -1 if none

    int queueContents[MAX_V];
    int queueSize;

    int distances[MAX_V]; // INF_DIST if unreachable, -1 if unused
    int parentMap[MAX_V]; // -1 if no parent

    int flowMatrix[MAX_V][MAX_V]; // Used by Edmonds-Karp

    int discTime[MAX_V];          // Used by Bridges / Articulation Points (and DFS)
    int lowLink[MAX_V];           // Used by Bridges / Articulation Points
    bool isBridge[MAX_E];         // Used by Bridges / Articulation Points
    bool isArticulation[MAX_V];   // Used by Bridges / Articulation Points

    int colour[MAX_V];            // Used by Bipartite BFS (-1 uncoloured, 0 or 1)

    int mstEdges[MAX_V];          // Edge IDs selected for MST (Kruskal / Prim)
    int mstEdgeCount;

    bool hasError;
    char errorMessage[128];
};

// Owns a dynamically allocated array of StateSnapshot structs.
// Caller (e.g. AnimController or test harness) must free snapshots with delete[] and the list with delete.
struct StateSnapshotList {
    StateSnapshot* snapshots;
    int count;
    int capacity;
};

#endif // STATE_SNAPSHOT_H
