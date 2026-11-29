#include "Graph.h"

Graph::Graph(bool directed)
    : numVertices(0), numEdges(0), isDirected(directed) {
    for (int i = 0; i < MAX_V; ++i) {
        adjList[i] = nullptr;
        vertices[i].id = -1;
        vertices[i].label[0] = '\0';
        vertices[i].x = 0.0f;
        vertices[i].y = 0.0f;
    }
    for (int i = 0; i < MAX_E; ++i) {
        edges[i].id = -1;
        edges[i].from = -1;
        edges[i].to = -1;
        edges[i].weight = 0;
        edges[i].capacity = 0;
        edges[i].directed = directed;
    }
}

Graph::~Graph() {
    for (int i = 0; i < MAX_V; ++i) {
        AdjNode* curr = adjList[i];
        while (curr != nullptr) {
            AdjNode* next = curr->next;
            delete curr;
            curr = next;
        }
        adjList[i] = nullptr;
    }
}

int Graph::addVertex(const char* label, float x, float y) {
    if (numVertices >= MAX_V) {
        return -1;
    }

    int id = numVertices;
    vertices[id].id = id;
    vertices[id].x = x;
    vertices[id].y = y;

    int i = 0;
    if (label != nullptr) {
        while (label[i] != '\0' && i < 31) {
            vertices[id].label[i] = label[i];
            ++i;
        }
    }
    vertices[id].label[i] = '\0';

    ++numVertices;
    return id;
}

void Graph::appendAdjNode(int u, int v, int edgeId, int weight, int capacity) {
    AdjNode* node = new AdjNode;
    node->to = v;
    node->edgeId = edgeId;
    node->weight = weight;
    node->capacity = capacity;
    node->next = nullptr;

    if (adjList[u] == nullptr) {
        adjList[u] = node;
    } else {
        AdjNode* curr = adjList[u];
        while (curr->next != nullptr) {
            curr = curr->next;
        }
        curr->next = node;
    }
}

int Graph::addEdge(int from, int to, int weight, int capacity) {
    if (numEdges >= MAX_E) {
        return -1;
    }
    if (from < 0 || from >= numVertices || to < 0 || to >= numVertices) {
        return -1;
    }

    int id = numEdges;
    edges[id].id = id;
    edges[id].from = from;
    edges[id].to = to;
    edges[id].weight = weight;
    edges[id].capacity = capacity;
    edges[id].directed = isDirected;

    appendAdjNode(from, to, id, weight, capacity);
    if (!isDirected && from != to) {
        appendAdjNode(to, from, id, weight, capacity);
    }

    ++numEdges;
    return id;
}

AdjNode* Graph::getNeighbours(int vertexId) const {
    if (vertexId < 0 || vertexId >= numVertices) {
        return nullptr;
    }
    return adjList[vertexId];
}

const Edge* Graph::getEdge(int edgeId) const {
    if (edgeId < 0 || edgeId >= numEdges) {
        return nullptr;
    }
    return &edges[edgeId];
}

const Vertex* Graph::getVertex(int vertexId) const {
    if (vertexId < 0 || vertexId >= numVertices) {
        return nullptr;
    }
    return &vertices[vertexId];
}

int Graph::vertexCount() const {
    return numVertices;
}

int Graph::edgeCount() const {
    return numEdges;
}

bool Graph::directed() const {
    return isDirected;
}
