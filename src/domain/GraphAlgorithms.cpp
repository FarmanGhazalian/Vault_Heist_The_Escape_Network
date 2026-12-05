#include "GraphAlgorithms.h"

static void copyErrMsg(char* dst, const char* src) {
    int i = 0;
    if (src != nullptr) {
        while (src[i] != '\0' && i < 127) {
            dst[i] = src[i];
            ++i;
        }
    }
    dst[i] = '\0';
}

static void initSnapshot(StateSnapshot& s) {
    s.stepType = STEP_INIT;
    s.visitedCount = 0;
    s.highlightVertex = -1;
    s.highlightEdge = -1;
    s.queueSize = 0;
    s.mstEdgeCount = 0;
    s.cycleFound = false;
    s.cycleEdge = -1;
    s.totalFlow = 0;
    s.bottleneck = 0;
    s.hasError = false;
    s.errorMessage[0] = '\0';
    for (int i = 0; i < MAX_V; ++i) {
        s.visitedVertices[i] = -1;
        s.queueContents[i] = -1;
        s.distances[i] = -1;
        s.parentMap[i] = -1;
        s.discTime[i] = -1;
        s.lowLink[i] = -1;
        s.isArticulation[i] = false;
        s.colour[i] = -1;
        s.mstEdges[i] = -1;
        for (int j = 0; j < MAX_V; ++j) {
            s.flowMatrix[i][j] = 0;
        }
    }
    for (int e = 0; e < MAX_E; ++e) {
        s.isBridge[e] = false;
    }
}

static StateSnapshotList* createSnapshotList(int initialCap) {
    StateSnapshotList* list = new StateSnapshotList;
    list->capacity = (initialCap > 0) ? initialCap : 32;
    list->count = 0;
    list->snapshots = new StateSnapshot[list->capacity];
    return list;
}

static void pushSnapshot(StateSnapshotList* list, const StateSnapshot& s) {
    if (list->count >= list->capacity) {
        int newCap = list->capacity * 2;
        StateSnapshot* nextArr = new StateSnapshot[newCap];
        for (int i = 0; i < list->count; ++i) {
            nextArr[i] = list->snapshots[i];
        }
        delete[] list->snapshots;
        list->snapshots = nextArr;
        list->capacity = newCap;
    }
    list->snapshots[list->count++] = s;
}

static StateSnapshotList* makeErrorList(const char* msg) {
    StateSnapshotList* list = createSnapshotList(2);
    StateSnapshot s;
    initSnapshot(s);
    s.stepType = STEP_ERROR;
    s.hasError = true;
    copyErrMsg(s.errorMessage, msg);
    pushSnapshot(list, s);
    return list;
}

static void fillSnapshotArrays(StateSnapshot& s,
                               int stepType,
                               int highlightV,
                               int highlightE,
                               const int* visitOrder,
                               int visitCount,
                               const int* queueArr,
                               int qStart,
                               int qEnd,
                               const int* dist,
                               const int* parent,
                               const int* disc,
                               bool cycleFound,
                               int cycleEdge,
                               int n) {
    initSnapshot(s);
    s.stepType = stepType;
    s.highlightVertex = highlightV;
    s.highlightEdge = highlightE;
    s.visitedCount = visitCount;
    for (int i = 0; i < visitCount && i < MAX_V; ++i) {
        s.visitedVertices[i] = visitOrder[i];
    }
    int qSize = 0;
    for (int i = qStart; i < qEnd && qSize < MAX_V; ++i) {
        s.queueContents[qSize++] = queueArr[i];
    }
    s.queueSize = qSize;
    for (int i = 0; i < n; ++i) {
        if (dist != nullptr) {
            s.distances[i] = dist[i];
        }
        if (parent != nullptr) {
            s.parentMap[i] = parent[i];
        }
        if (disc != nullptr) {
            s.discTime[i] = disc[i];
        }
    }
    s.cycleFound = cycleFound;
    s.cycleEdge = cycleEdge;
}

StateSnapshotList* GraphAlgorithms::runBFS(Graph* g, int startVertex) {
    if (g == nullptr || startVertex < 0 || startVertex >= g->vertexCount()) {
        return makeErrorList("Invalid graph or start vertex for BFS");
    }

    int n = g->vertexCount();
    bool visited[MAX_V];
    int dist[MAX_V];
    int parent[MAX_V];
    int parentEdge[MAX_V];
    int visitOrder[MAX_V];
    int visitCount = 0;
    int queue[MAX_V * 4];
    int head = 0;
    int tail = 0;
    bool cycleFound = false;
    int cycleEdge = -1;

    for (int i = 0; i < MAX_V; ++i) {
        visited[i] = false;
        dist[i] = -1;
        parent[i] = -1;
        parentEdge[i] = -1;
        visitOrder[i] = -1;
    }

    StateSnapshotList* list = createSnapshotList(64);
    dist[startVertex] = 0;
    queue[tail++] = startVertex;

    StateSnapshot snap;
    fillSnapshotArrays(snap, STEP_INIT, startVertex, -1, visitOrder, visitCount,
                       queue, head, tail, dist, parent, nullptr, cycleFound, cycleEdge, n);
    pushSnapshot(list, snap);

    while (head < tail) {
        int u = queue[head++];
        fillSnapshotArrays(snap, STEP_DEQUEUE, u, -1, visitOrder, visitCount,
                           queue, head, tail, dist, parent, nullptr, cycleFound, cycleEdge, n);
        pushSnapshot(list, snap);

        AdjNode* curr = g->getNeighbours(u);
        while (curr != nullptr) {
            int v = curr->to;
            if (!visited[v] && dist[v] == -1) {
                dist[v] = dist[u] + 1;
                parent[v] = u;
                parentEdge[v] = curr->edgeId;
                queue[tail++] = v;
                fillSnapshotArrays(snap, STEP_ENQUEUE, u, curr->edgeId, visitOrder, visitCount,
                                   queue, head, tail, dist, parent, nullptr, cycleFound, cycleEdge, n);
                pushSnapshot(list, snap);
            } else if (!g->directed() && curr->edgeId != parentEdge[u] && !cycleFound) {
                cycleFound = true;
                cycleEdge = curr->edgeId;
                fillSnapshotArrays(snap, STEP_CYCLE_FOUND, u, curr->edgeId, visitOrder, visitCount,
                                   queue, head, tail, dist, parent, nullptr, cycleFound, cycleEdge, n);
                pushSnapshot(list, snap);
            }
            curr = curr->next;
        }

        visited[u] = true;
        visitOrder[visitCount++] = u;
        fillSnapshotArrays(snap, STEP_VISIT, u, -1, visitOrder, visitCount,
                           queue, head, tail, dist, parent, nullptr, cycleFound, cycleEdge, n);
        pushSnapshot(list, snap);
    }

    fillSnapshotArrays(snap, STEP_DONE, -1, -1, visitOrder, visitCount,
                       queue, head, tail, dist, parent, nullptr, cycleFound, cycleEdge, n);
    pushSnapshot(list, snap);
    return list;
}

