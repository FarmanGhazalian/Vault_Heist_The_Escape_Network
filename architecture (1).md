# architecture.md — Vault Heist: The Escape Network
**Version:** 1.0 | **Date:** 2026-11-29  
**Status:** Accepted  

---

## 1. System Overview

Vault Heist: The Escape Network is a single-player, desktop educational game built in C++20 with SFML 3.0. The player navigates a thief through a city graph (districts = vertices, streets = edges) by executing real graph algorithms. The system consists of 10 predefined missions across 5 Acts. It runs entirely offline as a single executable.

---

## 2. Architectural Goals / Drivers

| Goal | Description |
|---|---|
| **Algorithm Purity** | Graph algorithm code must be callable and testable without any SFML or GUI dependency. |
| **Step-by-Step Visibility** | The architecture must support pausing algorithm execution after each meaningful state change to allow player interaction. |
| **Strict Validation** | Player answers must be validated by a module that is independent from rendering. |
| **Maintainability** | Adding a new algorithm must not require changes to the Renderer. |
| **Code Style Constraint** | C++20, `.h`+`.cpp` pairs, `new`/`delete` only — no `vector`, `enum class`, `<algorithm>`, or `<limits>` in model/algorithm code. |

---

## 3. Architecturally Significant Requirements (ASRs)

| Source Requirement | Why Architecturally Significant | Architectural Concern |
|---|---|---|
| NFR-02: No SFML in algorithms | Forces a strict layer boundary between logic and rendering | Layered / Clean separation |
| FR-04: Step mode execution | Algorithm cannot run to completion atomically; must yield state snapshots | State-snapshot pattern required |
| FR-09: Independent validation | Validator must not be part of rendering loop | Separate Validator module |
| FR-10: State Panel display | Multiple data structures (queue, distance table, flow values) must be surfaced per algorithm | StateSnapshot must carry typed payload |
| NFR-04: Code style | No STL containers in model; forces custom linked structures or arrays | Custom data structures throughout |
| FR-02: 10 hardcoded graphs | All graph data is static; no file I/O or database needed | Inline/compile-time graph data |
| NFR-06: Testability | Algorithms must compile headlessly | Algorithm layer has zero GUI dependency |

---

## 4. Selected Architectural Style

**Layered Architecture with State-Snapshot Pattern**

Three layers, with strict downward-only dependency:

```
┌─────────────────────────────────────────────────┐
│              PRESENTATION LAYER                 │
│   (SFML Renderer, StatePanel, AnimController)  │
├─────────────────────────────────────────────────┤
│              APPLICATION LAYER                  │
│    (LevelManager, ScoreManager, Validator)      │
├─────────────────────────────────────────────────┤
│                DOMAIN LAYER                     │
│         (Graph, GraphAlgorithms)                │
└─────────────────────────────────────────────────┘
```

**Rationale:** The layered style cleanly enforces NFR-02 (no SFML in domain code), supports FR-04 (step mode via StateSnapshot list), and keeps algorithm testing headless. See ADR-001.

**State-Snapshot Pattern:** Each algorithm returns an array/list of `StateSnapshot` structs. Each snapshot encodes the complete algorithm state at one meaningful step (which vertices are visited, what the queue contains, current distances, etc.). The AnimController consumes snapshots one at a time in Step mode, or replays them all in Run mode. This decouples algorithm execution from render timing.

---

## 5. Major Components / Modules

### 5.1 Domain Layer

#### `Graph` (Graph.h / Graph.cpp)
- Owns all vertices and edges.
- Maintains adjacency list as an array of linked lists (`new`/`delete`).
- Provides: `addVertex`, `addEdge`, `getNeighbours`, `getEdge`, `vertexCount`, `edgeCount`.
- Supports both directed and undirected graphs. For undirected, both directions are stored.
- Capacity is stored per edge (used only in Mission 5.2).
- **Must not include any SFML header.**

#### `GraphAlgorithms` (GraphAlgorithms.h / GraphAlgorithms.cpp)
- Pure functions / static methods; takes a `Graph*` and parameters, returns a `StateSnapshotList*`.
- Implements all 10 algorithms: BFS, DFS, Dijkstra, Bellman-Ford, Kruskal+UnionFind, Prim, Kahn Topological Sort, Bipartite BFS, Bridges+ArticulationPoints, Edmonds-Karp.
- Each algorithm returns its result AND the sequence of intermediate snapshots.
- **Must not include any SFML header.**
- **Must not call any Renderer, StatePanel, or LevelManager function.**

