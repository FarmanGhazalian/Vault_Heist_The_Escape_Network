# Test Checklist & Report — Vault Heist: The Escape Network

**Date:** 2026-12-02  
**Compiler:** `g++ -std=c++20 -Wall -Wextra` (MinGW-w64) for headless suites; MSVC `MSBuild` (`Debug|x64`) for the full SFML 3.0.2 game executable.

---

## 1. Summary

All **10** headless test suites compiled cleanly with zero warnings and passed (`exit code 0`), covering every algorithm, edge case, validator invariant, heat/star scoring rule, and full 10-mission campaign progression.

---

## 2. Headless Test Results (Observed Inputs, Expected & Actual Outputs)

| Suite | Test Case | Inputs | Expected Output | Actual Output | Status |
|---|---|---|---|---|---|
| `test_graph` | Directed & undirected adjacency list + `StateSnapshotList` | 5-vertex directed (6 edges); 3-vertex undirected (2 edges); `StateSnapshotList` lifecycle | Both-way neighbours for undirected; `new`/`delete` clean | Exact adjacency list printed; `All Slice 1 headless tests passed.` | PASS |
| `test_bfs_dfs` | BFS, DFS, components, cycle detection, `validateTraversal` | 5-vertex cyclic graph; 3-vertex tree; single vertex; Mission 1.2 (8V, 7E, 2 components, cycle `A-B-D-C`); `nullptr` | BFS `[0,1,2,3,4]`; DFS `[0,1,3,2,4]` + back-edge `eid=1`; tree `cycleFound=false`; Mission 1.2 `components=2`; `nullptr` error | `All Slice 4 headless BFS/DFS/Components/Cycle/Validator tests passed.` | PASS |
| `test_dijkstra` | Candidate paths, unreachable, zero-weight, negative weight, directed, Mission 2.1, `ScoreManager` | Mission 2.1 (8V, 11 directed edges, source `0`, sink `7`); negative edge `-3`; `refCost` `10/11/1` | Optimal path `[0,1,4,3,6,7]`, cost `14`, settle `[0,1,2,4,3,5,6,7]`; negative edge -> `STEP_ERROR`; caps `17/19/4`; stars `3/2/1/0` | All 8 checks printed `PASS`; `All 8 Slice 5 Dijkstra tests PASSED.` | PASS |
| `test_bellman_ford` | Negative edge without cycle, reachable cycle, unreachable cycle, Mission 2.2, `nullptr` | Mission 2.2 (7V, 9 directed edges with `-4, -3`, source `0`, sink `6`); cycle `1->2->1` (`-6`); disconnected neg cycle | Mission 2.2 `dist[6]=9`, path `[0,2,3,5,6]`, `cycleFound=false`; reachable cycle `hasError=true`; unreachable cycle ignored | All 5 checks printed `PASS`; `All 5 Slice 6 Bellman-Ford tests PASSED.` | PASS |
| `test_kruskal` | Equal-weight MST, disconnected forest, null/directed rejection, Mission 3.1 + `validateMST` | Mission 3.1 (7V, 10 edges); disconnected 4V 2E; directed 2V | Mission 3.1 `6` edges `[6,1,3,0,8,7]`, total weight `19`; disconnected `hasError=true` forest; Validator rejects cycles & wrong counts | All 4 checks printed `PASS`; `All 4 Slice 7 Kruskal tests PASSED.` | PASS |
| `test_prim` | Small MST, Mission 3.2 Prim vs Kruskal cross-check, disconnected, null/directed | Mission 3.2 (7V, 11 edges, start `0`) | Prim MST `[0,3,8,5,7,9]`, weight `18` == Kruskal weight `18`; `validateMST` passes | All 4 checks printed `PASS`; `All 4 Slice 8 Prim tests PASSED.` | PASS |
| `test_topo_bipartite` | DAG order, directed cycle, Mission 4.1, disconnected bipartite, Mission 4.2 bipartite + odd-cycle | Mission 4.1 (6V, 7 directed edges); Mission 4.2 bipartite (6V, 6E) & odd-cycle demo (5V, 5E) | Mission 4.1 unique order `[0,1,2,3,4,5]`; directed cycle -> `hasError=true`; bipartite valid; odd-cycle conflict edge detected | All 5 checks printed `PASS`; `All 5 Slice 9 Topo + Bipartite tests PASSED.` | PASS |
| `test_bridges` | Path graph, simple cycle, `K4`, Mission 5.1 + BFS removal Validator, `nullptr` | Path `0-1-2-3`; 4-cycle; `K4`; Mission 5.1 (8V, 9E) | Path: 3 bridges, 2 cut vertices; Cycle/`K4`: 0/0; Mission 5.1 bridges `{3,4,8}`, cut vertices `{2,3,4,5}`; Validator rejects false positives | All 5 checks printed `PASS`; `All 5 Slice 10 Bridges + Articulation tests PASSED.` | PASS |
| `test_max_flow` | Reverse residual edge, Mission 5.2 max-flow == min-cut + Validator, unreachable sink, null/undirected | 4V reverse-edge network; Mission 5.2 (6V, 8 directed capacity edges, `0->5`) | 4V flow `2`; Mission 5.2 max-flow `16` == min-cut `16`; Validator rejects over-capacity & conservation errors; unreachable `0` | All 4 checks printed `PASS`; `All 4 Slice 11 Edmonds-Karp Max Flow tests PASSED.` | PASS |
| `test_campaign` | Full 10-mission progression & session star accumulation | Sequential `1.1 -> 1.2 -> ... -> 5.2` through `LevelManager`, `GraphAlgorithms`, `Validator`, `ScoreManager` | Initially only `1.1` unlocked; each clear unlocks next mission; final `30/30` stars, `10/10` cleared | All 12 checks printed `PASS`; `All 12 Slice 12 Campaign Integration checks PASSED.` | PASS |

---

## 3. Visual State Second-Cue Verification (`Renderer.cpp`)

| State | RGB Fill | Vertex Second Cue | Edge Second Cue |
|---|---|---|---|
| `VS_UNVISITED` | `(128, 128, 128)` grey | 2px outline | 3px solid line |
| `VS_CURRENT` | `(218, 165, 32)` gold | 5px thick outline + outer halo ring + `*` badge | 5px thick line + `*` label |
| `VS_FRONTIER` | `(70, 130, 180)` blue | Dotted outer ring + `?` badge | Dashed line |
| `VS_VISITED` | `(95, 158, 160)` teal | Filled circle + `v` badge | 3.5px line |
| `VS_ACCEPTED` | `(34, 139, 34)` green | 4px bold outline + `OK` badge | 5.5px bold line + `OK` label |
| `VS_REJECTED` | `(220, 20, 60)` red | 4px thick outline + `X` badge | Dashed line + `X` label |

A live colour + symbol legend is rendered in the `City Network` canvas header via `Renderer::drawLegend`.
