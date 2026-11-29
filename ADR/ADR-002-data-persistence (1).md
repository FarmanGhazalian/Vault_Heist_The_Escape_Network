# ADR-002: Data Persistence — Session-Only, No Disk Storage

**Status:** Accepted  
**Date:** 2026-11-29  

---

## Context

The game needs to track: (a) campaign progress (which missions completed, star counts), and (b) graph data for 10 missions. A decision is needed on whether this data persists to disk between sessions.

---

## Alternatives Considered

| Option | Description | Trade-off |
|---|---|---|
| **File I/O (JSON/CSV/binary)** | Save campaign progress to a file; load graph data from files | Adds file parsing complexity, error handling, and a file format dependency. Graph data is static and never changes — no reason to put it in files. |
| **SQLite database** | Use an embedded DB for progress | Massively over-engineered for a 10-mission prototype with no user accounts. |
| **Session-only in-memory (selected)** | Campaign progress lives in `ScoreManager` during runtime; graph data hardcoded in `LevelManager.cpp` | Zero external dependency; all graph data is static and known at compile time. |

---

## Decision

**No disk persistence.** Campaign progress is session-only (lives in `ScoreManager`). All 10 mission graphs are defined as `const int` arrays inside `LevelManager.cpp` — compiled into the executable.

---

## Rationale

- All 10 mission graphs are small, fixed, and predefined. There is no value in loading them from files.
- The DSA deliverable spec explicitly states "ten predefined graphs" — they never change between runs.
- Eliminating file I/O removes an entire category of bugs (missing files, bad paths, parse errors).
- A course prototype does not need persistent player saves.
- Consistent with the code style constraint: no external libraries beyond SFML.

---

## Trade-offs / Consequences

- **Pro:** Zero file dependency. Game runs identically on any machine.
- **Pro:** No file parsing code to write or test.
- **Con:** Campaign progress resets on every run. Acceptable for a prototype evaluated in a single demo session.
- **Con:** To change a graph, the student must edit `LevelManager.cpp` and recompile. Acceptable — graphs are fixed by the assignment specification.
- **Consequence:** `LevelManager.cpp` will be relatively long (10 graph definitions). Keep each graph's data in a clearly labelled `const` block with a comment naming the mission.
