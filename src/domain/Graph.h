#ifndef GRAPH_H
#define GRAPH_H

#include "StateSnapshot.h"

struct Vertex {
    int id;
    char label[32];
    float x;
    float y;
};

struct Edge {
    int id;
    int from;
    int to;
    int weight;
    int capacity;
    bool directed;
};

struct AdjNode {
    int to;
    int edgeId;
    int weight;
    int capacity;
    AdjNode* next;
};

// Adjacency-list graph supporting directed and undirected modes using raw arrays and linked lists.
class Graph {
public:
    explicit Graph(bool directed = false);
    ~Graph();

    // Adds a vertex with the given label and screen coordinates. Returns vertex ID, or -1 if full.
    int addVertex(const char* label, float x = 0.0f, float y = 0.0f);

    // Adds an edge from `from` to `to`. For undirected graphs, adds both directions to adjList.
    // Returns edge ID, or -1 if invalid vertex IDs or edge capacity reached.
    int addEdge(int from, int to, int weight = 1, int capacity = 0);

    // Returns the head of the adjacency linked list for vertexId, or nullptr if invalid.
    AdjNode* getNeighbours(int vertexId) const;

    const Edge* getEdge(int edgeId) const;
    const Vertex* getVertex(int vertexId) const;

    int vertexCount() const;
    int edgeCount() const;
    bool directed() const;

private:
    Vertex vertices[MAX_V];
    Edge edges[MAX_E];
    AdjNode* adjList[MAX_V];
    int numVertices;
    int numEdges;
    bool isDirected;

    void appendAdjNode(int u, int v, int edgeId, int weight, int capacity);
};

#endif // GRAPH_H