StateSnapshotList* GraphAlgorithms::runDFS(Graph* g, int startVertex) {
    if (g == nullptr || startVertex < 0 || startVertex >= g->vertexCount()) {
        return makeErrorList("Invalid graph or start vertex for DFS");
    }

    int n = g->vertexCount();
    bool visited[MAX_V];
    int parent[MAX_V];
    int parentEdge[MAX_V];
    int disc[MAX_V];
    int visitOrder[MAX_V];
    AdjNode* nextEdge[MAX_V];
    int stack[MAX_V * 4];
    int top = 0;
    int visitCount = 0;
    int timeCounter = 0;
    bool cycleFound = false;
    int cycleEdge = -1;

    for (int i = 0; i < MAX_V; ++i) {
        visited[i] = false;
        parent[i] = -1;
        parentEdge[i] = -1;
        disc[i] = -1;
        visitOrder[i] = -1;
        nextEdge[i] = nullptr;
    }

    StateSnapshotList* list = createSnapshotList(64);

    visited[startVertex] = true;
    disc[startVertex] = ++timeCounter;
    visitOrder[visitCount++] = startVertex;
    nextEdge[startVertex] = g->getNeighbours(startVertex);
    stack[top++] = startVertex;

    StateSnapshot snap;
    fillSnapshotArrays(snap, STEP_INIT, startVertex, -1, visitOrder, visitCount,
                       stack, 0, top, nullptr, parent, disc, cycleFound, cycleEdge, n);
    pushSnapshot(list, snap);

    while (top > 0) {
        int u = stack[top - 1];
        AdjNode* curr = nextEdge[u];
        if (curr == nullptr) {
            --top;
            fillSnapshotArrays(snap, STEP_VISIT, u, -1, visitOrder, visitCount,
                               stack, 0, top, nullptr, parent, disc, cycleFound, cycleEdge, n);
            pushSnapshot(list, snap);
        } else {
            nextEdge[u] = curr->next;
            int v = curr->to;
            int eid = curr->edgeId;
            if (!visited[v]) {
                visited[v] = true;
                parent[v] = u;
                parentEdge[v] = eid;
                disc[v] = ++timeCounter;
                visitOrder[visitCount++] = v;
                nextEdge[v] = g->getNeighbours(v);
                stack[top++] = v;
                fillSnapshotArrays(snap, STEP_ENQUEUE, v, eid, visitOrder, visitCount,
                                   stack, 0, top, nullptr, parent, disc, cycleFound, cycleEdge, n);
                pushSnapshot(list, snap);
            } else if (!g->directed() && eid != parentEdge[u] && disc[v] < disc[u]) {
                cycleFound = true;
                cycleEdge = eid;
                fillSnapshotArrays(snap, STEP_CYCLE_FOUND, u, eid, visitOrder, visitCount,
                                   stack, 0, top, nullptr, parent, disc, cycleFound, cycleEdge, n);
                pushSnapshot(list, snap);
            }
        }
    }

    fillSnapshotArrays(snap, STEP_DONE, -1, -1, visitOrder, visitCount,
                       stack, 0, 0, nullptr, parent, disc, cycleFound, cycleEdge, n);
    pushSnapshot(list, snap);
    return list;
}

int GraphAlgorithms::countComponents(Graph* g, int* componentOf) {
    if (g == nullptr || componentOf == nullptr) {
        return 0;
    }
    int n = g->vertexCount();
    for (int i = 0; i < n; ++i) {
        componentOf[i] = -1;
    }

    int compCount = 0;
    int queue[MAX_V];
    for (int s = 0; s < n; ++s) {
        if (componentOf[s] == -1) {
            int head = 0;
            int tail = 0;
            componentOf[s] = compCount;
            queue[tail++] = s;
            while (head < tail) {
                int u = queue[head++];
                AdjNode* curr = g->getNeighbours(u);
                while (curr != nullptr) {
                    int v = curr->to;
                    if (componentOf[v] == -1) {
                        componentOf[v] = compCount;
                        queue[tail++] = v;
                    }
                    curr = curr->next;
                }
            }
            ++compCount;
        }
    }
    return compCount;
}

struct DijkstraHeapNode {
    int dist;
    int vertex;
};

static bool dijkstraHeapLess(const DijkstraHeapNode& a, const DijkstraHeapNode& b) {
    if (a.dist != b.dist) {
        return a.dist < b.dist;
    }
    return a.vertex < b.vertex;
}

static void dijkstraHeapPush(DijkstraHeapNode* heap, int& heapSize, int maxCap, int dist, int vertex) {
    if (heapSize >= maxCap) {
        return;
    }
    int idx = heapSize++;
    heap[idx].dist = dist;
    heap[idx].vertex = vertex;
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (dijkstraHeapLess(heap[idx], heap[parent])) {
            DijkstraHeapNode tmp = heap[idx];
            heap[idx] = heap[parent];
            heap[parent] = tmp;
            idx = parent;
        } else {
            break;
        }
    }
}

