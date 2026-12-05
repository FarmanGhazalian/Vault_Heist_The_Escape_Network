#ifndef STATE_SNAPSHOT_H
#define STATE_SNAPSHOT_H

const int MAX_V = 25;
const int MAX_E = 60;
const int INF_DIST = 999999;

const int STEP_INIT = 0;
const int STEP_VISIT = 1;
const int STEP_FRONTIER = 2;
const int STEP_RELAX = 3;
const int STEP_ACCEPT = 4;
const int STEP_REJECT = 5;
const int STEP_COMPLETE = 6;
const int STEP_DONE = 6;
const int STEP_ERROR = 7;
const int STEP_DEQUEUE = 8;
const int STEP_ENQUEUE = 9;
const int STEP_CYCLE_FOUND = 10;
const int STEP_SETTLE = 11;
const int STEP_PASS_END = 12;

struct StateSnapshot {
    int stepType;

    int visitedCount;
    int visitedVertices[MAX_V];

    int highlightVertex;
    int highlightEdge;

    int queueContents[MAX_V];
    int queueSize;

    int distances[MAX_V];
    int parentMap[MAX_V];

    int flowMatrix[MAX_V][MAX_V];

    int discTime[MAX_V];
    int lowLink[MAX_V];
    bool isBridge[MAX_E];
    bool isArticulation[MAX_V];

    int colour[MAX_V];

    int mstEdges[MAX_V];
    int mstEdgeCount;

    bool cycleFound;
    int cycleEdge;
    int totalFlow;
    int bottleneck;

    bool hasError;
    char errorMessage[128];
};

struct StateSnapshotList {
    StateSnapshot* snapshots;
    int count;
    int capacity;
};

#endif