#### `StateSnapshot` (StateSnapshot.h)
- Plain data struct. Contains: `int* visitedVertices`, `int* queueContents`, `int* distances`, `int* parentMap`, `int** flowMatrix`, `int stepType`, `int highlightVertex`, `int highlightEdge`, plus any other fields an algorithm needs.
- Snapshots are plain C++ structs with raw arrays. No SFML types.

### 5.2 Application Layer

#### `LevelManager` (LevelManager.h / LevelManager.cpp)
- Owns the 10 mission definitions (graph data, mission text, algorithm type, reference answer).
- Provides: `loadMission(int act, int mission)` → returns `MissionData*`.
- Constructs the `Graph` object for each mission from inline hardcoded data.
- Stores the reference answer for Validator use.
- **Does not call Renderer or SFML.**

#### `ScoreManager` (ScoreManager.h / ScoreManager.cpp)
- Tracks heat (current and capacity) and mistake count for the active mission.
- Applies heat formula: `heatCapacity = ceil(1.5 * refCost) + 2` (route missions only).
- Computes star rating from result quality and mistake count.
- Provides: `addHeat(int amount)`, `addMistake()`, `isOver()`, `computeStars(bool optimal, float ratio, bool valid)`.
- Stores per-mission completion status (0–3 stars) for the campaign map.

#### `Validator` (Validator.h / Validator.cpp)
- Called after player completes a mission action, not inside the render loop.
- Compares player's result against `LevelManager`'s reference answer using correctness invariants:
  - Traversal: every reachable vertex visited once; parent links correspond to real edges.
  - Shortest path: reconstructed path is valid; total weight equals reported distance.
  - MST: V-1 edges, connected, acyclic; weight matches reference.
  - Topological order: for every directed edge (u,v), u appears before v.
  - Bipartite: no edge connects same-colour vertices.
  - Bridges/Articulation: removal of reported item increases component count.
  - Max-flow: flow conservation holds; value equals min-cut capacity.
- Returns a `ValidationResult` struct: `bool valid`, `bool optimal`, `float costRatio`.

### 5.3 Presentation Layer

#### `Renderer` (Renderer.h / Renderer.cpp)
- Owns the SFML `RenderWindow`.
- Draws vertices (circles + labels), edges (lines + weight labels), colour-coded by state.
- Receives a `RenderState*` from AnimController each frame and renders accordingly.
- Applies visual conventions: grey / gold / blue / teal / green / red, plus secondary cues (outline, dashed line, icon).
- **Must not call GraphAlgorithms or Validator directly.**

#### `StatePanel` (StatePanel.h / StatePanel.cpp)
- Draws the algorithm state sidebar (queue contents, distance table, flow values, etc.).
- Reads from the current `StateSnapshot` provided by AnimController.
- Uses SFML `sf::Text` and `sf::RectangleShape`.

#### `AnimController` (AnimController.h / AnimController.cpp)
- Holds the `StateSnapshotList*` returned by the algorithm.
- In **Step mode**: advances one snapshot per player button press; notifies Renderer + StatePanel.
- In **Run mode**: advances all snapshots automatically with a fixed time delay.
- Provides: `stepForward()`, `runAll()`, `restart()`, `currentSnapshot()`.

#### `UIController` (UIController.h / UIController.cpp)
- Handles SFML event loop (mouse clicks, button presses).
- Routes vertex/edge click events to the active mission handler.
- Routes Step/Run/Restart button events to AnimController.
- Displays: Main Menu screen, Campaign Map screen, Level screen (canvas + controls + state panel), Result screen.

---

## 6. Interfaces / Interactions Between Components

```
UIController
    │ user clicks vertex/edge/button
    ▼
AnimController ◄──────────── StateSnapshotList* ──────── GraphAlgorithms
    │ currentSnapshot()
    ├──► Renderer (draw graph with highlights)
    └──► StatePanel (draw algorithm state)

UIController ──► LevelManager (loadMission) ──► Graph (constructed)
                      │
                      └──► Validator (referenceAnswer)

UIController ──► ScoreManager (addHeat / addMistake)
                      │
                      └──► Validator.validate() ──► ValidationResult ──► ScoreManager.computeStars()
```

