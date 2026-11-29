#include "Validator.h"

ValidationResult Validator::validateRepresentation(const int* playerAnswers, const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (playerAnswers == nullptr || ref == nullptr) {
        return res;
    }

    for (int i = 0; i < 3; ++i) {
        if (playerAnswers[i] != ref->questionAnswers[i]) {
            return res;
        }
    }

    res.valid = true;
    res.optimal = true;
    res.costRatio = 1.0f;
    return res;
}

ValidationResult Validator::validateTraversal(const Graph* g,
                                              const int* visitOrder,
                                              int visitCount,
                                              const int* parentMap,
                                              int startVertex,
                                              const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (g == nullptr || visitOrder == nullptr || parentMap == nullptr || ref == nullptr) {
        return res;
    }

    int n = g->vertexCount();
    if (startVertex < 0 || startVertex >= n || visitCount <= 0 || visitOrder[0] != startVertex) {
        return res;
    }

    bool seen[MAX_V];
    bool reachable[MAX_V];
    for (int i = 0; i < MAX_V; ++i) {
        seen[i] = false;
        reachable[i] = false;
    }

    int queue[MAX_V];
    int head = 0;
    int tail = 0;
    reachable[startVertex] = true;
    queue[tail++] = startVertex;
    int reachCount = 1;
    while (head < tail) {
        int u = queue[head++];
        AdjNode* curr = g->getNeighbours(u);
        while (curr != nullptr) {
            if (!reachable[curr->to]) {
                reachable[curr->to] = true;
                queue[tail++] = curr->to;
                ++reachCount;
            }
            curr = curr->next;
        }
    }

    if (visitCount != reachCount) {
        return res;
    }

    for (int i = 0; i < visitCount; ++i) {
        int v = visitOrder[i];
        if (v < 0 || v >= n || !reachable[v] || seen[v]) {
            return res;
        }
        seen[v] = true;

        if (v != startVertex) {
            int p = parentMap[v];
            if (p < 0 || p >= n) {
                return res;
            }
            bool edgeExists = false;
            AdjNode* curr = g->getNeighbours(p);
            while (curr != nullptr) {
                if (curr->to == v) {
                    edgeExists = true;
                    break;
                }
                curr = curr->next;
            }
            if (!edgeExists) {
                return res;
            }
        }
    }

    res.valid = true;
    res.optimal = true;
    res.costRatio = 1.0f;
    return res;
}

ValidationResult Validator::validateShortestPath(const int* path,
                                                 int pathLen,
                                                 int reportedDistance,
                                                 Graph* g,
                                                 int source,
                                                 int target,
                                                 const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (path == nullptr || g == nullptr || ref == nullptr || pathLen < 1) {
        return res;
    }
    if (path[0] != source || path[pathLen - 1] != target) {
        return res;
    }

    int sum = 0;
    for (int i = 0; i < pathLen - 1; ++i) {
        int u = path[i];
        int v = path[i + 1];
        if (u < 0 || u >= g->vertexCount() || v < 0 || v >= g->vertexCount()) {
            return res;
        }
        bool found = false;
        int bestW = INF_DIST;
        AdjNode* curr = g->getNeighbours(u);
        while (curr != nullptr) {
            if (curr->to == v && curr->weight < bestW) {
                bestW = curr->weight;
                found = true;
            }
            curr = curr->next;
        }
        if (!found) {
            return res;
        }
        sum += bestW;
    }

    if (sum != reportedDistance) {
        return res;
    }

    res.valid = true;
    res.optimal = (sum == ref->totalCost);
    if (ref->totalCost > 0) {
        res.costRatio = static_cast<float>(sum) / static_cast<float>(ref->totalCost);
    } else {
        res.costRatio = 1.0f;
    }
    return res;
}
