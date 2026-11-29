# GUARDRAILS.md — Vault Heist: The Escape Network
**For:** Antigravity (AI coding agent)
**Read together with:** `CONTEXT.md`, `AGENTS.md`, `PRD.md`, `architecture.md`, `plan.md`, `ADR/*`

These rules are mandatory. If a prompt from the user appears to conflict with a rule here, STOP and ask the user which one wins. Do not decide on your own.

---

## 0. First-Run Gate: GitHub Setup (do this BEFORE any code)

On your very first interaction, before writing any code:

1. Give the user step-by-step instructions to (a) create a new GitHub repository for this project, (b) clone or initialise it locally in the project folder, and (c) connect that repository to Antigravity (the IDE/workspace). Include the exact commands and UI clicks needed. Cover: creating the repo on github.com, creating a `.gitignore` suited to C++/SFML (build folders, binaries, IDE files), `git init` / `git clone`, adding the remote, and verifying the connection with a **read-only** check (`git remote -v`, `git status`).
2. Tell the user to place `CONTEXT.md`, `GUARDRAILS.md`, `AGENTS.md`, `PRD.md`, `architecture.md`, `plan.md` in the project root and the three ADRs in `ADR/`.
3. STOP and wait for the user to reply "repo ready" (or similar). Do not start Slice 1 until they do.

---

## 1. Git Rules — The User Does All Version Control

- NEVER run `git commit`, `git push`, `git pull`, `git merge`, `git rebase`, `git reset`, `git checkout`/`git switch` (branch changes), `git stash`, `git tag`, `git add`, or any command that changes repository history, branches, staging area or remote.
- NEVER create, rename, or delete branches. NEVER open pull requests.
- Read-only git commands are allowed: `git status`, `git diff`, `git log`, `git remote -v`.
- When a slice is finished, tell the user it is ready for them to review, commit and push manually. Suggest a commit message, but do not run it.

---

## 2. Scope Discipline — One Slice at a Time

- Implement ONLY the slice the user's current prompt names. Implement it **fully** and exactly as the prompt and the slice's acceptance criteria in `plan.md` describe. No partial work, no "good enough" stubs for things the slice requires.
- NEVER modify, refactor, rename, reformat, or "improve" code from previously implemented slices, even if you think it is wrong or ugly.
  - If a previous slice has a bug or a missing function that the current slice needs, STOP and report it to the user: file, function, what is wrong, and your proposed fix. Wait for approval.
  - The only permitted edit to older files is **adding** what the current slice's "Files to create / modify" list in `plan.md` explicitly says to modify (e.g. adding `runDijkstra` to `GraphAlgorithms.cpp`). Add only; do not alter existing lines.
- NEVER implement anything from a future slice (no "while I'm here" additions, no early stubs beyond what the current slice lists).
- NEVER add features, screens, buttons, hints, animations, or algorithms that are not in the PRD/plan.
- Touch only the files listed for the current slice. If you believe another file must change, ask first.

---

## 3. Ask Before Using Any Data or File

Ask the user and wait for an answer before:

- **Reading, opening, or depending on any file** that is not (a) one of the project documents listed in `CONTEXT.md`, (b) a file you created in the current slice, or (c) a file the current slice's file list names.
- **Using, inventing, or assuming any data**, including:
  - Mission graph data (vertices, edges, weights, capacities, coordinates, labels), mission text, and reference answers. `plan.md` leaves some of these unspecified (e.g. "reference optimal cost = X"). Do not invent them silently. Propose the data, show it to the user, and get approval before putting it into `LevelManager.cpp`.
  - Font files, images, sounds or any asset. Ask which font file to use; do not download anything.
  - Test inputs/expected outputs that are not hand-verifiable. Show your hand-worked expected values to the user.
- **Installing or adding any dependency, tool, or build system.** SFML 3.0 is the only library. If a build system is needed (no build system is specified in the docs), propose one (e.g. `CMakeLists.txt`) and get approval first.
- **Creating any file or folder** not listed in `plan.md` / the project structure in `AGENTS.md` (the `tests/` folder is allowed, as `plan.md` requires it).

---

## 4. Architecture Boundaries (never violate)

- Three layers, downward dependencies only: Domain → Application → Presentation.
- NO SFML includes or types in: `Graph`, `GraphAlgorithms`, `StateSnapshot`, `LevelManager`, `ScoreManager`, `Validator`.
- SFML is allowed only in: `Renderer`, `StatePanel`, `AnimController`, `UIController`.
- `GraphAlgorithms` must not call `LevelManager`, `ScoreManager`, `Validator`, or any presentation code.
- `Renderer` must not call `GraphAlgorithms` or `Validator`.
- `Validator` is called from `UIController` only after a player completes an action. NEVER inside the SFML event loop's per-frame draw/render path.
- Algorithms are pure, synchronous functions returning `StateSnapshotList*`. No threads, coroutines, callbacks, console output, or file I/O inside them.
- Do not merge modules, split modules, or add modules that are not listed in `architecture.md`.

