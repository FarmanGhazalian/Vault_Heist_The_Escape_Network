# CONTEXT.md — Vault Heist: The Escape Network
**For:** Antigravity (AI coding agent)
**Purpose:** Give you the full picture of the project. Rules of behaviour are in `GUARDRAILS.md` — read that too.

---

## 1. What This Project Is

A C++20 + SFML 3.0 desktop educational game for a Data Structures & Algorithms course (Deliverable 2). A thief has escaped a vault and must move through a city graph (districts = vertices, streets = edges). The player executes real graph algorithms interactively (e.g. choose the next vertex in BFS, pick edges in Kruskal). The game shows algorithm state live, gives heat/mistake feedback, awards stars, and validates answers independently.

- 10 predefined missions across 5 Acts. All graphs are hardcoded and fixed.
- Single player, fully offline, one executable.
- Built by a 2-person student team. It is a prototype graded on algorithm correctness, architecture, testing, and a report.

Non-goals: multiplayer, leaderboards, saving to disk, zoom/pan, drag-to-create edges, procedural graphs, force-directed layouts, accounts.

---

## 2. Document Map

| File | What it tells you |
|---|---|
| `PRD.md` | Functional requirements (FR-01..13), NFRs, business rules (BR-01..06), edge cases (EC-01..07), acceptance criteria (AC-01..10) |
| `architecture.md` | Layers, modules, interfaces, constraints |
| `AGENTS.md` | Code style, algorithm rules, StateSnapshot fields, visual table, file structure |
| `plan.md` | 13 vertical slices, each with files, acceptance criteria and a suggested prompt |
| `ADR/ADR-001..003` | Why: layered + snapshot architecture, session-only data, snapshot-list execution |
| `Deliverable 2 ... .pdf` | Original course spec (source of truth for the algorithm list, test cases, validation checks) |
| `GUARDRAILS.md` | What you must and must not do |

---

## 3. Architecture in One Page

Three layers, dependencies only point downward:

```
PRESENTATION  Renderer, StatePanel, AnimController, UIController   (SFML allowed)
APPLICATION   LevelManager, ScoreManager, Validator                (no SFML)
DOMAIN        Graph, GraphAlgorithms, StateSnapshot                (no SFML)
```

**State-Snapshot pattern:** each algorithm is a pure static function in `GraphAlgorithms` that runs to completion and returns a `StateSnapshotList*` (array of `StateSnapshot`, one per meaningful step). `AnimController` plays these back: Step mode advances one snapshot per click; Run mode advances automatically on a timer. Renderer and StatePanel only read the current snapshot.

**Player-decision missions:** the snapshot list always represents the *correct* run. The player's choice at each step is compared with the correct next step; a wrong choice adds a mistake/heat penalty through `ScoreManager`. The list never branches.

**Validator** independently checks the final result against the reference answer and correctness invariants. It is called by `UIController` after the player completes an action, never inside the render loop.

**Data:** none persisted. Graphs and reference answers are `const` data inside `LevelManager.cpp`. Campaign stars live in `ScoreManager` for the session only.

---

## 4. The 10 Missions and Algorithms

| Mission | Name | Algorithm / concept | Heat applies? |
|---|---|---|---|
| 1.1 | Map the City | Adjacency list / matrix / edge list (knowledge check) | No |
| 1.2 | Scout the Districts | BFS, DFS, components, undirected cycle detection | No |
| 2.1 | Fastest Escape | Dijkstra (binary heap, non-negative weights only) | Yes |
| 2.2 | Toll Trap | Bellman-Ford (negative edges, reachable negative cycle) | Yes (separate `heatPenalty`) |
| 3.1 | Build the Tunnel | Kruskal + Union-Find | No |
| 3.2 | Power the District | Prim (binary heap) | No |
| 4.1 | Schedule the Heist | Kahn topological sort | No |
| 4.2 | Crew Assignment | Bipartite BFS two-colouring | No |
| 5.1 | Find the Weak Point | Bridges + articulation points (Tarjan) | No |
| 5.2 | Escape Capacity | Edmonds-Karp max flow / min cut | No |

Complexities to state in comments/report: BFS/DFS O(V+E); Dijkstra O((V+E) log V); Bellman-Ford O(VE); Kruskal O(E log E); Prim O(E log V); Kahn O(V+E); Bipartite O(V+E); Bridges/Articulation O(V+E); Edmonds-Karp O(VE²).

---

## 5. Key Rules at a Glance

