# plan.md — Vault Heist: The Escape Network
**Version:** v01 | **Date:** 2026-11-29  
**Product Objective:** Build a playable 10-mission graph-algorithm educational game in C++20 + SFML 3.0 that lets a CS student execute real graph algorithms interactively with step-by-step feedback, heat/star scoring, and independent validation.

---

## Implementation Assumptions & Open Issues

| # | Assumption / Open Issue | Status |
|---|---|---|
| A1 | SFML 3.0 is already installed on the build machine (same setup as D1). | Assumed |
| A2 | Fixed-size arrays with MAX_V=25, MAX_E=60 are sufficient for all 10 mission graphs. | Assumed |
| A3 | Campaign star progress is session-only (not saved to disk). | Decided (ADR-002) |
| A4 | For player-decision missions, the snapshot list represents the correct algorithm path; wrong player moves trigger ScoreManager penalty without branching the snapshot. | Decided (ADR-003) |
| A5 | All graph data is hardcoded in LevelManager.cpp. | Decided (ADR-002) |
| A6 | Heat formula applies only to Missions 2.1 and 2.2 (route missions). | Confirmed by PRD BR-06 |
| O1 | Exact pixel layout of Level Screen and State Panel — to be settled in Slice 2 (UI Shell). | Open |
| O2 | Font file choice for SFML text rendering. | Open — use any free TTF in assets/fonts/ |

---

## Vertical Slices

Each slice is a thin, complete, testable vertical cut through the system. A slice touches all layers needed to deliver one working capability. Slices are ordered so each one builds on the previous.

---

### SLICE 1 — Domain Foundation: Graph + StateSnapshot
**Priority:** 1 (Must do first — everything depends on it)  
**Related FRs:** FR-01, NFR-02, NFR-04, NFR-06  
**Acceptance Criteria:**
- `Graph` can add vertices and edges, return adjacency list neighbours.
- Both directed and undirected graphs work correctly.
- `StateSnapshot` struct compiles with no SFML headers included.
- `StateSnapshotList` can be allocated, populated, and freed with `new`/`delete`.
- A headless test (no SFML window) creates a 5-vertex graph and prints its adjacency list.

**Files to create:**
- `src/domain/Graph.h` + `Graph.cpp`
- `src/domain/StateSnapshot.h`
- `src/domain/GraphAlgorithms.h` (stub — empty function declarations only)
- `tests/test_graph.cpp` (headless: create graph, add edges, print adjacency list)

**What to give the agent:**
> Read AGENTS.md, PRD.md Section 3 FR-01, and architecture.md Section 5.1. Implement Graph.h + Graph.cpp with Vertex, Edge, and Graph structs using raw arrays and linked lists with new/delete. Implement StateSnapshot.h as a plain struct (no SFML). Create a headless test_graph.cpp that creates a 5-vertex directed graph, adds 6 edges, and prints the adjacency list to stdout. No SFML allowed in any of these files.

---

### SLICE 2 — UI Shell: Window + Main Menu + Campaign Map
**Priority:** 2  
**Related FRs:** FR-13, FR-03, NFR-04  
**Acceptance Criteria:**
- SFML window opens without crashing.
- Main Menu shows "Start Campaign", "Instructions", "Exit" buttons.
- Clicking "Start Campaign" transitions to Campaign Map.
- Campaign Map shows 5 Acts, 10 mission entries (all locked except Mission 1.1).
- Exit closes the window cleanly.
- No algorithm code is called in this slice.

**Files to create:**
- `src/presentation/UIController.h` + `UIController.cpp`
- `src/presentation/Renderer.h` + `Renderer.cpp` (skeleton — only draws background and text)
- `src/application/ScoreManager.h` + `ScoreManager.cpp` (stub — just stores star counts)
- `src/main.cpp`
- `assets/fonts/` (drop any free TTF font here)

**What to give the agent:**
> Read AGENTS.md, architecture.md Section 5.3. Implement UIController with an SFML event loop. Implement the Main Menu screen (3 buttons) and Campaign Map screen (5 Acts, 10 mission tiles showing lock/star status). Use ScoreManager (stub) to read star counts. No algorithms run in this slice. Focus on clean transitions and correct SFML event handling.

