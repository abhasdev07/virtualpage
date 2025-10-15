# Convert Demand-Paged Virtual Memory Project into a REST-backed Interactive Web App

**Goal:** Turn the existing C++ demand-paged virtual memory simulation into a clean REST API backend and an attractive, dynamic frontend. This document contains a step-by-step implementation plan, code examples, integration notes for the repo, testing steps, and UX polish checklist for evaluation.

---

## 0. Prerequisites

- Basic C++17 toolchain: `g++` (or `clang++`) and `make`.
- Node / npm (optional, for frontend tooling but not required).
- A lightweight C++ web framework: **Crow** (recommended) or **Drogon** / **CppRestSDK** if you prefer.
- Familiarity with the repository structure (files like `master.cpp`, `mmu.cpp`, `process.cpp`, `sched.cpp`, `Makefile`).

---

## 1. High-level design

**Architecture:**

```
Browser (index.html + JS)  <--HTTP(S)-->  C++ REST Server (Crow)  --> Simulation core (mmu.cpp / master.cpp)
```

- Frontend sends a POST `/simulate` with parameters. Backend runs or steps the simulation and returns JSON describing the memory/frame state for each time step.
- Backend keeps simulation state server-side (so frontend can request `/state` or `/next-step`).

---

## 2. Repo changes overview

Add or modify files:

- `server/` (new folder)
  - `server.cpp` (Crow server + API routes)
  - `sim_wrapper.h / sim_wrapper.cpp` (adapts existing simulation functions to the API)
  - `crow_all.h` (single-header Crow or include via submodule)
- `web/` (frontend)
  - `index.html` (interactive UI)
  - `app.js` (frontend logic) — optional if inline script
  - `styles.css` or Tailwind CDN usage
- update `Makefile` or add `server/Makefile`
- Small refactor of existing `mmu.cpp` / `master.cpp` to expose functions instead of `main()` behavior (if necessary)

---

## 3. Step-by-step Implementation

### Step 1 — Add Crow to the repo

1. Download `crow_all.h` (single header) and place it in `server/includes/` or `server/`.
2. Add `-lpthread` to linking flags in Makefile.

**Why Crow?** Minimal, header-only, JSON helpers, easy to learn.

---

### Step 2 — Refactor simulation core to expose an API-friendly interface

**Goal:** Make your simulation callable from other C++ files (not only `main`).

Actions:
- Identify the core simulation routine(s) in `master.cpp` / `mmu.cpp`.
- Extract a function such as:

```cpp
// sim_core.h
#pragma once
#include <vector>
#include <string>

struct SimRequest {
    std::string algorithm;
    int numFrames;
    std::vector<int> referenceString;
};

struct StepState {
    int step;
    std::vector<int> frames;
    bool pageFault;
    int evicted; // -1 if none
};

std::vector<StepState> runSimulation(const SimRequest &req);
```

- Implement `runSimulation` in `sim_core.cpp` by wrapping your existing logic. It should not call `exit()` or print to console — return structures instead.

**Tips:**
- Keep `runSimulation` deterministic and side-effect free (no `cin` / `cout`).
- If your simulation uses global variables, isolate or wrap them into a class that can hold state.

---

### Step 3 — Build the Crow server

Create `server.cpp` with routes:

- `POST /simulate` — starts a simulation for the provided parameters and returns `{"status":"ok