static DijkstraHeapNode dijkstraHeapPop(DijkstraHeapNode* heap, int& heapSize) {
    DijkstraHeapNode top = heap[0];
    --heapSize;
    if (heapSize > 0) {
        heap[0] = heap[heapSize];
        int idx = 0;
        while (true) {
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int smallest = idx;
            if (left < heapSize && dijkstraHeapLess(heap[left], heap[smallest])) {
                smallest = left;
            }
            if (right < heapSize && dijkstraHeapLess(heap[right], heap[smallest])) {
                smallest = right;
            }
            if (smallest != idx) {
                DijkstraHeapNode tmp = heap[idx];
                heap[idx] = heap[smallest];
                heap[smallest] = tmp;
                idx = smallest;
            } else {
                break;
            }
        }
    }
    return top;
}

static int collectOpenVertices(const int* dist, const bool* settled, int n, int* outQueue) {
    int count = 0;
    for (int i = 0; i < n && count < MAX_V; ++i) {
        if (!settled[i] && dist[i] < INF_DIST) {
            outQueue[count++] = i;
        }
    }
    return count;
}

StateSnapshotList* GraphAlgorithms::runDijkstra(Graph* g, int source) {
    if (g == nullptr || source < 0 || source >= g->vertexCount()) {
        return makeErrorList("Invalid graph or source vertex for Dijkstra");
    }

    for (int e = 0; e < g->edgeCount(); ++e) {
        const Edge* edge = g->getEdge(e);
        if (edge != nullptr && edge->weight < 0) {
            return makeErrorList("Dijkstra requires non-negative edge weights");
        }
    }

    int n = g->vertexCount();
    int dist[MAX_V];
    int parent[MAX_V];
    bool settled[MAX_V];
    int settledOrder[MAX_V];
    int settledCount = 0;

    for (int i = 0; i < MAX_V; ++i) {
        dist[i] = INF_DIST;
        parent[i] = -1;
        settled[i] = false;
        settledOrder[i] = -1;
    }

    const int HEAP_CAP = MAX_E * 4 + MAX_V + 16;
    DijkstraHeapNode heap[MAX_E * 4 + MAX_V + 16];
    int heapSize = 0;

    dist[source] = 0;
    dijkstraHeapPush(heap, heapSize, HEAP_CAP, 0, source);

    StateSnapshotList* list = createSnapshotList(64);
    int openVerts[MAX_V];
    int openCount = collectOpenVertices(dist, settled, n, openVerts);

    StateSnapshot snap;
    fillSnapshotArrays(snap, STEP_INIT, source, -1, settledOrder, settledCount,
                       openVerts, 0, openCount, dist, parent, nullptr, false, -1, n);
    pushSnapshot(list, snap);

    while (heapSize > 0) {
        DijkstraHeapNode top = dijkstraHeapPop(heap, heapSize);
        int u = top.vertex;
        if (settled[u] || top.dist != dist[u]) {
            continue;
        }

        settled[u] = true;
        settledOrder[settledCount++] = u;
        openCount = collectOpenVertices(dist, settled, n, openVerts);
        fillSnapshotArrays(snap, STEP_SETTLE, u, -1, settledOrder, settledCount,
                           openVerts, 0, openCount, dist, parent, nullptr, false, -1, n);
        pushSnapshot(list, snap);

        AdjNode* curr = g->getNeighbours(u);
        while (curr != nullptr) {
            int v = curr->to;
            if (!settled[v] && dist[u] != INF_DIST && dist[u] + curr->weight < dist[v]) {
                dist[v] = dist[u] + curr->weight;
                parent[v] = u;
                dijkstraHeapPush(heap, heapSize, HEAP_CAP, dist[v], v);
                openCount = collectOpenVertices(dist, settled, n, openVerts);
                fillSnapshotArrays(snap, STEP_RELAX, v, curr->edgeId, settledOrder, settledCount,
                                   openVerts, 0, openCount, dist, parent, nullptr, false, -1, n);
                pushSnapshot(list, snap);
            }
            curr = curr->next;
        }
    }

    fillSnapshotArrays(snap, STEP_DONE, -1, -1, settledOrder, settledCount,
                       openVerts, 0, 0, dist, parent, nullptr, false, -1, n);
    pushSnapshot(list, snap);
    return list;
}

int GraphAlgorithms::reconstructPath(const int* parentMap, int source, int target, int* outPath) {
    if (parentMap == nullptr || outPath == nullptr ||
        source < 0 || source >= MAX_V || target < 0 || target >= MAX_V) {
        return 0;
    }
    if (source == target) {
        outPath[0] = source;
        return 1;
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
        return 0;
    }
    for (int i = 0; i < len; ++i) {
        outPath[i] = rev[len - 1 - i];
    }
    return len;
}

static bool bfRelaxEdge(int u, int v, int w, int* dist, int* parent) {
    if (dist[u] != INF_DIST && dist[u] + w < dist[v]) {
        dist[v] = dist[u] + w;
        parent[v] = u;
        return true;
    }
    return false;
}

