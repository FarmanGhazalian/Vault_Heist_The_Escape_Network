# PRD.md — Vault Heist: The Escape Network
**Version:** 1.0 | **Date:** 2026-11-29  
**Course:** Data Structures & Algorithms (DS) + Intro to Software Engineering (SE)  
**Deliverable:** DSA Deliverable 2 — Graph Algorithms Game Prototype  
**Technology:** C++20, SFML 3.0  

---

## 1. Product Intent

**User Need:**  
CS students struggle to understand graph algorithms by reading pseudocode alone. They need active, decision-making engagement to build genuine intuition.

**User-Level Goal:**  
As a student, I want to play a heist-themed game where I execute real graph algorithms step-by-step, so I understand how and why each algorithm works.

**Product Intent:**  
Vault Heist: The Escape Network is an interactive educational game that turns graph algorithm execution into interactive missions. The player makes real algorithmic decisions (choose next vertex in BFS, select an edge in Kruskal, etc.) on small, fixed city-network graphs. The game gives immediate visual and score-based feedback, making algorithm state visible at every step.

**Goals:**
- Teach 10 graph algorithms through hands-on play across 5 Acts, 10 Missions.
- Visualize algorithm state (queues, stacks, distance tables, flow values) live during play.
- Provide scoring (stars) and heat/mistake feedback per mission.
- Validate player answers against correct algorithmic output.

**Non-Goals:**
- Not a full open-world game; graphs are fixed and predefined.
- No multiplayer, leaderboards, or online features.
- No drag-to-create edges, zoom, pan, or force-directed layouts.
- No persistent user accounts or save-to-cloud.
- No randomized procedural graph generation (all 10 mission graphs are hardcoded).

---

## 2. Ubiquitous Language

| Term | Definition |
|---|---|
| **Vertex** | A node in the graph representing a city district |
| **Edge** | A connection between two vertices (a street) |
| **Weight** | Numerical travel cost on an edge |
| **Capacity** | Maximum flow a directed edge can carry (used only in Mission 5.2) |
| **Heat** | A gameplay penalty meter; increases on costly or wrong moves |
| **Stars** | 0–3 score awarded at mission completion |
| **Mission** | One playable level tied to one algorithm concept |
| **Act** | A group of 2 related missions |
| **State Panel** | UI panel showing current algorithm state (queue, stack, distances, etc.) |
| **Reference Answer** | The precomputed correct output used for validation |
| **MST** | Minimum Spanning Tree |
| **DAG** | Directed Acyclic Graph |
| **Residual Graph** | Graph used internally by Edmonds-Karp for flow computation |

---

## 3. Functional Requirements

### FR-01 — Graph Representation
The system shall represent graphs using adjacency lists as the primary structure. Each Vertex shall store: id (int), label (string), screen position (x, y). Each Edge shall store: id, from, to, weight (int), capacity (int), directed (bool).

### FR-02 — Level Loading
The system shall hardcode 10 mission graphs (one per mission). The LevelManager shall load the correct graph, mission text, and reference answer when a mission is started.

### FR-03 — Campaign Map
The system shall display a campaign map showing 5 Acts and 10 mission entries, each with its completion status (locked / unlocked / 1-star / 2-star / 3-star).

### FR-04 — Algorithm Execution
The system shall implement all 10 algorithms listed in Section 5. Each algorithm shall be callable in two modes:
- **Run mode**: Execute to completion and display final state.
- **Step mode**: Advance one meaningful state at a time, waiting for the player.

### FR-05 — Player Interaction
Depending on the mission type, the player shall be able to:
- Click a vertex to select it as the next BFS/DFS/Dijkstra step.
- Click an edge to include/exclude it in MST construction.
- Assign a vertex to Group A or Group B in bipartite check.
- Click Run or Step buttons in the control bar.
- Click Restart to restore the initial level state.

### FR-06 — Heat Mechanic
For route-based missions (non-negative weights): `Heat Capacity = ceil(1.5 × Reference Optimal Path Cost) + 2`. Heat increases by edge weight on traversal, or by a fixed mistake penalty on wrong selection. Heat mechanic does **not** apply to MST, traversal, bipartite, or max-flow missions.

### FR-07 — Bellman-Ford Heat Separation
In Mission 2.2 (Bellman-Ford with negative edges), algorithmic edge weights shall remain unchanged. Heat shall be tracked using a separate non-negative penalty variable.

### FR-08 — Scoring
| Result | Stars |
|---|---|
| Optimal result, no mistakes | 3 |
| Within 1.25× reference cost, ≤1 mistake (route missions only) | 2 |
| Valid completion before budget exhausted | 1 |
| Invalid or budget exhausted | 0 (restart allowed) |

For non-route missions, stars shall be based on correctness and mistake count only.

### FR-09 — Validation
The Validator module shall independently compare the player's result against the precomputed reference answer. Validation shall not occur inside the GUI rendering loop.

### FR-10 — State Panel
During execution the UI shall display:
- BFS/DFS: queue or stack contents.
- Dijkstra/Bellman-Ford: distance table, settled/unsettled vertices.
- Kruskal: sorted edge list, Union-Find components.
- Prim: candidate edge list, MST so far.
- Topological sort: in-degree table, output order.
- Bipartite: colour assignment per vertex.
- Bridges/Articulation: discovery time, low-link values per vertex.
- Edmonds-Karp: current flow on each edge, residual capacities.

