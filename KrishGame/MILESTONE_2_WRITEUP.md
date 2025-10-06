## Milestone 2 – Individual Writeup (Krish)

### Overview
For Project 2, we extended our engine to support explicit time control and foundational networking. My individual focus areas were: a robust, adjustable `Timeline` and a practical debug system that made shipping and diagnosing issues feasible across macOS/Linux/Windows.

This writeup summarizes the design choices, what worked, and what I would change next.

### Individual Architecture
- **Module boundaries**
  - Engine loop (`Engine`): Orchestrates input, timeline tick, fixed updates, variable updates, rendering; owns a `Timeline`, polls SDL events, and delegates to `IGame`.
  - Game layer (`TheGame`, `NetworkedGame`, `PeerGame`): Spawns entities, interprets input into velocities, and performs high-level game logic. Networked modes package snapshots and consume server state.
  - Time (`Timeline`): High-resolution, scaled, pausable clock; the single source of truth for `dt` used everywhere.
  - Entities (`Entity`, `EntityManager`, `EntityPool`, `DestructionQueue`): Index+generation IDs, pooled allocation, deferred destruction, texture binding, and animation frame stepping.
  - Physics (`Physics`): Gravity, SAT collision (poly/circle/ellipse), resolution and positional correction; world vertices update.
  - Window/Render (`WindowManager`): Creates SDL window/renderer for clients; server uses software renderer for headless texture queries.
  - Input (`inputHandler`): Maps abstract keys to SDL scancodes; no game-specific logic here.
  - Networking (`NetworkManager` + `network_protocol.h`): ZMQ PUSH/PULL and PUB/SUB; serializable wire structs for move batches, create/destroy, and server state.
  - Debugging (`debug_system` + `debug_config`): Logging, memory and entity lifecycle tracking, timers, crash handling.

- **Data flow**
  1) SDL events -> `Engine` -> `inputHandler` queries -> `IGame::update` adjusts entity velocities.
  2) `Timeline::tick()` -> `dt` -> physics integration, collision, and entity updates in `EntityManager`.
  3) `EntityManager` animates frames and renders via `WindowManager::renderer`.
  4) Networked: Client builds `NetEntitySnapshot` for owned entity -> `NetworkManager::queueMoveBatch` (PUSH). Server polls, validates ownership, updates state, then publishes `StateHeader + StateEntity[]` (PUB). Client SUB consumes and reconciles authoritative state.

- **Threading model**
  - Client: Main thread runs SDL + render; `JobSystem` thread-pool executes gravity/collision batches per frame; networking has a dedicated client thread that flushes the outbound queue and ingests server snapshots.
  - Server: Main thread advances simulation and broadcasts; ZeroMQ sockets are non-blocking to avoid head-of-line blocking; entity updates and state assembly are kept lock-scoped and minimal.

- **Ownership and synchronization**
  - Entity ownership is captured via `ownerClientId`; the server enforces that only the owner’s snapshots can mutate that entity.
  - `EntityManager` guards accesses with a mutex; collision contact aggregation uses a mutex; network state caches use their own mutexes.
  - Deferred destruction via `DestructionQueue` prevents container invalidation during iteration.

- **Timeline integration points**
  - The engine computes `dt` once per frame from `Timeline`; both physics and animation consume the same scaled `dt`.
  - Input toggles: `P` toggles pause, Up/Down multiply scale; debounce prevents rapid toggling.

### Time Representation and Controls
- **Explicit timeline**: Implemented `Timeline` to represent scaled, pausable time, anchored to a high-resolution clock. It exposes `tick()`, `pause()/unpause()/togglePause()`, and `setScale()/multiplyScale()` with clamped ranges. In the engine loop, all motion is driven from `dtSeconds = timeline.tick()` rather than frame count.
- **Object motion bound to time**: In `Engine`, the main loop uses the scaled `dt` for gravity, updates, collision detection, and interpolation. This ensures gameplay remains stable when paused or sped up.
- **Pause/unpause**: Press `P` to toggle pause. While paused, `tick()` returns 0 and motion halts deterministically.
- **Time scale changes**: Press Up/Down arrows to multiply time scale (0.5x–8x internally; assignment goals of 0.5x and 2x are covered). No other systems require code changes to benefit from time scaling, which demonstrates clean separation of concerns.
- **Input binding**: The input system maps `PAUSE_TOGGLE`, `SPEED_INC`, and `SPEED_DEC` to SDL scancodes. The engine applies a short debounce to avoid accidental rapid toggles.