StateSnapshotList* GraphAlgorithms::runBellmanFord(Graph* g, int source) {
    if (g == nullptr || source < 0 || source >= g->vertexCount()) {
        return makeErrorList("Invalid graph or source vertex for Bellman-Ford");
    }

    int n = g->vertexCount();
    int m = g->edgeCount();
    int dist[MAX_V];
    int parent[MAX_V];
    int dummyVisited[MAX_V];

    for (int i = 0; i < MAX_V; ++i) {
        dist[i] = INF_DIST;
        parent[i] = -1;
        dummyVisited[i] = -1;
    }
    dist[source] = 0;

    StateSnapshotList* list = createSnapshotList(64);
    StateSnapshot snap;
    int passInfo[1] = {0};
    fillSnapshotArrays(snap, STEP_INIT, source, -1, dummyVisited, 0,
                       passInfo, 0, 1, dist, parent, nullptr, false, -1, n);
    pushSnapshot(list, snap);

    for (int pass = 1; pass <= n - 1; ++pass) {
        passInfo[0] = pass;
        for (int e = 0; e < m; ++e) {
            const Edge* edge = g->getEdge(e);
            if (edge == nullptr) {
                continue;
            }
            if (bfRelaxEdge(edge->from, edge->to, edge->weight, dist, parent)) {
                fillSnapshotArrays(snap, STEP_RELAX, edge->to, e, dummyVisited, 0,
                                   passInfo, 0, 1, dist, parent, nullptr, false, -1, n);
                pushSnapshot(list, snap);
            }
            if (!edge->directed && bfRelaxEdge(edge->to, edge->from, edge->weight, dist, parent)) {
                fillSnapshotArrays(snap, STEP_RELAX, edge->from, e, dummyVisited, 0,
                                   passInfo, 0, 1, dist, parent, nullptr, false, -1, n);
                pushSnapshot(list, snap);
            }
        }
        fillSnapshotArrays(snap, STEP_PASS_END, -1, -1, dummyVisited, 0,
                           passInfo, 0, 1, dist, parent, nullptr, false, -1, n);
        pushSnapshot(list, snap);
    }

    bool negCycle = false;
    int negEdge = -1;
    int negVert = -1;
    for (int e = 0; e < m; ++e) {
        const Edge* edge = g->getEdge(e);
        if (edge == nullptr) {
            continue;
        }
        if (dist[edge->from] != INF_DIST && dist[edge->from] + edge->weight < dist[edge->to]) {
            negCycle = true;
            negEdge = e;
            negVert = edge->to;
            break;
        }
        if (!edge->directed && dist[edge->to] != INF_DIST && dist[edge->to] + edge->weight < dist[edge->from]) {
            negCycle = true;
            negEdge = e;
            negVert = edge->from;
            break;
        }
    }

    if (negCycle) {
        passInfo[0] = n;
        fillSnapshotArrays(snap, STEP_CYCLE_FOUND, negVert, negEdge, dummyVisited, 0,
                           passInfo, 0, 1, dist, parent, nullptr, true, negEdge, n);
        snap.hasError = true;
        copyErrMsg(snap.errorMessage, "Reachable negative cycle detected");
        pushSnapshot(list, snap);
    }

    fillSnapshotArrays(snap, STEP_DONE, -1, -1, dummyVisited, 0,
                       passInfo, 0, 0, dist, parent, nullptr, negCycle, negEdge, n);
    snap.hasError = negCycle;
    if (negCycle) {
        copyErrMsg(snap.errorMessage, "Reachable negative cycle detected");
    }
    pushSnapshot(list, snap);
    return list;
}

int GraphAlgorithms::findParent(int* parent, int x) {
    if (parent[x] == x) {
        return x;
    }
    parent[x] = findParent(parent, parent[x]);
    return parent[x];
}

bool GraphAlgorithms::unionSets(int* parent, int* rank, int a, int b) {
    int ra = findParent(parent, a);
    int rb = findParent(parent, b);
    if (ra == rb) {
        return false;
    }
    if (rank[ra] < rank[rb]) {
        parent[ra] = rb;
    } else if (rank[ra] > rank[rb]) {
        parent[rb] = ra;
    } else {
        parent[rb] = ra;
        ++rank[ra];
    }
    return true;
}

static void fillKruskalSnapshot(StateSnapshot& s,
                                int stepType,
                                int highlightV,
                                int highlightE,
                                const int* mstEdges,
                                int mstCount,
                                int* ufParent,
                                const int* sortedEdges,
                                int edgeCount,
                                int n) {
    initSnapshot(s);
    s.stepType = stepType;
    s.highlightVertex = highlightV;
    s.highlightEdge = highlightE;
    s.mstEdgeCount = mstCount;
    for (int i = 0; i < mstCount && i < MAX_V; ++i) {
        s.mstEdges[i] = mstEdges[i];
    }
    for (int i = 0; i < n; ++i) {
        s.distances[i] = GraphAlgorithms::findParent(ufParent, i);
    }
    int qCount = (edgeCount < MAX_V) ? edgeCount : MAX_V;
    s.queueSize = qCount;
    for (int i = 0; i < qCount; ++i) {
        s.queueContents[i] = sortedEdges[i];
    }
}