---

### SLICE 3 — LevelManager + Mission 1.1 (Graph Representation)
**Priority:** 3  
**Related FRs:** FR-02, FR-05, FR-10, FR-12  
**Acceptance Criteria:**
- `loadMission(1, 1)` returns a valid MissionData with a 6-vertex graph.
- Level Screen displays: graph canvas (vertices + edges), mission text, Step/Run/Restart buttons.
- Player can click a vertex and see it highlighted.
- Mission 1.1 specific: player answers degree/neighbour questions (simple text input or button selection).
- Result Screen shows success + reference answer after mission completes.

**Files to create:**
- `src/application/LevelManager.h` + `LevelManager.cpp` (Mission 1.1 graph only — others stubbed)
- `src/presentation/AnimController.h` + `AnimController.cpp` (skeleton)
- `src/presentation/StatePanel.h` + `StatePanel.cpp` (skeleton — static text display)

**What to give the agent:**
> Read AGENTS.md, architecture.md, PRD.md FR-02 and the Mission 1.1 description. Implement LevelManager.loadMission(1,1) with a hardcoded 6-vertex undirected graph. Implement the Level Screen layout (canvas left, state panel right, control bar bottom). Implement vertex click highlighting via UIController. Mission 1.1 is a knowledge-check: show the adjacency list/matrix/edge list representations and ask the player 3 questions with predefined answers. Show Result Screen after completion.

---

### SLICE 4 — BFS + DFS (Mission 1.2: Scout the Districts)
**Priority:** 4  
**Related FRs:** FR-04, FR-05, FR-08, FR-09, FR-10, FR-11  
**Acceptance Criteria:**
- `GraphAlgorithms::runBFS(graph, start)` returns correct snapshot list verified against hand-worked example.
- `GraphAlgorithms::runDFS(graph, start)` returns correct snapshot list verified against hand-worked example.
- Headless test: BFS on a 5-vertex graph matches expected visit order.
- In-game: Step mode advances one vertex per press; queue/stack shows in State Panel.
- Visited vertices turn teal; current vertex turns gold; frontier turns blue.
- Cycle detection: DFS detects and reports back-edge.
- Connected components: BFS from each unvisited vertex counts components.
- Mistake penalty applied when player picks wrong next vertex.
- Star rating computed by ScoreManager after Validator confirms result.

**Files to create / modify:**
- `src/domain/GraphAlgorithms.cpp` — `runBFS`, `runDFS` implementations
- `src/application/Validator.h` + `Validator.cpp` — traversal validation
- `tests/test_bfs_dfs.cpp` — headless correctness test

**What to give the agent:**
> Read AGENTS.md Sections 4 (BFS, DFS rules), ADR-003, PRD FR-04/FR-09/FR-11. Implement runBFS and runDFS in GraphAlgorithms.cpp. Use custom array-based queue/stack (no STL). Each function returns StateSnapshotList* with one snapshot per meaningful step. Implement Validator::validateTraversal. Write test_bfs_dfs.cpp: create a 5-vertex graph with a cycle, run BFS from vertex 0, check visit order and parent map against hand-computed answer. All files must be headless (no SFML).

---

### SLICE 5 — Dijkstra (Mission 2.1: Fastest Escape)
**Priority:** 5  
**Related FRs:** FR-04, FR-06, FR-08, FR-09, BR-01  
**Acceptance Criteria:**
- `runDijkstra(graph, source)` refuses and returns error snapshot if any edge weight < 0.
- Correct shortest distances on Mission 2.1 graph (hand-verified).
- Heat bar fills correctly: heat += edge weight per traversal; capacity = ceil(1.5*refCost)+2.
- Step mode shows distance table updating in State Panel after each relaxation.
- Validator confirms reconstructed path is valid and total weight equals reported distance.
- ScoreManager computes correct stars.

**Files to create / modify:**
- `GraphAlgorithms.cpp` — `runDijkstra`
- `LevelManager.cpp` — Mission 2.1 graph + reference answer
- `Validator.cpp` — `validateShortestPath`
- `ScoreManager.cpp` — `applyHeat`, `computeStars`
- `StatePanel.cpp` — distance table display
- `tests/test_dijkstra.cpp`

