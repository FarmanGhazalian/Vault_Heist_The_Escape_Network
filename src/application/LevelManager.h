#ifndef LEVEL_MANAGER_H
#define LEVEL_MANAGER_H

#include "../domain/Graph.h"
#include "../domain/StateSnapshot.h"

const int ALGO_REPRESENTATION = 0;
const int ALGO_BFS_DFS = 1;
const int ALGO_DIJKSTRA = 2;
const int ALGO_BELLMAN_FORD = 3;
const int ALGO_KRUSKAL = 4;
const int ALGO_PRIM = 5;
const int ALGO_TOPO = 6;
const int ALGO_BIPARTITE = 7;
const int ALGO_BRIDGES = 8;
const int ALGO_MAXFLOW = 9;

struct ReferenceAnswer {
    int degrees[MAX_V];
    int questionAnswers[3];
    char explanation[512];
    int pathVertices[MAX_V];
    int pathLength;
    int totalCost;
    int mstEdges[MAX_V];
    int mstEdgeCount;
    int flowValue;
    int bfsOrder[MAX_V];
    int bfsCount;
    int dfsOrder[MAX_V];
    int dfsCount;
    int componentCount;
    bool cycleExists;
    int cycleEdgeId;
    int settleOrder[MAX_V];
    int settleOrderLength;
    bool refBridges[MAX_E];
    bool refArtic[MAX_V];
};

struct MissionData {
    Graph* graph;
    char missionTitle[64];
    char missionText[512];
    int algorithmType;
    ReferenceAnswer* referenceAnswer;
    int startVertex;
    int endVertex;
};

class LevelManager {
public:
    static MissionData* loadMission(int act, int mission);
    static MissionData* loadMission4_2NonBipartite();
    static void freeMission(MissionData* m);
    static const char* getQuestionText(int index);
    static int getQuestionOptionCount(int index);
    static const char* getOptionText(int questionIndex, int optionIndex);
};

#endif