StateSnapshotList* GraphAlgorithms::runKruskal(Graph* g) {
    if (g == nullptr || g->vertexCount() <= 0) {
        return makeErrorList("Invalid graph for Kruskal");
    }
    if (g->directed()) {
        return makeErrorList("Kruskal requires an undirected graph");
    }

    int n = g->vertexCount();
    int m = g->edgeCount();
    int sortedEdges[MAX_E];
    for (int i = 0; i < m; ++i) {
        sortedEdges[i] = i;
    }

    for (int i = 1; i < m; ++i) {
        int keyId = sortedEdges[i];
        int keyW = g->getEdge(keyId)->weight;
        int j = i - 1;
        while (j >= 0) {
            int curId = sortedEdges[j];
            int curW = g->getEdge(curId)->weight;
            if (curW > keyW || (curW == keyW && curId > keyId)) {
                sortedEdges[j + 1] = curId;
                --j;
            } else {
                break;
            }
        }
        sortedEdges[j + 1] = keyId;
    }

    int ufParent[MAX_V];
    int ufRank[MAX_V];
    for (int i = 0; i < n; ++i) {
        ufParent[i] = i;
        ufRank[i] = 0;
    }

    int mstEdges[MAX_V];
    int mstCount = 0;

    StateSnapshotList* list = createSnapshotList(64);
    StateSnapshot snap;
    fillKruskalSnapshot(snap, STEP_INIT, -1, -1, mstEdges, mstCount, ufParent, sortedEdges, m, n);
    pushSnapshot(list, snap);

    for (int i = 0; i < m; ++i) {
        int eid = sortedEdges[i];
        const Edge* edge = g->getEdge(eid);
        if (edge == nullptr) {
            continue;
        }
        if (unionSets(ufParent, ufRank, edge->from, edge->to)) {
            mstEdges[mstCount++] = eid;
            fillKruskalSnapshot(snap, STEP_ACCEPT, edge->from, eid, mstEdges, mstCount, ufParent, sortedEdges, m, n);
            pushSnapshot(list, snap);
            if (mstCount == n - 1) {
                break;
            }
        } else {
            fillKruskalSnapshot(snap, STEP_REJECT, edge->from, eid, mstEdges, mstCount, ufParent, sortedEdges, m, n);
            pushSnapshot(list, snap);
        }
    }

    bool disconnected = (n > 1 && mstCount < n - 1);
    fillKruskalSnapshot(snap, STEP_DONE, -1, -1, mstEdges, mstCount, ufParent, sortedEdges, m, n);
    snap.hasError = disconnected;
    if (disconnected) {
        copyErrMsg(snap.errorMessage, "Graph is disconnected: minimum spanning forest produced");
    }
    pushSnapshot(list, snap);
    return list;
}

struct PrimHeapNode {
    int weight;
    int edgeId;
    int to;
    int from;
};

static bool primHeapLess(const PrimHeapNode& a, const PrimHeapNode& b) {
    if (a.weight != b.weight) {
        return a.weight < b.weight;
    }
    return a.edgeId < b.edgeId;
}

static void primHeapPush(PrimHeapNode* heap, int& heapSize, int maxCap, int weight, int edgeId, int from, int to) {
    if (heapSize >= maxCap) {
        return;
    }
    int idx = heapSize++;
    heap[idx].weight = weight;
    heap[idx].edgeId = edgeId;
    heap[idx].from = from;
    heap[idx].to = to;
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (primHeapLess(heap[idx], heap[parent])) {
            PrimHeapNode tmp = heap[idx];
            heap[idx] = heap[parent];
            heap[parent] = tmp;
            idx = parent;
        } else {
            break;
        }
    }
}

static PrimHeapNode primHeapPop(PrimHeapNode* heap, int& heapSize) {
    PrimHeapNode top = heap[0];
    --heapSize;
    if (heapSize > 0) {
        heap[0] = heap[heapSize];
        int idx = 0;
        while (true) {
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int smallest = idx;
            if (left < heapSize && primHeapLess(heap[left], heap[smallest])) {
                smallest = left;
            }
            if (right < heapSize && primHeapLess(heap[right], heap[smallest])) {
                smallest = right;
            }
            if (smallest != idx) {
                PrimHeapNode tmp = heap[idx];
                heap[idx] = heap[smallest];
                heap[smallest] = tmp;
                idx = smallest;
            } else {
                break;
            }
        }
    }
    return top;
}

static int collectPrimCandidates(const Graph* g, const bool* inTree, int* outEdges) {
    int count = 0;
    for (int e = 0; e < g->edgeCount() && count < MAX_V; ++e) {
        const Edge* edge = g->getEdge(e);
        if (edge != nullptr && (inTree[edge->from] != inTree[edge->to])) {
            outEdges[count++] = e;
        }
    }
    for (int i = 1; i < count; ++i) {
        int keyId = outEdges[i];
        int keyW = g->getEdge(keyId)->weight;
        int j = i - 1;
        while (j >= 0) {
            int curId = outEdges[j];
            int curW = g->getEdge(curId)->weight;
            if (curW > keyW || (curW == keyW && curId > keyId)) {
                outEdges[j + 1] = curId;
                --j;
            } else {
                break;
            }
        }
        outEdges[j + 1] = keyId;
    }
    return count;
}

static void fillPrimSnapshot(StateSnapshot& s,
                             int stepType,
                             int highlightV,
                             int highlightE,
                             const int* treeVerts,
                             int treeCount,
                             const int* mstEdges,
                             int mstCount,
                             const int* candidates,
                             int candCount) {
    initSnapshot(s);
    s.stepType = stepType;
    s.highlightVertex = highlightV;
    s.highlightEdge = highlightE;
    s.visitedCount = treeCount;
    for (int i = 0; i < treeCount && i < MAX_V; ++i) {
        s.visitedVertices[i] = treeVerts[i];
    }
    s.mstEdgeCount = mstCount;
    for (int i = 0; i < mstCount && i < MAX_V; ++i) {
        s.mstEdges[i] = mstEdges[i];
    }
    s.queueSize = (candCount < MAX_V) ? candCount : MAX_V;
    for (int i = 0; i < s.queueSize; ++i) {
        s.queueContents[i] = candidates[i];
    }
}