**What to give the agent:**
> Read AGENTS.md Section 4 (Dijkstra rules), PRD FR-06, BR-01, BR-06, AC-02. Implement runDijkstra with a custom array-based min-heap (no std::priority_queue). Sentinel value for infinity = 999999. Reject negative-weight edges. Implement heat tracking in ScoreManager for route missions. Add Mission 2.1 graph to LevelManager: 8 vertices, 11 weighted directed edges, source = vertex 0, sink = vertex 7, reference optimal cost = X (compute from graph). Write test_dijkstra.cpp verifying distances against hand-computed values.

---

### SLICE 6 — Bellman-Ford (Mission 2.2: Toll Trap)
**Priority:** 6  
**Related FRs:** FR-04, FR-07, FR-09, BR-02  
**Acceptance Criteria:**
- `runBellmanFord(graph, source)` performs V-1 relaxation passes.
- Negative cycle detection: one extra pass; negative cycle reported only if reachable from source.
- Heat is tracked via separate `heatPenalty` integer — edge weights are NOT modified.
- State Panel shows distance table updating after each relaxation pass.
- Validator confirms correct distances and negative cycle detection.

**Files to create / modify:**
- `GraphAlgorithms.cpp` — `runBellmanFord`
- `LevelManager.cpp` — Mission 2.2 graph (includes at least one negative-weight edge)
- `Validator.cpp` — `validateBellmanFord`
- `tests/test_bellman_ford.cpp`

**What to give the agent:**
> Read AGENTS.md Section 4 (Bellman-Ford rules), PRD FR-07, BR-02. Implement runBellmanFord in GraphAlgorithms.cpp. The function takes Graph* and source vertex. Run V-1 passes over all edges. Run one more pass to detect negative cycles reachable from source. Use a separate heatPenalty int for gameplay — do NOT modify edge weights. Add Mission 2.2 graph to LevelManager: directed weighted graph with at least one negative edge and no source-reachable negative cycle in the main path.

---

### SLICE 7 — Kruskal + Union-Find (Mission 3.1: Build the Tunnel)
**Priority:** 7  
**Related FRs:** FR-04, FR-05, FR-09, BR-03  
**Acceptance Criteria:**
- `runKruskal(graph)` produces correct MST on Mission 3.1 graph.
- Union-Find with path compression works correctly (manual implementation).
- Edge sort is implemented manually (no `std::sort`).
- MST has V-1 edges, is connected and acyclic on a connected input.
- On disconnected input: returns minimum spanning forest with error flag set.
- Player clicks edges in nondecreasing weight order; system accepts/rejects via snapshot feedback.
- State Panel shows sorted edge list and Union-Find component state.

**Files to create / modify:**
- `GraphAlgorithms.cpp` — `runKruskal`, `unionFind`, `findParent`
- `LevelManager.cpp` — Mission 3.1 graph
- `Validator.cpp` — `validateMST`
- `tests/test_kruskal.cpp`

**What to give the agent:**
> Read AGENTS.md Section 4 (Kruskal + Union-Find rules), PRD FR-09 Section 7.1 MST validation. Implement runKruskal. Implement edge sort manually (insertion sort or selection sort — no <algorithm>). Implement Union-Find with parent[] and rank[] arrays and path compression. Add Mission 3.1 graph to LevelManager: connected undirected weighted graph, 7 vertices, 10 edges. Write test_kruskal.cpp: verify V-1 edges in result, verify connectivity, verify total weight matches reference.

---

### SLICE 8 — Prim (Mission 3.2: Power the District)
**Priority:** 8  
**Related FRs:** FR-04, FR-09, BR-03  
**Acceptance Criteria:**
- `runPrim(graph, start)` produces correct MST; total weight matches Kruskal result on same graph.
- Custom min-heap used (no `std::priority_queue`).
- State Panel shows candidate edge list and MST edges selected so far.
- Result validated by Validator; star rating computed.

**Files to create / modify:**
- `GraphAlgorithms.cpp` — `runPrim`
- `LevelManager.cpp` — Mission 3.2 graph
- `Validator.cpp` — reuse `validateMST`
- `tests/test_prim.cpp`