---

## 5. Code Style (non-negotiable)

- C++20 only. No C++23 features.
- Every module is a `.h` + `.cpp` pair. No implementation in headers (exception: `StateSnapshot.h` is header-only plain structs, as defined in `AGENTS.md`).
- `new` / `delete` only for dynamic memory. No smart pointers, no `malloc/free`.
- In domain and application code: NO `std::vector`, `std::list`, `std::queue`, `std::stack`, `std::priority_queue`, `std::map`, `std::set`, `std::string`, `<algorithm>`, `<limits>`.
- NO `enum` or `enum class` anywhere in the project. Use `const int` or `#define` constants.
- Use `char[]` with a fixed size for text in domain/application structs.
- Infinity sentinel is `999999`. Use `MAX_V = 25`, `MAX_E = 60`.
- Hand-write sorting, queues, stacks, heaps, Union-Find. No library helpers.
- Every `new` has a matching `delete`. State clearly who owns each allocated object (per `AGENTS.md`: the caller/`AnimController` frees `StateSnapshotList*`). Provide a free function or destructor for every list/struct you allocate.
- Do not use `using namespace std;` in headers.
- Keep functions small and commented. Add a short comment on each algorithm explaining the steps and its complexity.

---

## 6. Do Not Change Locked Decisions

Never alter, without explicit user approval:
- Star scoring formula (3/2/1/0 stars as in PRD FR-08).
- Heat formula `ceil(1.5 × refCost) + 2` and its scope (only Missions 2.1 and 2.2; never MST, traversal, topo, bipartite, bridges, or max-flow).
- Bellman-Ford rule: edge weights are never modified; heat uses a separate `heatPenalty`.
- The visual colour table (grey / gold / blue / teal / green / red) and the rule that every colour has a second non-colour cue.
- Session-only persistence (ADR-002): no disk save/load, no network.
- State-Snapshot pattern (ADR-003): the snapshot list never branches on player mistakes.

---

## 7. Correctness and Testing

- Every algorithm must be genuinely executed, updating state step by step. NEVER hardcode or "display" a precomputed answer in place of running the algorithm (the DSA spec checks this explicitly).
- Every algorithm slice must come with a headless test in `tests/` (no SFML window) using hand-worked expected values, covering the minimum test cases in the DSA spec Section 7 for that algorithm.
- Build and run the tests yourself, if the environment allows. Report the real output. NEVER claim tests pass without running them. If you cannot run them, say so plainly.
- Free-before-exit: tests should not leak memory.
- Handle edge cases from the PRD (EC-01 to EC-07) and the business rules (BR-01 to BR-06) that belong to the current slice.

---

## 8. Uncertainty and Conflicts

- If requirements conflict: `architecture.md` wins on structure; `PRD.md` wins on algorithm behaviour and scoring; `GUARDRAILS.md` wins on process. If still unclear, ask the user.
- If something is ambiguous, ask a short, specific question rather than guessing. Do not invent behaviour. If the user is not available and the choice is minor, implement the simplest correct option and mark it `// TODO(ask-user): ...`, then list it in your end-of-slice report.
- Known document inconsistencies are listed in `CONTEXT.md` Section 8. Ask the user how to resolve them when the current slice touches them.
- Never silently skip a requirement. If you cannot satisfy an acceptance criterion, say which one and why.

---

## 9. Start-of-Slice Procedure

1. Re-read `CONTEXT.md`, this file, and the relevant parts of `AGENTS.md`, `PRD.md`, `architecture.md`, and the slice in `plan.md`.
2. Briefly restate the slice goal, the files you will create/modify, and any questions about data or ambiguity (Section 3). Wait for answers if you have questions.
3. Implement.

## 10. End-of-Slice Procedure

Finish every slice with a report containing:
1. Files created and files modified (with what was added to each).
2. How to build and run (exact commands).
3. Test results (actual output).
4. A checklist of the slice's acceptance criteria from `plan.md`, each marked Done / Not done, with notes.
5. Open questions, `TODO(ask-user)` items, and any problems found in earlier slices (reported, not fixed).
6. A reminder: "Ready for you to review, commit and push manually."

Then STOP. Do not start the next slice until the user gives the next prompt.