StateSnapshotList* GraphAlgorithms::runPrim(Graph* g, int startVertex) {
    if (g == nullptr || startVertex < 0 || startVertex >= g->vertexCount()) {
        return makeErrorList("Invalid graph or start vertex for Prim");
    }
    if (g->directed()) {
        return makeErrorList("Prim requires an undirected graph");
    }

    int n = g->vertexCount();
    bool inTree[MAX_V];
    int treeVerts[MAX_V];
    int treeCount = 0;
    int mstEdges[MAX_V];
    int mstCount = 0;
    int candidates[MAX_V];

    for (int i = 0; i < MAX_V; ++i) {
        inTree[i] = false;
        treeVerts[i] = -1;
        mstEdges[i] = -1;
    }

    const int HEAP_CAP = MAX_E * 4 + MAX_V + 16;
    PrimHeapNode heap[MAX_E * 4 + MAX_V + 16];
    int heapSize = 0;

    inTree[startVertex] = true;
    treeVerts[treeCount++] = startVertex;

    AdjNode* initNbr = g->getNeighbours(startVertex);
    while (initNbr != nullptr) {
        if (!inTree[initNbr->to]) {
            primHeapPush(heap, heapSize, HEAP_CAP, initNbr->weight, initNbr->edgeId, startVertex, initNbr->to);
        }
        initNbr = initNbr->next;
    }

    StateSnapshotList* list = createSnapshotList(64);
    StateSnapshot snap;
    int candCount = collectPrimCandidates(g, inTree, candidates);
    fillPrimSnapshot(snap, STEP_INIT, startVertex, -1, treeVerts, treeCount, mstEdges, mstCount, candidates, candCount);
    pushSnapshot(list, snap);

    while (heapSize > 0 && mstCount < n - 1) {
        PrimHeapNode top = primHeapPop(heap, heapSize);
        if (inTree[top.to]) {
            continue;
        }
        inTree[top.to] = true;
        treeVerts[treeCount++] = top.to;
        mstEdges[mstCount++] = top.edgeId;

        AdjNode* curr = g->getNeighbours(top.to);
        while (curr != nullptr) {
            if (!inTree[curr->to]) {
                primHeapPush(heap, heapSize, HEAP_CAP, curr->weight, curr->edgeId, top.to, curr->to);
            }
            curr = curr->next;
        }

        candCount = collectPrimCandidates(g, inTree, candidates);
        fillPrimSnapshot(snap, STEP_ACCEPT, top.to, top.edgeId, treeVerts, treeCount, mstEdges, mstCount, candidates, candCount);
        pushSnapshot(list, snap);
    }

    bool disconnected = (n > 1 && mstCount < n - 1);
    candCount = collectPrimCandidates(g, inTree, candidates);
    fillPrimSnapshot(snap, STEP_DONE, -1, -1, treeVerts, treeCount, mstEdges, mstCount, candidates, candCount);
    snap.hasError = disconnected;
    if (disconnected) {
        copyErrMsg(snap.errorMessage, "Graph is disconnected: minimum spanning forest produced");
    }
    pushSnapshot(list, snap);
    return list;
}

StateSnapshotList* GraphAlgorithms::runKahnTopologicalSort(Graph* g) {
    if (g == nullptr || g->vertexCount() <= 0) {
        return makeErrorList("Invalid graph for topological sort");
    }
    if (!g->directed()) {
        return makeErrorList("Topological sort requires a directed graph");
    }

    int n = g->vertexCount();
    int inDeg[MAX_V];
    int order[MAX_V];
    int orderCount = 0;
    int queue[MAX_V * 4];
    int head = 0;
    int tail = 0;

    for (int i = 0; i < MAX_V; ++i) {
        inDeg[i] = 0;
        order[i] = -1;
    }

    for (int u = 0; u < n; ++u) {
        AdjNode* curr = g->getNeighbours(u);
        while (curr != nullptr) {
            ++inDeg[curr->to];
            curr = curr->next;
        }
    }

    for (int v = 0; v < n; ++v) {
        if (inDeg[v] == 0) {
            queue[tail++] = v;
        }
    }

    StateSnapshotList* list = createSnapshotList(64);
    StateSnapshot snap;
    fillSnapshotArrays(snap, STEP_INIT, -1, -1, order, orderCount,
                       queue, head, tail, inDeg, nullptr, nullptr, false, -1, n);
    pushSnapshot(list, snap);

    while (head < tail) {
        int u = queue[head++];
        order[orderCount++] = u;
        fillSnapshotArrays(snap, STEP_VISIT, u, -1, order, orderCount,
                           queue, head, tail, inDeg, nullptr, nullptr, false, -1, n);
        pushSnapshot(list, snap);

        AdjNode* curr = g->getNeighbours(u);
        while (curr != nullptr) {
            int v = curr->to;
            --inDeg[v];
            if (inDeg[v] == 0) {
                queue[tail++] = v;
            }
            fillSnapshotArrays(snap, STEP_RELAX, v, curr->edgeId, order, orderCount,
                               queue, head, tail, inDeg, nullptr, nullptr, false, -1, n);
            pushSnapshot(list, snap);
            curr = curr->next;
        }
    }

    bool hasCycle = (orderCount < n);
    fillSnapshotArrays(snap, STEP_DONE, -1, -1, order, orderCount,
                       queue, head, tail, inDeg, nullptr, nullptr, hasCycle, -1, n);
    snap.hasError = hasCycle;
    if (hasCycle) {
        copyErrMsg(snap.errorMessage, "Cycle detected: topological ordering impossible");
    }
    pushSnapshot(list, snap);
    return list;
}

static void fillBipartiteSnapshot(StateSnapshot& s,
                                  int stepType,
                                  int highlightV,
                                  int highlightE,
                                  const int* coloredOrder,
                                  int coloredCount,
                                  const int* queueArr,
                                  int qStart,
                                  int qEnd,
                                  const int* colour,
                                  const int* parent,
                                  bool conflict,
                                  int conflictEdge,
                                  int n) {
    fillSnapshotArrays(s, stepType, highlightV, highlightE, coloredOrder, coloredCount,
                       queueArr, qStart, qEnd, nullptr, parent, nullptr, conflict, conflictEdge, n);
    for (int i = 0; i < n; ++i) {
        s.colour[i] = colour[i];
    }
}

