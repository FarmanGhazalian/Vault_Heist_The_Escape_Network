# AGENTS.md — Vault Heist: The Escape Network
**Version:** 1.0 | **Date:** 2026-11-29  
**For:** AI Coding Agent (Antigravity / Claude / ChatGPT)

---

## 1. What You Are Building

You are implementing **Vault Heist: The Escape Network** — a C++20 + SFML 3.0 desktop educational game. The thief has escaped the vault and must navigate a city graph. The player executes real graph algorithms interactively. There are 10 missions across 5 Acts.

**Read first:**
- `PRD.md` — All functional requirements, edge cases, acceptance criteria, scoring rules.
- `architecture.md` — Module responsibilities, layer boundaries, interfaces, constraints.
- `ADR/ADR-001-architecture-style.md`, `ADR-002-data-persistence.md`, `ADR-003-algorithm-execution-pattern.md` — Justified decisions you must respect.

Do not proceed until you have read all four documents.

---

## 2. Module Boundaries — MUST ENFORCE

The architecture has three strict layers. You must never violate these:

| Forbidden Dependency | Why |
|---|---|
| `Graph.h` including any SFML header | Domain must be GUI-free |
| `GraphAlgorithms.h` including any SFML header | Same |
| `Validator.h` including any SFML header | Same |
| `LevelManager.h` including any SFML header | Same |
| `ScoreManager.h` including any SFML header | Same |
| `Renderer.cpp` calling `GraphAlgorithms` directly | Renderer only reads snapshots |
| `Renderer.cpp` calling `Validator` directly | Validation is not rendering |
| `GraphAlgorithms` calling `LevelManager` or `ScoreManager` | Algorithms are pure functions |
| Validation code inside the SFML draw/render loop | Validator is called after player action, from UIController |

If you need to pass data between layers, use the defined interfaces:
- Domain → Application: `Graph*`, `StateSnapshotList*`, `ValidationResult`.
- Application → Presentation: `RenderState*`, `StateSnapshot*`.

---

## 3. Code Style — MANDATORY (non-negotiable)

These rules come from the student's project-wide convention. Violating them will require a rewrite:

1. **C++20** only. No C++23 features.
2. **`.h` + `.cpp` file pair** per module. No implementation in header files.
3. **`new` / `delete` only** for dynamic memory. No `std::vector`, `std::list`, `std::queue`, `std::priority_queue`, `std::stack`, or any other STL container **in domain or application layer code**.
4. **No `enum` or `enum class`** anywhere in the project. Use `int` constants with `#define` or `const int` instead.
5. **No `<algorithm>` header** in domain or application code.
6. **No `<limits>` header** in domain or application code. Use a large sentinel value like `999999` for infinity.
7. **No `std::string`** in domain/application layer structs that hold graph data. Use `char[]` with a fixed size.
8. SFML types (`sf::Vector2f`, `sf::Color`, `sf::Text`, etc.) are only allowed in `Renderer.h/.cpp`, `StatePanel.h/.cpp`, `AnimController.h/.cpp`, and `UIController.h/.cpp`.

---

## 4. Algorithm Implementation Rules

### All algorithms
- Implemented as static functions in `GraphAlgorithms` class.
- Signature pattern: `static StateSnapshotList* runBFS(Graph* g, int startVertex);`
- Each function returns a `StateSnapshotList*`. The caller (AnimController) owns and frees this list.
- Algorithms must NOT print to console, write files, or touch SFML.

### BFS
- Treat edges as unweighted for traversal order.
- Use a custom queue implemented with an array and head/tail indices (no `std::queue`).

### DFS
- Use a custom stack implemented with an array (no `std::stack`).
- Support cycle detection: track discovery time and check back-edges.

### Dijkstra
- Use a custom min-heap (array-based binary heap). No `std::priority_queue`.
- Refuse to run if any edge weight is negative. Return a snapshot with an error flag.
- Use `999999` as the sentinel for "infinity" distance.

### Bellman-Ford
- Run V-1 relaxation passes over all edges.
- Run one more pass to detect negative cycles reachable from source.
- Keep a separate `heatPenalty` integer for the gameplay heat mechanic; do not modify edge weights.

### Kruskal + Union-Find
- Sort edges by weight. Implement sort manually (no `std::sort`).
- Union-Find: implement with two arrays (`parent[]`, `rank[]`) and path compression.

### Prim
- Use a custom min-heap. Start from a given vertex.

### Kahn Topological Sort
- Use in-degree array. Use custom queue.
- If output count < V, report cycle detected.

### Bipartite BFS
- Use two-colour array (`colour[]`): `-1` uncoloured, `0` and `1` for the two groups.
- If a conflict is found, record the conflicting edge in the snapshot.

### Bridges + Articulation Points
- Implement Tarjan's DFS with `disc[]` and `low[]` arrays.
- For undirected graphs only. Store results in two arrays: `isBridge[]` and `isArticulation[]`.

### Edmonds-Karp
- Build a residual capacity matrix: `int residual[MAX_V][MAX_V]`.
- BFS to find augmenting paths. Repeat until no augmenting path exists.
- Track flow on each original edge for the state panel display.
- Final max-flow must equal the min-cut capacity.

---

## 5. StateSnapshot Structure Rules