- **Code style:** C++20; `.h` + `.cpp` pairs; `new`/`delete` only; no STL containers, `std::string`, `<algorithm>`, `<limits>`, `enum`, or `enum class` in domain/application code. Use `const int`/`#define`. Fixed arrays: `MAX_V = 25`, `MAX_E = 60`. Infinity = `999999`.
- **Scoring (FR-08):** 3 stars = optimal and no mistakes; 2 stars = within 1.25× reference cost and at most 1 mistake (route missions only); 1 star = valid before budget runs out; 0 stars = invalid or budget exhausted (restart allowed). Non-route missions use correctness + mistake count only.
- **Heat capacity:** `ceil(1.5 × refCost) + 2`, only Missions 2.1 and 2.2.
- **Visual states:** Unvisited grey (128,128,128); Current gold (218,165,32) + thicker outline; Frontier blue (70,130,180) + dashed edge; Visited teal (95,158,160) + filled circle; Accepted green (34,139,34) + bold edge + "✓"; Rejected red (220,20,60) + "✗". Colour is never the only cue.
- **Screens:** Main Menu (Start Campaign, Instructions, Exit), Campaign Map (5 Acts, 10 missions with lock/star status), Level Screen (canvas, mission text, heat/mistake indicator, Run/Step/Restart, State Panel), Result Screen (success/failure, stars, reference answer, short explanation).
- **Controls:** Run (to completion), Step (next meaningful state), Restart (restore initial state), vertex/edge selection as the mission needs.

---

## 6. Project Structure

```
vault-heist-d2/
├── src/
│   ├── domain/        Graph, GraphAlgorithms, StateSnapshot.h
│   ├── application/   LevelManager, ScoreManager, Validator
│   ├── presentation/  Renderer, StatePanel, AnimController, UIController
│   └── main.cpp
├── tests/             headless tests (no SFML)
├── assets/fonts/
├── ADR/
└── PRD.md, architecture.md, AGENTS.md, plan.md, CONTEXT.md, GUARDRAILS.md
```

---

## 7. How the Work Is Organised

- Work is split into 13 vertical slices in `plan.md` (Domain foundation → UI shell → LevelManager → one algorithm per slice → campaign integration → polish and testing).
- The user gives you one slice prompt at a time. You implement only that slice, fully. Previous slices stay untouched.
- The user does all git commits and pushes manually. You never run git write commands.
- First action in a new project: give the user GitHub repo setup and Antigravity connection steps, then wait (see `GUARDRAILS.md` Section 0).
- Algorithms must be testable headlessly. The course grader also expects evidence that each algorithm really executes and updates its state (initial graph, intermediate states, final output, correctness check).

---

## 7b. Final Deliverables the Code Must Eventually Support

Source code plus README (setup, run, controls, structure); playable 10-mission campaign; all algorithms with visible state; a test checklist/report (inputs, expected, actual); a 4–6 page report. Do not write the report or README unless a slice prompt asks for it.

---

## 8. Known Inconsistencies in the Documents (ask the user when a slice touches them)

1. **StateSnapshot storage:** `architecture.md` lists `int*` / `int** flowMatrix` pointers; `AGENTS.md` specifies fixed arrays (`int distances[MAX_V]`, `int flowMatrix[MAX_V][MAX_V]`). Proposed resolution: follow `AGENTS.md` (fixed arrays). Confirm with the user in Slice 1.
2. **`tests/` folder:** required by `plan.md` but missing from the structure in `AGENTS.md`. It is allowed.
3. **Build system:** none is specified. Propose one (e.g. CMake with SFML 3.0) in Slice 1 and get approval.
4. **Unspecified mission data:** `plan.md` gives sizes (e.g. 8 vertices / 11 edges for Mission 2.1) and a placeholder "reference optimal cost = X", but not the actual graphs, coordinates, mission text, or reference answers. Propose them and get user approval before hardcoding.
5. **Mission 1.1 and the Result Screen** are knowledge-check style (predefined questions/answers), not algorithm-snapshot driven. Ask the user to confirm the exact questions in Slice 3.
6. **Mission 1.2** combines BFS, DFS, components and cycle detection. Ask the user how the player picks between these modes in the UI when you reach Slice 4.
7. **Mission 4.2** needs both a bipartite and a non-bipartite case. Ask how they are presented (two graphs vs. one graph plus a variant) in Slice 9.
8. **Vertex `label`** in PRD FR-01 is a "string": use `char label[...]` in the domain layer (no `std::string`).
9. **Slice 12 says "Star Persistence"** — this means session-only, in memory (ADR-002), not saved to disk.
