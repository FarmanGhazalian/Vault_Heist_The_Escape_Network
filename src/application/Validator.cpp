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
    if (n <= 0 || n > MAX_V || startVertex < 0 || startVertex >= n ||
        visitCount <= 0 || visitCount > MAX_V || visitOrder[0] != startVertex) {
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

    bool fullGraphMode = (visitCount == n && reachCount < n);
    if (!fullGraphMode && visitCount != reachCount) {
        return res;
    }

    for (int i = 0; i < visitCount; ++i) {
        int v = visitOrder[i];
        if (v < 0 || v >= n || (!fullGraphMode && !reachable[v]) || seen[v]) {
            return res;
        }
        seen[v] = true;

        int p = parentMap[v];
        if (p != -1) {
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
        } else if (!fullGraphMode && v != startVertex) {
            return res;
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

    if (path == nullptr || g == nullptr || ref == nullptr || pathLen < 1 || pathLen > MAX_V) {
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

ValidationResult Validator::validateBellmanFord(Graph* g,
                                                int source,
                                                int target,
                                                const int* distances,
                                                const int* parentMap,
                                                bool reportedNegCycle,
                                                const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (g == nullptr || distances == nullptr || parentMap == nullptr || ref == nullptr) {
        return res;
    }
    if (reportedNegCycle != ref->cycleExists) {
        return res;
    }
    if (reportedNegCycle) {
        res.valid = true;
        res.optimal = true;
        res.costRatio = 1.0f;
        return res;
    }

    int rev[MAX_V];
    int len = 0;
    int curr = target;
    while (curr != -1 && len < MAX_V) {
        rev[len++] = curr;
        if (curr == source) {
            break;
        }
        curr = parentMap[curr];
    }
    if (len == 0 || rev[len - 1] != source) {
        return res;
    }

    int path[MAX_V];
    for (int i = 0; i < len; ++i) {
        path[i] = rev[len - 1 - i];
    }
    return validateShortestPath(path, len, distances[target], g, source, target, ref);
}

static int valFindParent(int* parent, int x) {
    if (parent[x] == x) {
        return x;
    }
    parent[x] = valFindParent(parent, parent[x]);
    return parent[x];
}

ValidationResult Validator::validateMST(Graph* g,
                                        const int* mstEdges,
                                        int mstEdgeCount,
                                        const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (g == nullptr || mstEdges == nullptr || ref == nullptr || g->directed()) {
        return res;
    }

    int n = g->vertexCount();
    if (n <= 0 || mstEdgeCount != n - 1) {
        return res;
    }

    int ufParent[MAX_V];
    for (int i = 0; i < n; ++i) {
        ufParent[i] = i;
    }

    int totalW = 0;
    for (int i = 0; i < mstEdgeCount; ++i) {
        int eid = mstEdges[i];
        const Edge* edge = g->getEdge(eid);
        if (edge == nullptr) {
            return res;
        }
        int ru = valFindParent(ufParent, edge->from);
        int rv = valFindParent(ufParent, edge->to);
        if (ru == rv) {
            return res;
        }
        ufParent[rv] = ru;
        totalW += edge->weight;
    }

    int root0 = valFindParent(ufParent, 0);
    for (int i = 1; i < n; ++i) {
        if (valFindParent(ufParent, i) != root0) {
            return res;
        }
    }

    res.valid = true;
    res.optimal = (totalW == ref->totalCost);
    if (ref->totalCost > 0) {
        res.costRatio = static_cast<float>(totalW) / static_cast<float>(ref->totalCost);
    } else {
        res.costRatio = 1.0f;
    }
    return res;
}

ValidationResult Validator::validateTopological(Graph* g,
                                                const int* order,
                                                int orderCount,
                                                bool reportedCycle,
                                                const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (g == nullptr || ref == nullptr || !g->directed()) {
        return res;
    }
    if (reportedCycle != ref->cycleExists) {
        return res;
    }
    if (reportedCycle) {
        res.valid = true;
        res.optimal = true;
        return res;
    }

    int n = g->vertexCount();
    if (order == nullptr || orderCount != n) {
        return res;
    }

    int pos[MAX_V];
    for (int i = 0; i < MAX_V; ++i) {
        pos[i] = -1;
    }
    for (int i = 0; i < n; ++i) {
        int v = order[i];
        if (v < 0 || v >= n || pos[v] != -1) {
            return res;
        }
        pos[v] = i;
    }

    for (int e = 0; e < g->edgeCount(); ++e) {
        const Edge* edge = g->getEdge(e);
        if (edge != nullptr && pos[edge->from] >= pos[edge->to]) {
            return res;
        }
    }

    res.valid = true;
    res.optimal = true;
    return res;
}

ValidationResult Validator::validateBipartite(Graph* g,
                                              const int* colour,
                                              bool reportedConflict,
                                              const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (g == nullptr || ref == nullptr || g->directed()) {
        return res;
    }
    if (reportedConflict != ref->cycleExists) {
        return res;
    }
    if (reportedConflict) {
        res.valid = true;
        res.optimal = true;
        return res;
    }

    if (colour == nullptr) {
        return res;
    }

    int n = g->vertexCount();
    for (int v = 0; v < n; ++v) {
        if (colour[v] != 0 && colour[v] != 1) {
            return res;
        }
    }

    for (int e = 0; e < g->edgeCount(); ++e) {
        const Edge* edge = g->getEdge(e);
        if (edge != nullptr && colour[edge->from] == colour[edge->to]) {
            return res;
        }
    }

    res.valid = true;
    res.optimal = true;
    return res;
}

static int countComponentsExcluding(const Graph* g, int skipEdge, int skipVertex) {
    int n = g->vertexCount();
    bool visited[MAX_V];
    for (int i = 0; i < MAX_V; ++i) {
        visited[i] = false;
    }
    int queue[MAX_V];
    int comps = 0;
    for (int s = 0; s < n; ++s) {
        if (s == skipVertex || visited[s]) {
            continue;
        }
        int head = 0;
        int tail = 0;
        visited[s] = true;
        queue[tail++] = s;
        while (head < tail) {
            int u = queue[head++];
            AdjNode* curr = g->getNeighbours(u);
            while (curr != nullptr) {
                int v = curr->to;
                if (curr->edgeId != skipEdge && v != skipVertex && !visited[v]) {
                    visited[v] = true;
                    queue[tail++] = v;
                }
                curr = curr->next;
            }
        }
        ++comps;
    }
    return comps;
}

ValidationResult Validator::validateBridgesArticulation(Graph* g,
                                                          const bool* isBridge,
                                                          const bool* isArticulation,
                                                          const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (g == nullptr || isBridge == nullptr || isArticulation == nullptr || ref == nullptr || g->directed()) {
        return res;
    }

    int baseComps = countComponentsExcluding(g, -1, -1);

    for (int e = 0; e < g->edgeCount(); ++e) {
        int compsAfter = countComponentsExcluding(g, e, -1);
        bool actualBridge = (compsAfter > baseComps);
        if (isBridge[e] != actualBridge) {
            return res;
        }
    }

    for (int v = 0; v < g->vertexCount(); ++v) {
        int compsAfter = countComponentsExcluding(g, -1, v);
        bool actualArtic = (compsAfter > baseComps);
        if (isArticulation[v] != actualArtic) {
            return res;
        }
    }

    res.valid = true;
    res.optimal = true;
    return res;
}

ValidationResult Validator::validateMaxFlow(Graph* g,
                                            int source,
                                            int sink,
                                            const int flowMatrix[MAX_V][MAX_V],
                                            int reportedFlow,
                                            const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (g == nullptr || flowMatrix == nullptr || ref == nullptr || !g->directed()) {
        return res;
    }
    int n = g->vertexCount();
    if (source < 0 || source >= n || sink < 0 || sink >= n || source == sink) {
        return res;
    }

    int cap[MAX_V][MAX_V];
    for (int i = 0; i < MAX_V; ++i) {
        for (int j = 0; j < MAX_V; ++j) {
            cap[i][j] = 0;
        }
    }
    for (int e = 0; e < g->edgeCount(); ++e) {
        const Edge* edge = g->getEdge(e);
        if (edge != nullptr && edge->capacity > 0) {
            cap[edge->from][edge->to] += edge->capacity;
        }
    }

    for (int u = 0; u < n; ++u) {
        for (int v = 0; v < n; ++v) {
            if (flowMatrix[u][v] < 0 || flowMatrix[u][v] > cap[u][v]) {
                return res;
            }
        }
    }

    for (int v = 0; v < n; ++v) {
        if (v == source || v == sink) {
            continue;
        }
        int inFlow = 0;
        int outFlow = 0;
        for (int u = 0; u < n; ++u) {
            inFlow += flowMatrix[u][v];
            outFlow += flowMatrix[v][u];
        }
        if (inFlow != outFlow) {
            return res;
        }
    }

    int sourceNet = 0;
    int sinkNet = 0;
    for (int v = 0; v < n; ++v) {
        sourceNet += flowMatrix[source][v] - flowMatrix[v][source];
        sinkNet += flowMatrix[v][sink] - flowMatrix[sink][v];
    }
    if (sourceNet != reportedFlow || sinkNet != reportedFlow) {
        return res;
    }

    int residual[MAX_V][MAX_V];
    for (int u = 0; u < n; ++u) {
        for (int v = 0; v < n; ++v) {
            residual[u][v] = cap[u][v] - flowMatrix[u][v] + flowMatrix[v][u];
        }
    }

    bool reached[MAX_V];
    for (int i = 0; i < n; ++i) {
        reached[i] = false;
    }
    int queue[MAX_V];
    int head = 0;
    int tail = 0;
    reached[source] = true;
    queue[tail++] = source;
    while (head < tail) {
        int u = queue[head++];
        for (int v = 0; v < n; ++v) {
            if (!reached[v] && residual[u][v] > 0) {
                reached[v] = true;
                queue[tail++] = v;
            }
        }
    }

    if (reached[sink]) {
        return res;
    }

    int minCutCap = 0;
    for (int u = 0; u < n; ++u) {
        if (!reached[u]) {
            continue;
        }
        for (int v = 0; v < n; ++v) {
            if (!reached[v] && cap[u][v] > 0) {
                minCutCap += cap[u][v];
            }
        }
    }

    if (reportedFlow != minCutCap || reportedFlow != ref->flowValue) {
        return res;
    }

    res.valid = true;
    res.optimal = true;
    return res;
}