**Key interface rules:**
- `GraphAlgorithms` takes `Graph*`, returns `StateSnapshotList*`. It never touches SFML.
- `Validator` takes `PlayerResult*` + `ReferenceAnswer*`, returns `ValidationResult`. It never touches SFML.
- `Renderer` only reads `RenderState*`. It never calls any domain or application module directly.
- `LevelManager` constructs `Graph*` from inline data. It never constructs an SFML object.

---

## 7. External Systems / Services

None. The game is fully offline. No network calls, no file I/O beyond reading/writing nothing at runtime (all graph data is compiled in). SFML 3.0 is the only external library.

---

## 8. Data Responsibilities

| Data | Owner | Lifetime |
|---|---|---|
| Graph vertices + edges | `Graph` | Per mission (destroyed on restart/new mission) |
| StateSnapshot list | `GraphAlgorithms` (produced) → `AnimController` (consumed) | Per algorithm run |
| Reference answer | `LevelManager` | Per mission |
| Heat / mistake count | `ScoreManager` | Per mission |
| Campaign star ratings | `ScoreManager` | Entire session (not persisted) |
| Render state | `AnimController` → `Renderer` | Per frame |

**No persistent storage.** Campaign progress is session-only (not saved to disk). This is acceptable for a course prototype.

---

## 9. Architectural Constraints

- C9-01: No SFML header in `Graph.h`, `GraphAlgorithms.h`, `Validator.h`, `LevelManager.h`, or `ScoreManager.h`.
- C9-02: `new`/`delete` only for dynamic allocation in domain and application layers.
- C9-03: No `vector`, `enum`/`enum class`, `<algorithm>`, `<limits>` in domain or application layers.
- C9-04: `.h` + `.cpp` file pair per module; no implementation in headers.
- C9-05: All 10 mission graphs defined as inline constants in `LevelManager.cpp`; no external data files.
- C9-06: Validator must be called from UIController or ScoreManager after a player action completes — never from inside the SFML render/draw call.

---

## 10. Architecture Diagram

```
┌──────────────────────────────────────────────────────────┐
│                    SFML Window (OS)                      │
├──────────────────────────────────────────────────────────┤
│                   PRESENTATION LAYER                     │
│  ┌────────────┐  ┌────────────┐  ┌──────────────────┐   │
│  │  Renderer  │  │ StatePanel │  │  AnimController  │   │
│  └─────┬──────┘  └─────┬──────┘  └────────┬─────────┘   │
│        └───────────────┴─────────────────┘              │
│                        │  RenderState / Snapshot         │
├────────────────────────┼─────────────────────────────────┤
│                   APPLICATION LAYER                      │
│  ┌──────────────┐  ┌──────────────┐  ┌───────────────┐  │
│  │ LevelManager │  │ ScoreManager │  │   Validator   │  │
│  └──────┬───────┘  └──────────────┘  └───────────────┘  │
│         │  Graph*                                        │
├─────────┼────────────────────────────────────────────────┤
│         │             DOMAIN LAYER                       │
│  ┌──────▼──────┐  ┌──────────────────────────────────┐  │
│  │    Graph    │  │        GraphAlgorithms            │  │
│  │ (Vertices,  │◄─┤  BFS, DFS, Dijkstra, BF, Kruskal │  │
│  │  Edges,     │  │  Prim, Topo, Bipartite, Bridges,  │  │
│  │  AdjList)   │  │  EdmondsKarp                      │  │
│  └─────────────┘  └──────────────────────────────────┘  │
└──────────────────────────────────────────────────────────┘
         UIController (event loop — bridges all layers)
```

---

## 11. ADR References

- [ADR-001: Architectural Style — Layered + State-Snapshot](./ADR/ADR-001-architecture-style.md)
- [ADR-002: Data Persistence — Session-Only, No Disk Storage](./ADR/ADR-002-data-persistence.md)
- [ADR-003: Algorithm Execution — State-Snapshot List Pattern](./ADR/ADR-003-algorithm-execution-pattern.md)
