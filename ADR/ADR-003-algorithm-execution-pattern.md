# ADR-003: Algorithm Execution — State-Snapshot List Pattern

**Status:** Accepted  
**Date:** 2026-11-29  

---

## Context

The game requires that players see intermediate algorithm states and can step through them one at a time (Step mode) or watch them play out automatically (Run mode). The core problem is: **how does algorithm code "pause" between steps without breaking C++'s synchronous execution model?**

---

## Alternatives Considered

| Option | Description | Trade-off |
|---|---|---|
| **Coroutines (C++20 `co_yield`)** | Algorithm is a coroutine; yields state to the renderer after each step | Clean syntax, but complex mental model; requires the presentation layer to know about coroutine handles. Hard to test without running in context. |
| **Threads + mutex** | Algorithm runs in a background thread; signals main thread on each step | Introduces race conditions; significantly more complex; overkill for a small game. |
| **Callback / observer** | Algorithm calls a provided callback after each step | Couples algorithm to callback signature; harder to test headlessly. |
| **State-Snapshot list (selected)** | Algorithm runs to completion synchronously and produces a list of snapshots; `AnimController` consumes them | Algorithm is a pure function; trivially testable; no threading; supports both step and run mode from the same list. |

---

## Decision

Each algorithm function in `GraphAlgorithms` runs synchronously from start to finish and returns a `StateSnapshotList*` — an array of `StateSnapshot` structs, one per meaningful algorithm step. `AnimController` holds this list and advances through it on player button presses (Step mode) or a timer (Run mode).

---

## Rationale

- Algorithms remain pure functions: `StateSnapshotList* runBFS(Graph* g, int start)`. No SFML, no callbacks, no threads. Testable by calling directly and checking the snapshot array.
- `AnimController` owns all playback timing. Renderer and StatePanel just read the current snapshot — they never need to know about algorithm internals.
- Simple to implement with raw arrays: `StateSnapshotList` is a struct with `StateSnapshot* snapshots` and `int count`.
- Consistent with DSA deliverable spec Section 4.1: "Each algorithm should return its result and relevant execution states to the visualization module."

---

## Trade-offs / Consequences

- **Pro:** Algorithms are trivially headless-testable.
- **Pro:** Step mode and Run mode share the same snapshot list — no duplicate logic.
- **Pro:** Rewinding is free — just reset the snapshot index.
- **Con:** Memory: entire execution history is kept in memory until the mission ends. Acceptable for graphs with ≤20 vertices and ≤40 edges (worst case: Edmonds-Karp may produce ~200 snapshots — still small).
- **Con:** Player interaction (choosing the next vertex in Dijkstra) cannot change the algorithm's internal snapshot list after it is generated. **Resolution:** For player-decision missions, the algorithm generates the snapshot list for the *correct* algorithm execution. The player's choice is compared to the correct next step in each snapshot. If the player picks wrong, a mistake penalty is applied by `ScoreManager` — the snapshot list itself does not branch. This is the simplest approach and matches the DSA deliverable's intent (the algorithm state is always correct; the player is learning to replicate it).
- **Consequence:** `StateSnapshot` struct must carry enough data to describe every algorithm's state. It will have unused fields depending on which algorithm is running. Document which fields are used by which algorithm in `StateSnapshot.h`.