**What to give the agent:**
> Implement runPrim in GraphAlgorithms.cpp using a custom array-based min-heap. Start from a given source vertex. Grow MST by always selecting the cheapest crossing edge. Add Mission 3.2 graph to LevelManager. Cross-verify: run both Kruskal and Prim on Mission 3.2 graph in test_prim.cpp and confirm equal total MST weight.

---

### SLICE 9 — Topological Sort + Bipartite (Missions 4.1 & 4.2)
**Priority:** 9  
**Related FRs:** FR-04, FR-09, BR-04  
**Acceptance Criteria:**
- `runKahnTopologicalSort(graph)` produces valid topological order on a DAG.
- Reports "cycle detected / ordering impossible" if directed cycle exists (BR-04).
- `runBipartiteBFS(graph)` correctly two-colours a bipartite graph.
- Reports conflict vertex pair on odd-cycle graph.
- Both validated by Validator (topological invariant: for every edge (u,v), u before v; bipartite: no same-colour edge).
- No heat mechanic on these missions.

**Files to create / modify:**
- `GraphAlgorithms.cpp` — `runKahnTopologicalSort`, `runBipartiteBFS`
- `LevelManager.cpp` — Mission 4.1 (DAG) and 4.2 (bipartite + non-bipartite) graphs
- `Validator.cpp` — `validateTopological`, `validateBipartite`
- `StatePanel.cpp` — in-degree table display, colour assignment display
- `tests/test_topo_bipartite.cpp`