StateSnapshotList* GraphAlgorithms::runBipartiteBFS(Graph* g) {
    if (g == nullptr || g->vertexCount() <= 0) {
        return makeErrorList("Invalid graph for bipartite check");
    }
    if (g->directed()) {
        return makeErrorList("Bipartite BFS requires an undirected graph");
    }

    int n = g->vertexCount();
    int colour[MAX_V];
    int parent[MAX_V];
    int coloredOrder[MAX_V];
    int coloredCount = 0;
    int queue[MAX_V * 4];
    int head = 0;
    int tail = 0;

    for (int i = 0; i < MAX_V; ++i) {
        colour[i] = -1;
        parent[i] = -1;
        coloredOrder[i] = -1;
    }

    StateSnapshotList* list = createSnapshotList(64);
    StateSnapshot snap;
    fillBipartiteSnapshot(snap, STEP_INIT, -1, -1, coloredOrder, coloredCount,
                          queue, head, tail, colour, parent, false, -1, n);
    pushSnapshot(list, snap);

    bool conflict = false;
    int conflictEdge = -1;

    for (int s = 0; s < n && !conflict; ++s) {
        if (colour[s] != -1) {
            continue;
        }
        colour[s] = 0;
        coloredOrder[coloredCount++] = s;
        head = 0;
        tail = 0;
        queue[tail++] = s;

        fillBipartiteSnapshot(snap, STEP_ENQUEUE, s, -1, coloredOrder, coloredCount,
                              queue, head, tail, colour, parent, false, -1, n);
        pushSnapshot(list, snap);

        while (head < tail && !conflict) {
            int u = queue[head++];
            AdjNode* curr = g->getNeighbours(u);
            while (curr != nullptr) {
                int v = curr->to;
                if (colour[v] == -1) {
                    colour[v] = 1 - colour[u];
                    parent[v] = u;
                    coloredOrder[coloredCount++] = v;
                    queue[tail++] = v;
                    fillBipartiteSnapshot(snap, STEP_VISIT, v, curr->edgeId, coloredOrder, coloredCount,
                                          queue, head, tail, colour, parent, false, -1, n);
                    pushSnapshot(list, snap);
                } else if (colour[v] == colour[u]) {
                    conflict = true;
                    conflictEdge = curr->edgeId;
                    fillBipartiteSnapshot(snap, STEP_CYCLE_FOUND, v, conflictEdge, coloredOrder, coloredCount,
                                          queue, head, tail, colour, parent, true, conflictEdge, n);
                    snap.hasError = true;
                    copyErrMsg(snap.errorMessage, "Conflict: odd cycle detected, graph is not bipartite");
                    pushSnapshot(list, snap);
                    break;
                }
                curr = curr->next;
            }
        }
    }

    fillBipartiteSnapshot(snap, STEP_DONE, -1, -1, coloredOrder, coloredCount,
                          queue, head, tail, colour, parent, conflict, conflictEdge, n);
    snap.hasError = conflict;
    if (conflict) {
        copyErrMsg(snap.errorMessage, "Conflict: odd cycle detected, graph is not bipartite");
    }
    pushSnapshot(list, snap);
    return list;
}

struct TarjanState {
    int n;
    int m;
    int timer;
    int disc[MAX_V];
    int low[MAX_V];
    int parent[MAX_V];
    bool isBridge[MAX_E];
    bool isArtic[MAX_V];
    int visitOrder[MAX_V];
    int visitCount;
    StateSnapshotList* list;
};

static void emitTarjanSnapshot(TarjanState& st, int stepType, int highlightV, int highlightE) {
    StateSnapshot snap;
    initSnapshot(snap);
    snap.stepType = stepType;
    snap.highlightVertex = highlightV;
    snap.highlightEdge = highlightE;
    snap.visitedCount = st.visitCount;
    for (int i = 0; i < st.visitCount && i < MAX_V; ++i) {
        snap.visitedVertices[i] = st.visitOrder[i];
    }
    for (int i = 0; i < st.n; ++i) {
        snap.discTime[i] = st.disc[i];
        snap.lowLink[i] = st.low[i];
        snap.parentMap[i] = st.parent[i];
        snap.isArticulation[i] = st.isArtic[i];
    }
    for (int e = 0; e < st.m; ++e) {
        snap.isBridge[e] = st.isBridge[e];
    }
    pushSnapshot(st.list, snap);
}

static void tarjanDFS(Graph* g, int u, int parentEdgeId, TarjanState& st) {
    st.disc[u] = st.low[u] = ++st.timer;
    st.visitOrder[st.visitCount++] = u;
    int children = 0;

    emitTarjanSnapshot(st, STEP_VISIT, u, parentEdgeId);

    AdjNode* curr = g->getNeighbours(u);
    while (curr != nullptr) {
        int v = curr->to;
        int eid = curr->edgeId;
        if (eid == parentEdgeId) {
            curr = curr->next;
            continue;
        }
        if (st.disc[v] != -1) {
            if (st.disc[v] < st.low[u]) {
                st.low[u] = st.disc[v];
            }
            emitTarjanSnapshot(st, STEP_RELAX, u, eid);
        } else {
            ++children;
            st.parent[v] = u;
            tarjanDFS(g, v, eid, st);
            if (st.low[v] < st.low[u]) {
                st.low[u] = st.low[v];
            }
            if (parentEdgeId != -1 && st.low[v] >= st.disc[u]) {
                st.isArtic[u] = true;
            }
            if (st.low[v] > st.disc[u]) {
                st.isBridge[eid] = true;
                emitTarjanSnapshot(st, STEP_ACCEPT, u, eid);
            } else {
                emitTarjanSnapshot(st, STEP_RELAX, u, eid);
            }
        }
        curr = curr->next;
    }

    if (parentEdgeId == -1 && children > 1) {
        st.isArtic[u] = true;
        emitTarjanSnapshot(st, STEP_ACCEPT, u, -1);
    }
}