### FR-11 — Visual Conventions
| State | Visual |
|---|---|
| Unvisited | Neutral grey fill |
| Current vertex/edge | Gold highlight |
| Frontier/candidate | Blue highlight |
| Visited/processed | Muted teal |
| Accepted (path/MST) | Green + label |
| Rejected/invalid | Red + label |

Colour shall never be the only cue; a second cue (outline, icon, or label) shall always accompany colour.

### FR-12 — Result Screen
After mission completion, the system shall display: success/failure status, star rating, reference answer, and a brief explanation of the correct algorithm output.

### FR-13 — Main Menu
The main menu shall provide: Start Campaign, Instructions, Exit.

---

## 4. Non-Functional Requirements

### NFR-01 — Correctness
All 10 algorithms shall produce provably correct outputs verifiable against hand-worked test cases with known answers.

### NFR-02 — Separation of Concerns
Algorithm logic shall be fully independent of SFML rendering code. No SFML type may appear inside GraphAlgorithms or Graph classes.

### NFR-03 — Performance
Step-mode response time shall be under 100ms for all mission graphs (all graphs have ≤20 vertices and ≤40 edges).

### NFR-04 — Code Style
C++20, using only `new`/`delete` for dynamic allocation. No STL containers in model/algorithm code except where explicitly approved: no `vector`, no `enum`/`enum class`, no `<algorithm>`, no `<limits>`. `.h` + `.cpp` file pairs per module.

### NFR-05 — Maintainability
Each algorithm shall be in its own function/method, returning either a result struct or a sequence of StateSnapshot structs. Adding a new algorithm shall not require modifying the Renderer.

### NFR-06 — Testability
Every algorithm shall be testable by calling it directly with a Graph object and comparing output — no SFML window required.

---

## 5. Business Rules

### BR-01
Dijkstra shall refuse (or warn) if the input graph contains any negative-weight edge.

### BR-02
Bellman-Ford shall report a negative cycle only if that cycle is reachable from the selected source vertex.

### BR-03
MST algorithms (Kruskal, Prim) shall report "spanning tree does not exist" or produce a minimum spanning forest if the graph is disconnected.

### BR-04
Topological sort shall report "cycle detected / ordering impossible" if the graph contains a directed cycle.

### BR-05
Edmonds-Karp shall use residual capacities and reverse residual edges. The final max-flow value shall equal the capacity of the reported minimum cut.

### BR-06
Heat Capacity formula (`ceil(1.5 × ref_cost) + 2`) applies ONLY to route missions with non-negative travel costs (Missions 2.1, 2.2 for the route portion).

---

## 6. Main Flows

### Flow A — Mission Execution (Route Mission, e.g., 2.1 Dijkstra)
1. Player opens Campaign Map → selects Mission 2.1.
2. LevelManager loads Dijkstra graph + reference answer.
3. Level Screen displays: graph canvas, mission text ("Find shortest path from Vault to Airfield"), heat bar, Step/Run/Restart buttons, State Panel (distance table).
4. Player clicks an unsettled vertex with the smallest tentative distance.
5. System relaxes outgoing edges, updates distance table, highlights settled vertex.
6. Player repeats until destination is settled.
7. Validator checks reconstructed path against reference answer.
8. Result Screen shows: stars, reference path, explanation.

### Flow B — Mission Execution (Selection Mission, e.g., 3.1 Kruskal)
1. Player opens Mission 3.1.
2. LevelManager loads weighted undirected graph, sorted edge list.
3. Player clicks edges in nondecreasing weight order; system accepts/rejects via Union-Find.
4. After V-1 edges accepted, Validator checks MST edges against reference.
5. Result Screen displayed.

### Flow C — Run Mode
1. Player clicks Run at any point.
2. System executes algorithm to completion with animated state transitions.
3. Validator runs. Result Screen shown.

---

## 7. Edge Cases

- EC-01: Player selects a suboptimal vertex in Dijkstra → heat/mistake penalty applied.
- EC-02: Bellman-Ford on graph with unreachable negative cycle → cycle not reported.
- EC-03: Kruskal on disconnected graph → minimum spanning forest produced.
- EC-04: Topological sort on a directed cyclic graph → "impossible" message shown.
- EC-05: Bipartite check on odd-cycle graph → conflict vertex pair highlighted.
- EC-06: Heat reaches capacity before path found → mission fails, 0 stars, restart offered.
- EC-07: Max-flow: player sends flow over capacity → move rejected, mistake logged.

---

## 8. Acceptance Criteria

| ID | Criterion |
|---|---|
| AC-01 | All 10 missions are playable from campaign map to result screen. |
| AC-02 | Each algorithm produces the same result as hand-worked reference answer. |
| AC-03 | Step mode shows at least one meaningful intermediate state per step. |
| AC-04 | Heat bar updates correctly on each traversal and mistake for route missions. |
| AC-05 | Star rating matches the scoring table for at least 3 tested inputs per mission. |
| AC-06 | Validator is called after the player action, not inside the render loop. |
| AC-07 | All algorithms compile and produce correct output without an SFML window. |
| AC-08 | Bridges/articulation: removing reported vertex/edge increases component count. |
| AC-09 | Edmonds-Karp: reported max-flow equals min-cut capacity on Mission 5.2 graph. |
| AC-10 | Visual state conventions (grey/gold/blue/teal/green/red) are applied correctly with a second non-colour cue. |