### Client–Server Architecture (0MQ)
- **Design**: A headless server publishes authoritative state and ingests client messages; clients render with SDL. The server owns global environment elements (e.g., moving platforms) and rebroadcasts consistent state to all clients.
- **Message model**: Clients push `MOVE_BATCH`, `CREATE`, and `DESTROY` messages. The server validates ownership (anti-tamper), applies updates, and broadcasts compact state frames containing per-entity position, velocity, scaling, active flags, and texture IDs.
- **Late joins**: Clients can start anytime. SUB sockets conflate to the newest snapshot, enabling late joiners to converge quickly.
- **Three+ clients**: The server loop and messaging are designed to handle at least three concurrent clients running as separate processes with no shared memory.

### Multithreaded Game Loop
- **Job system**: I added a simple thread-pool based job system to parallelize work (gravity, broad-phase collision checks, and collision resolution batches). The engine composes per-frame job batches and blocks until completion for deterministic stepping.
- **Data safety**: Collision contact aggregation uses a mutex; entity access is guarded through `EntityManager` with an access mutex. Work partitioning is coarse-grained to reduce contention.
- **Result**: On multi-core systems, this yields smoother frame times and scales naturally as entity counts grow.

### Asynchronicity and Time Decoupling
- **Client rate independence**: Because simulation steps are driven by each client’s local, scaled `Timeline`, one client running at 0.5x or 2.0x does not affect others. Network cadence and rendering cadence vary per client, but reconciliation via server snapshots maintains consistency.
- **Server authority**: The server alone governs moving platforms so all clients observe the same platform positions, while clients locally integrate player movement and synchronize state with the server.
- **Threads per role (server)**: The server polls inbound messages, advances simulation, and publishes snapshots without blocking on slow clients.

### Debug Architecture (My Ownership)
- **Goals**: Make problems diagnosable under load, across platforms, with clear ownership and lifecycle logging.
- **Features**: Component-tagged logging, memory tracking (alloc/dealloc counts, leak warnings), entity lifecycle tracking, timing scopes, crash handling, log rotation hooks, and thread/mutex event traces. All wired via simple macros (DEBUG/INFO/WARN/ERROR/CRIT, START/END_TIMER, TRACK_* helpers).
- **Impact**: Reduced iteration time significantly; enabled quick isolation of race conditions and invalid accesses.

### A Hard Bug on macOS (and Resolution)
- **Symptom**: The game rendered correctly on Linux/Windows but “failed” on macOS—textures wouldn’t load reliably and the window sometimes failed to present consistently in the editor.
- **Root cause**: Sanitizer flags in Debug consumed too much editor heap, starving SDL image loads and causing renderer issues. This wasn’t a cross-platform code bug; it was an environment + build flag interaction.
- **Fix**: Disabled sanitizers by default in the macOS editor environment and verified behavior by toggling the `ENABLE_SANITIZERS` option and build types. After removing the sanitizer pressure, textures loaded and rendering returned to normal.

### Design Choices and Rationale
- **KISS/SOLID/DRY**:
  - Timeline isolates time responsibilities; engine doesn’t special-case pause or scale.
  - Entity ownership (server/clientId) enforces security without complicating entity logic.
  - Job system has a minimal API and avoids over-engineering (no work-stealing complexity needed here).
  - Network protocol uses compact, POD-serializable structs; no dynamic allocation in hot paths.
- **Extensibility**: The clean separation among subsystems (time, input, physics, net, rendering) makes it straightforward to add prediction/reconciliation, state deltas, or authoritative rewinds.

### What Worked Well
- Time scaling and pausing influenced all moving systems transparently.
- Server-driven platforms kept every client visually consistent.
- The debug system paid off repeatedly—especially for nondeterministic issues and multi-threading.

### What Didn’t (Yet) / Improvements
- Collision workloads can still spike; adding a broad-phase (spatial hash or sweep and prune) would cut the N^2 checks.
- More granular timing scopes and periodic performance reports by subsystem would help with regressions.

### Future Work
- Client-side prediction + server reconciliation for tighter control feel.
- Lag compensation and interpolation on remote entities.
- Smarter job partitioning (work-stealing) and a scalable broad-phase.
- Rollback-friendly state snapshots for competitive modes.