**What to give the agent:**
> Implement runKahnTopologicalSort (Kahn's algorithm with in-degree array and custom queue) and runBipartiteBFS (two-colour array, BFS, conflict detection). Add Mission 4.1 (DAG, 6 vertices, 7 edges, unique topological order) and 4.2 (bipartite graph + non-bipartite for the fail case) to LevelManager. Validate both: topo sort checks edge direction constraint; bipartite checks no same-colour edges.

---

### SLICE 10 — Bridges + Articulation Points (Mission 5.1: Find the Weak Point)
**Priority:** 10  
**Related FRs:** FR-04, FR-09  
**Acceptance Criteria:**
- `runBridgesArticulation(graph)` produces correct `isBridge[]` and `isArticulation[]` arrays.
- Verified on a path graph, simple cycle, and graph with no cut vertex.
- State Panel shows disc[] and low[] values per vertex during DFS.
- Validator: removing reported bridge increases component count; removing reported articulation vertex increases component count.
- No heat mechanic.

**Files to create / modify:**
- `GraphAlgorithms.cpp` — `runBridgesArticulation` (Tarjan DFS)
- `LevelManager.cpp` — Mission 5.1 graph
- `Validator.cpp` — `validateBridgesArticulation`
- `tests/test_bridges.cpp`

**What to give the agent:**
> Implement Tarjan's bridge/articulation-point algorithm using disc[] and low[] arrays and recursive DFS on an undirected graph. Return isBridge[MAX_E] and isArticulation[MAX_V] in the final snapshot. Add Mission 5.1 graph to LevelManager: undirected graph with at least 2 bridges and 2 articulation points. Validator: remove each reported bridge, BFS to count components, confirm count increased.

---

### SLICE 11 — Edmonds-Karp Max Flow (Mission 5.2: Escape Capacity)
**Priority:** 11  
**Related FRs:** FR-04, FR-09, FR-10, BR-05  
**Acceptance Criteria:**
- `runEdmondsKarp(graph, source, sink)` produces correct max-flow value on Mission 5.2 graph.
- Residual capacity matrix used; reverse edges maintained.
- BFS finds augmenting paths; flow incremented by bottleneck capacity.
- Max-flow value equals min-cut capacity (BR-05).
- State Panel shows current flow on each edge and residual capacities.
- Validator confirms flow conservation and max-flow = min-cut.
- No heat mechanic.

**Files to create / modify:**
- `GraphAlgorithms.cpp` — `runEdmondsKarp`
- `LevelManager.cpp` — Mission 5.2 graph (directed capacity network)
- `Validator.cpp` — `validateMaxFlow`
- `StatePanel.cpp` — flow matrix display
- `tests/test_max_flow.cpp`

**What to give the agent:**
> Implement Edmonds-Karp: build residual[MAX_V][MAX_V] matrix from graph capacities. BFS to find augmenting paths from source to sink. Augment flow by bottleneck. Repeat until no path exists. Track flow on original edges in flow[MAX_V][MAX_V]. Add Mission 5.2 graph (6 vertices, 8 directed edges with capacities, source=0, sink=5) to LevelManager. Validator: check flow conservation at every non-source/sink vertex; check max-flow equals min-cut.

---

### SLICE 12 — Full Campaign Integration + Result Screens + Star Persistence
**Priority:** 12  
**Related FRs:** FR-03, FR-08, FR-12, AC-01, AC-05  
**Acceptance Criteria:**
- All 10 missions are reachable from Campaign Map.
- Completing a mission unlocks the next one and updates the star display.
- Result Screen shows correct stars, reference answer, and brief explanation for every mission.
- Restart works on every mission.
- Run mode works on every mission (plays through all snapshots automatically).
- No crash on any mission completion.

**Files to modify:**
- `LevelManager.cpp` — ensure all 10 mission graphs are complete and correct.
- `UIController.cpp` — unlock/lock logic, mission navigation.
- `ScoreManager.cpp` — persist stars in session, provide `getStars(act, mission)`.
- All `Validator.cpp` functions — final polish and edge case handling.

**What to give the agent:**
> Wire together all 10 missions in UIController. After each mission completes, call ScoreManager to store stars, unlock the next mission, and show the Result Screen with the reference answer text from LevelManager. Ensure Restart resets the graph, snapshot list, heat, and mistake count. Ensure Run mode in AnimController plays all snapshots with a 0.5s delay between steps. Final check: all 10 AC-01 to AC-10 acceptance criteria.

---

### SLICE 13 — Visual Polish + Second Non-Colour Cue + Final Testing
**Priority:** 13  
**Related FRs:** FR-11, NFR-01, AC-10  
**Acceptance Criteria:**
- Every visual state has both a colour cue and a second cue (outline, label, dashed line, or icon).
- All 10 algorithm correctness tests pass headlessly.
- Informal playtest: a team member plays Mission 2.1 (Dijkstra) and 3.1 (Kruskal) end-to-end without crash.
- Test checklist document produced (inputs, expected outputs, actual outputs for each algorithm).

**Files to modify:**
- `Renderer.cpp` — add outlines, dashes, labels.
- `tests/` — run all test files, produce test report.

---

## Slice Priority Order

```
1 → 2 → 3 → 4 → 5 → 6 → 7 → 8 → 9 → 10 → 11 → 12 → 13
```

No slice may begin before the previous one is accepted and integrated.

---

## Dependencies

| Slice | Depends On |
|---|---|
| 2 (UI Shell) | 1 (Graph compiles) |
| 3 (LevelManager) | 1, 2 |
| 4–11 (each algorithm) | 1 (Graph), 3 (LevelManager stub), Validator stub |
| 12 (Full Campaign) | All algorithm slices (4–11) |
| 13 (Polish + Test) | 12 |

---

## Current Slice Status

| Slice | Status |
|---|---|
| 1 — Domain Foundation | ⬜ Not started |
| 2 — UI Shell | ⬜ Not started |
| 3 — LevelManager + Mission 1.1 | ⬜ Not started |
| 4 — BFS + DFS | ⬜ Not started |
| 5 — Dijkstra | ⬜ Not started |
| 6 — Bellman-Ford | ⬜ Not started |
| 7 — Kruskal | ⬜ Not started |
| 8 — Prim | ⬜ Not started |
| 9 — Topo + Bipartite | ⬜ Not started |
| 10 — Bridges + Articulation | ⬜ Not started |
| 11 — Edmonds-Karp | ⬜ Not started |
| 12 — Full Campaign Integration | ⬜ Not started |
| 13 — Polish + Testing | ⬜ Not started |

*(Update this table after each slice is accepted. Save as plan-v02.md, plan-v03.md, etc.)*