Every `StateSnapshot` must carry:
- `int stepType` — which algorithm step this represents (use `const int` constants).
- `int visitedCount` and `int visitedVertices[MAX_V]` — which vertices are visited.
- `int highlightVertex` — the vertex being processed this step (-1 if none).
- `int highlightEdge` — the edge being processed this step (-1 if none).
- `int queueContents[MAX_V]`, `int queueSize` — queue/stack state.
- `int distances[MAX_V]` — distances from source (-1 if unused for this algorithm).
- `int parentMap[MAX_V]` — parent of each vertex in traversal tree.
- `int flowMatrix[MAX_V][MAX_V]` — only filled for Edmonds-Karp.
- `int discTime[MAX_V]`, `int lowLink[MAX_V]` — only filled for Bridges/Articulation.
- `bool isBridge[MAX_E]`, `bool isArticulation[MAX_V]` — only filled for Bridges/Articulation.
- `int colour[MAX_V]` — only filled for Bipartite.
- `int mstEdges[MAX_V]`, `int mstEdgeCount` — MST edges selected so far.
- `bool hasError`, `char errorMessage[128]` — for rejected operations (negative weight, cycle, etc.).

---

## 6. LevelManager Rules

- All 10 mission graphs are defined as `const int` arrays inside `LevelManager.cpp`. No file reading.
- `loadMission(int act, int mission)` returns a `MissionData*` allocated with `new`.
- `MissionData` contains: `Graph* graph`, `char missionText[512]`, `int algorithmType`, `ReferenceAnswer* referenceAnswer`.
- Reference answers are hardcoded in `LevelManager.cpp` for each of the 10 missions.
- LevelManager must NOT call ScoreManager or Renderer.

---

## 7. Validator Rules

- `Validator::validate(PlayerResult* result, ReferenceAnswer* ref, int algorithmType)` → `ValidationResult`.
- Never call Validator from inside the SFML event loop or draw call.
- Call Validator from UIController after a player completes a full action (not mid-step).
- Implement each correctness invariant listed in PRD FR-09 and Section 7.1 of the DSA deliverable.

---

## 8. ScoreManager Rules

- `heatCapacity = ceil(1.5 * refCost) + 2` — only for route missions (Missions 2.1, 2.2).
- Do NOT apply heat formula to: traversal (1.2), MST (3.1, 3.2), topo sort (4.1), bipartite (4.2), bridges (5.1), max-flow (5.2).
- For non-route missions, use mistake count only for star calculation.
- Star logic: 3 stars = optimal + no mistakes; 2 stars = ≤1.25× cost + ≤1 mistake; 1 star = valid; 0 stars = invalid.

---

## 9. Visual Conventions — Renderer Must Implement

| State | Fill Color | Secondary Cue |
|---|---|---|
| Unvisited | (128,128,128) grey | None |
| Current vertex/edge | (218,165,32) gold | Thicker outline |
| Frontier/candidate | (70,130,180) blue | Dashed edge |
| Visited/processed | (95,158,160) teal | Filled circle |
| Accepted (path/MST) | (34,139,34) green | Bold edge + "✓" label |
| Rejected | (220,20,60) red | "✗" label |

---

## 10. Actions You Must NOT Perform Without Human Approval

- Do NOT introduce any new external library beyond SFML 3.0.
- Do NOT introduce a database, file system read/write, or network call.
- Do NOT introduce `std::vector`, `std::map`, `std::set`, or any STL container in domain/application code.
- Do NOT add a new module that is not listed in `architecture.md` without raising it first.
- Do NOT change the star-scoring formula or heat formula.
- Do NOT merge two modules into one (e.g., putting GraphAlgorithms logic into Renderer).
- Do NOT use `enum` or `enum class`.

---

## 11. Handling Ambiguity and Conflicts

- If the PRD and architecture.md conflict: **architecture.md wins** on structural decisions; **PRD.md wins** on algorithm behaviour and scoring rules.
- If you are unsure whether a container is allowed: use a plain array with a fixed MAX_V (use 25) or MAX_E (use 60) constant.
- If a step is unclear: implement the simplest correct version and add a `// TODO:` comment. Do not invent behaviour.
- If a graph is disconnected and an algorithm requires connectivity: return a snapshot with `hasError = true` and an appropriate `errorMessage`.

---

## 12. Project File Structure Convention

```
vault-heist-d2/
├── src/
│   ├── domain/
│   │   ├── Graph.h / Graph.cpp
│   │   ├── GraphAlgorithms.h / GraphAlgorithms.cpp
│   │   └── StateSnapshot.h          (header only — plain structs)
│   ├── application/
│   │   ├── LevelManager.h / LevelManager.cpp
│   │   ├── ScoreManager.h / ScoreManager.cpp
│   │   └── Validator.h / Validator.cpp
│   ├── presentation/
│   │   ├── Renderer.h / Renderer.cpp
│   │   ├── StatePanel.h / StatePanel.cpp
│   │   ├── AnimController.h / AnimController.cpp
│   │   └── UIController.h / UIController.cpp
│   └── main.cpp
├── assets/
│   └── fonts/
├── PRD.md
├── architecture.md
├── AGENTS.md
├── plan.md
└── ADR/
    ├── ADR-001-architecture-style.md
    ├── ADR-002-data-persistence.md
    └── ADR-003-algorithm-execution-pattern.md
```

Every new `.cpp` file goes in the correct layer folder. Do not place domain code in the presentation folder.
