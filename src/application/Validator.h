#ifndef VALIDATOR_H
#define VALIDATOR_H

#include "LevelManager.h"

struct ValidationResult {
    bool valid;
    bool optimal;
    float costRatio;
};

class Validator {
public:
    static ValidationResult validateRepresentation(const int* playerAnswers, const ReferenceAnswer* ref);
    static ValidationResult validateTraversal(const Graph* g,
                                              const int* visitOrder,
                                              int visitCount,
                                              const int* parentMap,
                                              int startVertex,
                                              const ReferenceAnswer* ref);
    static ValidationResult validateShortestPath(const int* path,
                                                 int pathLen,
                                                 int reportedDistance,
                                                 Graph* g,
                                                 int source,
                                                 int target,
                                                 const ReferenceAnswer* ref);
    static ValidationResult validateBellmanFord(Graph* g,
                                                int source,
                                                int target,
                                                const int* distances,
                                                const int* parentMap,
                                                bool reportedNegCycle,
                                                const ReferenceAnswer* ref);
    static ValidationResult validateMST(Graph* g,
                                        const int* mstEdges,
                                        int mstEdgeCount,
                                        const ReferenceAnswer* ref);
    static ValidationResult validateTopological(Graph* g,
                                                const int* order,
                                                int orderCount,
                                                bool reportedCycle,
                                                const ReferenceAnswer* ref);
    static ValidationResult validateBipartite(Graph* g,
                                              const int* colour,
                                              bool reportedConflict,
                                              const ReferenceAnswer* ref);
    static ValidationResult validateBridgesArticulation(Graph* g,
                                                          const bool* isBridge,
                                                          const bool* isArticulation,
                                                          const ReferenceAnswer* ref);
    static ValidationResult validateMaxFlow(Graph* g,
                                            int source,
                                            int sink,
                                            const int flowMatrix[MAX_V][MAX_V],
                                            int reportedFlow,
                                            const ReferenceAnswer* ref);
};

#endif
