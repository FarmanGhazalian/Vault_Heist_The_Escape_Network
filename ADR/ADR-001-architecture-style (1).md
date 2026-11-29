# ADR-001: Architectural Style — Layered Architecture with State-Snapshot Pattern

**Status:** Accepted  
**Date:** 2026-11-29  

---

## Context

The project must implement 10 graph algorithms as an interactive educational game in C++20 + SFML 3.0. Two hard constraints drive every architectural decision:

1. **Algorithm code must be testable without an SFML window.** (NFR-02, NFR-06)
2. **Algorithms must be pauseable mid-execution** so the player can interact step-by-step. (FR-04)

The team must choose an overall architectural style that satisfies these constraints while keeping the codebase understandable for a 2-person student team.

---

## Alternatives Considered

| Option | Description | Trade-off |
|---|---|---|
| **Monolithic / Single-file** | All code in main.cpp | Simple to start, impossible to test algorithms without SFML; violates NFR-02. Rejected. |
| **MVC (Model-View-Controller)** | Model = Graph+Algorithms, View = SFML, Controller = UI | Good separation but MVC doesn't naturally handle step-by-step algorithm pausing without additional patterns. Would still need snapshot mechanism. |
| **Event-Sourcing (full)** | All state changes as immutable events | Overkill for a 10-mission prototype; complex to implement with raw arrays and no STL. Explicitly rejected by DSA deliverable spec (Section 4.1). |
| **Layered + State-Snapshot (selected)** | 3 strict layers; algorithms produce a list of snapshots | Clean layer separation enforces testability; snapshot list naturally supports step/run mode; straightforward to implement without STL. |

---

## Decision

Use a **three-layer architecture** (Domain → Application → Presentation) with strict downward-only dependencies, combined with the **State-Snapshot pattern** for algorithm execution.

- Domain Layer: `Graph`, `GraphAlgorithms`, `StateSnapshot` — zero SFML dependency.
- Application Layer: `LevelManager`, `ScoreManager`, `Validator` — zero SFML dependency.
- Presentation Layer: `Renderer`, `StatePanel`, `AnimController`, `UIController` — SFML allowed.

Each algorithm call returns a `StateSnapshotList*` — a pre-computed sequence of algorithm states. `AnimController` consumes one snapshot per step in Step mode, or all snapshots sequentially in Run mode.

---

## Rationale

- Layered separation directly enforces NFR-02: the domain layer has no SFML header, so algorithms can be called in a headless test.
- State-Snapshot list directly enables FR-04 (Step/Run mode) without coroutines, threads, or callbacks.
- Simple enough for a 2-person team using raw arrays.
- Consistent with DSA deliverable Section 4.1 ("Keep algorithm logic independent of the graphical interface").

---

## Trade-offs / Consequences

- **Pro:** Algorithms are fully testable without SFML. Building a headless test harness is straightforward.
- **Pro:** Step mode is free — just advance the snapshot index.
- **Con:** Memory: a snapshot list for a large graph could be large. Acceptable because all mission graphs have ≤20 vertices and ≤40 edges.
- **Con:** Snapshots must be allocated and freed correctly. With `new`/`delete` only, memory discipline is required.
- **Consequence:** `UIController` acts as a cross-layer coordinator (connects events to both application and presentation), which is a minor violation of strict layering. This is acceptable and documented.
