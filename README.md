<div align="center">

# 🕶️ Vault Heist: The Escape Network

**Learn graph algorithms by playing them.**
A heist-themed educational game where *you* execute BFS, Dijkstra, Kruskal, max-flow and more, one decision at a time.

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-3.0-8CC445?logo=sfml&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?logo=windows&logoColor=white)
![IDE](https://img.shields.io/badge/IDE-Visual%20Studio-5C2D91?logo=visualstudio&logoColor=white)
![Missions](https://img.shields.io/badge/Missions-10-DAA520)
![Algorithms](https://img.shields.io/badge/Algorithms-10-228B22)

</div>

---

## 📖 Table of Contents

1. [About the Project](#-about-the-project)
2. [Team and Course](#-team-and-course)
3. [Setup Instructions (Visual Studio)](#-setup-instructions-visual-studio)
4. [Run Instructions](#-run-instructions)
5. [Controls](#-controls)
6. [Architecture](#-architecture)
7. [Project Structure](#-project-structure)
8. [Limitations](#-limitations)

---

## 🎯 About the Project

The thief has escaped the vault, but the city alarm is blaring. The player must guide the thief across a network of districts (**vertices**) connected by streets (**edges**) to reach the Airfield. Edge weights are travel costs, directions are one-way streets, and capacities are the maximum flow a route can carry.

Instead of only *watching* an algorithm run, the player **makes the algorithmic decisions**: choosing the next vertex in BFS, picking the cheapest edge in Kruskal, spotting a critical intersection. The game shows the algorithm's live state (queue, stack, distance table, flow values) and gives immediate feedback through a **heat meter** and a **star rating**.

The campaign has **5 Acts and 10 Missions**, each tied to one concept:

| Act | Missions | Concepts |
|---|---|---|
| 1 | 1.1 Map the City, 1.2 Scout the Districts | Graph representations, BFS, DFS, components, cycle detection |
| 2 | 2.1 Fastest Escape, 2.2 Toll Trap | Dijkstra, Bellman-Ford |
| 3 | 3.1 Build the Tunnel, 3.2 Power the District | Kruskal + Union-Find, Prim |
| 4 | 4.1 Schedule the Heist, 4.2 Crew Assignment | Kahn topological sort, bipartite check |
| 5 | 5.1 Find the Weak Point, 5.2 Escape Capacity | Bridges and articulation points, Edmonds-Karp max flow |

**Key features**

- Real algorithm execution: every step is computed live, never a canned answer
- Step mode and Run mode for every algorithm
- Live State Panel for the algorithm in play
- Heat meter and 0 to 3 star scoring
- Independent answer validation against reference answers and correctness invariants
- Colour-blind friendly: every colour state also has a second cue (outline, dashed line, or label)

---

## 👤 Team and Course

| | |
|---|---|
| **Student** | Farman Ullah |
| **Roll No.** | 25i-3096 |
| **Section** | SE (3A) |
| **University** | FAST NUCES |
| **Instructor** | Usman Habib |
| **Course** | Data Structures and Algorithms (Deliverable 2: Graph Algorithms Game Prototype) |

---

## 🛠️ Setup Instructions (Visual Studio)

### Requirements

- Windows 10 or 11
- Visual Studio 2022 with the **Desktop development with C++** workload
- SFML **3.0** for Visual Studio (download the **VC17** build, matching your 32-bit or 64-bit target, from the [SFML download page](https://www.sfml-dev.org/download/))
- A free TTF font placed in `assets/fonts/`

### Steps

1. **Get the source.** Download or clone the project folder and open the solution (`.sln`) file in Visual Studio.
   <!-- UPDATE: write the exact .sln file name here -->
2. **Extract SFML** somewhere stable, for example `C:\Libraries\SFML-3.0.0`.
3. **Set the language standard.** Project → Properties → *C/C++* → *Language* → **C++ Language Standard** = `ISO C++20 Standard (/std:c++20)`.
4. **Add include directory.** *C/C++* → *General* → **Additional Include Directories** = `C:\Libraries\SFML-3.0.0\include`
5. **Add library directory.** *Linker* → *General* → **Additional Library Directories** = `C:\Libraries\SFML-3.0.0\lib`
6. **Link the SFML libraries.** *Linker* → *Input* → **Additional Dependencies**:
   - Release: `sfml-graphics.lib; sfml-window.lib; sfml-system.lib`
   - Debug: `sfml-graphics-d.lib; sfml-window-d.lib; sfml-system-d.lib`
7. **Copy the DLLs.** Copy the DLLs from `C:\Libraries\SFML-3.0.0\bin` next to the built `.exe` (use the `-d` DLLs for Debug).
8. **Set the working directory** so the font is found. *Debugging* → **Working Directory** = `$(ProjectDir)` (the folder that contains `assets/`).
9. Make sure the build platform (x64 or x86) matches the SFML build you downloaded.

> **Troubleshooting:** if the game opens and immediately closes, the DLLs are missing next to the `.exe`. If text does not show, the working directory is wrong and `assets/fonts/` is not being found.

---

## ▶️ Run Instructions

1. Open the solution file (`.sln`) in Visual Studio 2022.
   <!-- UPDATE: write the exact .sln file name here -->
2. Set the configuration to **Release** (or Debug) and the platform to **x64**. It must match the SFML build you linked in the setup steps.
3. Make sure the SFML DLLs are next to the built `.exe`, and that the **Working Directory** is `$(ProjectDir)` so `assets/fonts/` is found.
4. Build with **Ctrl + Shift + B**, then start with **Ctrl + F5**.
5. The game opens on the Main Menu. Choose **Start Campaign**, then play from Mission 1.1. Each mission unlocks after you complete the previous one.

No internet, database, or save files are needed. All 10 mission graphs are built into the program, and progress lasts for the current session only.

> If the game closes immediately, the DLLs are missing next to the `.exe`. If no text appears, the working directory is wrong.

---

## 🎮 Controls

<!-- UPDATE: check these against the final game and add any keyboard shortcuts you implemented. -->

| Action | How |
|---|---|
| Navigate menus | Click the buttons (Start Campaign, Instructions, Exit) |
| Open a mission | Click an unlocked mission tile on the Campaign Map |
| Select a vertex or edge | Left-click it on the graph canvas |
| **Step** | Click the **Step** button: advances one meaningful algorithm state |
| **Run** | Click the **Run** button: plays the algorithm to completion with animation |
| **Restart** | Click the **Restart** button: restores the mission to its initial state |

**Reading the colours**

| State | Colour | Second cue |
|---|---|---|
| Unvisited | Grey | none |
| Current vertex or edge | Gold | Thicker outline |
| Frontier / candidate | Blue | Dashed edge |
| Visited / processed | Teal | Filled circle |
| Accepted (path or MST) | Green | Bold edge and ✓ label |
| Rejected | Red | ✗ label |

**Scoring**

| Result | Stars |
|---|---|
| Optimal result, no mistakes | ⭐⭐⭐ |
| Within 1.25× reference cost, at most 1 mistake (route missions) | ⭐⭐ |
| Valid completion before the heat or mistake budget runs out | ⭐ |
| Invalid result or budget exhausted | 0 (restart allowed) |

---

## 🏗️ Architecture

The game uses a **three-layer architecture**. Each layer may only use the layer below it, so the algorithm code never depends on the graphics library (SFML). On top of that, algorithms use a **State-Snapshot pattern**: every algorithm runs to completion and returns a list of its states, one per step, which the interface then plays back.

### Layers and modules

| Layer | Module | Responsibility |
|---|---|---|
| **Presentation** (SFML allowed) | `Renderer` | Draws vertices, edges, labels and highlights |
| | `StatePanel` | Shows queue, stack, distance table, MST edges, flow values |
| | `AnimController` | Plays snapshots: one per click in Step mode, automatic in Run mode |
| | `UIController` | Event loop; connects mouse clicks and buttons to the other modules |
| **Application** (no SFML) | `LevelManager` | Loads the 10 missions: graph, mission text, reference answer |
| | `ScoreManager` | Tracks heat, mistakes and stars |
| | `Validator` | Checks the player's result against the reference answer and correctness rules |
| **Domain** (no SFML) | `Graph` | Vertices, edges, weights, capacities, adjacency list |
| | `GraphAlgorithms` | The 10 algorithms, as pure functions |
| | `StateSnapshot` | Plain data structure holding the algorithm state at one step |

### Dependency direction

```
   PRESENTATION   Renderer · StatePanel · AnimController · UIController
        |
        v   uses
   APPLICATION    LevelManager · ScoreManager · Validator
        |
        v   uses
   DOMAIN         Graph · GraphAlgorithms · StateSnapshot
```

### Data flow of one mission

```
LevelManager ──► Graph ──► GraphAlgorithms ──► StateSnapshot list
                                                      |
                                                      v
Renderer + StatePanel  ◄──────────────────────  AnimController
(draw current snapshot)                       (Step / Run playback)

Player result ──► Validator ──► ScoreManager ──► stars
```

**How it works**

1. `LevelManager` builds the mission's `Graph` from hardcoded data, along with the mission text and the reference answer.
2. A `GraphAlgorithms` function (for example `runBFS`) runs synchronously and returns a **list of state snapshots**, one per meaningful step.
3. `AnimController` plays the snapshots back: one per click in Step mode, or automatically in Run mode.
4. `Renderer` and `StatePanel` only *read* the current snapshot to draw the graph and the algorithm state.
5. After the player finishes, `Validator` independently checks the result, and `ScoreManager` turns it into stars.

**Design decisions**

| Decision | Why |
|---|---|
| Layered architecture | Algorithm code has zero SFML dependency, so it can be tested without a window |
| Snapshot list instead of coroutines or threads | Algorithms stay simple pure functions; Step and Run share one list; rewind is free |
| No disk persistence | All 10 graphs are fixed and small; this removes file-I/O bugs |
| Custom data structures | Only `new`/`delete` and raw arrays are used: no STL containers, no `enum` |

---

## 📁 Project Structure

```
vault-heist-d2/
├── src/
│   ├── domain/
│   │   ├── Graph.h / Graph.cpp
│   │   ├── GraphAlgorithms.h / GraphAlgorithms.cpp
│   │   └── StateSnapshot.h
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
├── tests/            Headless algorithm tests (no SFML window needed)
├── assets/
│   └── fonts/        TTF font used for all text
├── ADR/              Architecture Decision Records (001, 002, 003)
├── PRD.md
├── architecture.md
├── plan.md
└── README.md
```

---

## ⚠️ Limitations

- Campaign progress is **session-only**: stars reset when the game closes.
- Graphs are **fixed and hardcoded**; there is no level editor, random generation, zoom, or pan.
- Capped at 25 vertices and 60 edges (the mission graphs use at most 20 vertices and 40 edges).
- Player choices never change the snapshot list; wrong moves only add a mistake or heat penalty.
- Windows and Visual Studio only; other platforms have not been tested.

---

<div align="center">

Made by **Farman Ullah** · FAST NUCES · SE (3A)

</div>