StateSnapshotList* GraphAlgorithms::runBridgesArticulation(Graph* g) {
    if (g == nullptr || g->vertexCount() <= 0) {
        return makeErrorList("Invalid graph for bridges and articulation points");
    }
    if (g->directed()) {
        return makeErrorList("Bridges/articulation points require an undirected graph");
    }

    TarjanState st;
    st.n = g->vertexCount();
    st.m = g->edgeCount();
    st.timer = 0;
    st.visitCount = 0;
    st.list = createSnapshotList(64);

    for (int i = 0; i < MAX_V; ++i) {
        st.disc[i] = -1;
        st.low[i] = -1;
        st.parent[i] = -1;
        st.isArtic[i] = false;
        st.visitOrder[i] = -1;
    }
    for (int e = 0; e < MAX_E; ++e) {
        st.isBridge[e] = false;
    }

    emitTarjanSnapshot(st, STEP_INIT, -1, -1);

    for (int s = 0; s < st.n; ++s) {
        if (st.disc[s] == -1) {
            tarjanDFS(g, s, -1, st);
        }
    }

    emitTarjanSnapshot(st, STEP_DONE, -1, -1);
    return st.list;
}

static void fillFlowSnapshot(StateSnapshot& s,
                             int stepType,
                             int highlightV,
                             const int* augPath,
                             int augLen,
                             const int flow[MAX_V][MAX_V],
                             const int cutSide[MAX_V],
                             int totalFlow,
                             int bottleneck,
                             int n) {
    initSnapshot(s);
    s.stepType = stepType;
    s.highlightVertex = highlightV;
    s.totalFlow = totalFlow;
    s.bottleneck = bottleneck;
    s.visitedCount = augLen;
    for (int i = 0; i < augLen && i < MAX_V; ++i) {
        s.visitedVertices[i] = augPath[i];
    }
    for (int i = 0; i < n; ++i) {
        if (cutSide != nullptr) {
            s.colour[i] = cutSide[i];
        }
        for (int j = 0; j < n; ++j) {
            s.flowMatrix[i][j] = flow[i][j];
        }
    }
}

StateSnapshotList* GraphAlgorithms::runEdmondsKarp(Graph* g, int source, int sink) {
    if (g == nullptr || g->vertexCount() <= 0 ||
        source < 0 || source >= g->vertexCount() ||
        sink < 0 || sink >= g->vertexCount() ||
        source == sink) {
        return makeErrorList("Invalid graph, source, or sink for Edmonds-Karp");
    }
    if (!g->directed()) {
        return makeErrorList("Edmonds-Karp requires a directed capacity network");
    }

    int n = g->vertexCount();
    int cap[MAX_V][MAX_V];
    int residual[MAX_V][MAX_V];
    int flow[MAX_V][MAX_V];
    for (int i = 0; i < MAX_V; ++i) {
        for (int j = 0; j < MAX_V; ++j) {
            cap[i][j] = 0;
            residual[i][j] = 0;
            flow[i][j] = 0;
        }
    }

    for (int e = 0; e < g->edgeCount(); ++e) {
        const Edge* edge = g->getEdge(e);
        if (edge != nullptr && edge->capacity > 0) {
            cap[edge->from][edge->to] += edge->capacity;
            residual[edge->from][edge->to] += edge->capacity;
        }
    }

    StateSnapshotList* list = createSnapshotList(64);
    StateSnapshot snap;
    int emptyPath[MAX_V];
    int cutSide[MAX_V];
    for (int i = 0; i < MAX_V; ++i) {
        emptyPath[i] = -1;
        cutSide[i] = 0;
    }

    int totalFlow = 0;
    fillFlowSnapshot(snap, STEP_INIT, source, emptyPath, 0, flow, cutSide, totalFlow, 0, n);
    pushSnapshot(list, snap);

    int parent[MAX_V];
    int queue[MAX_V];

    while (true) {
        for (int i = 0; i < n; ++i) {
            parent[i] = -1;
        }
        int head = 0;
        int tail = 0;
        parent[source] = source;
        queue[tail++] = source;

        while (head < tail && parent[sink] == -1) {
            int u = queue[head++];
            for (int v = 0; v < n; ++v) {
                if (parent[v] == -1 && residual[u][v] > 0) {
                    parent[v] = u;
                    queue[tail++] = v;
                    if (v == sink) {
                        break;
                    }
                }
            }
        }

        if (parent[sink] == -1) {
            break;
        }

        int bottleneck = INF_DIST;
        int revPath[MAX_V];
        int pathLen = 0;
        int curr = sink;
        while (curr != source && pathLen < MAX_V) {
            int p = parent[curr];
            if (residual[p][curr] < bottleneck) {
                bottleneck = residual[p][curr];
            }
            revPath[pathLen++] = curr;
            curr = p;
        }
        revPath[pathLen++] = source;

        int augPath[MAX_V];
        for (int i = 0; i < pathLen; ++i) {
            augPath[i] = revPath[pathLen - 1 - i];
        }

        curr = sink;
        while (curr != source) {
            int p = parent[curr];
            residual[p][curr] -= bottleneck;
            residual[curr][p] += bottleneck;
            if (cap[p][curr] > 0) {
                flow[p][curr] += bottleneck;
            } else {
                flow[curr][p] -= bottleneck;
            }
            curr = p;
        }
        totalFlow += bottleneck;

        fillFlowSnapshot(snap, STEP_ACCEPT, sink, augPath, pathLen, flow, cutSide, totalFlow, bottleneck, n);
        pushSnapshot(list, snap);
    }

    bool reached[MAX_V];
    for (int i = 0; i < n; ++i) {
        reached[i] = false;
        cutSide[i] = 0;
    }
    int head = 0;
    int tail = 0;
    reached[source] = true;
    cutSide[source] = 1;
    queue[tail++] = source;
    while (head < tail) {
        int u = queue[head++];
        for (int v = 0; v < n; ++v) {
            if (!reached[v] && residual[u][v] > 0) {
                reached[v] = true;
                cutSide[v] = 1;
                queue[tail++] = v;
            }
        }
    }

    fillFlowSnapshot(snap, STEP_DONE, -1, emptyPath, 0, flow, cutSide, totalFlow, 0, n);
    pushSnapshot(list, snap);
    return list;
}
