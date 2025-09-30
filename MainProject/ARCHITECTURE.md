## Client–Server Architecture (MainProject/src)

### Goals
- **Authoritative server**: server owns world state and simulation.
- **Thin client**: client sends intent, renders locally, applies server updates.

### Core Modules
- **Networking**: `network_manager.{h,cpp}`
  - ZeroMQ sockets: REQ/REP (client↔server RPC), PUB/SUB (server→clients state).
  - Messages: `REGISTER`, `MOVE`, `CREATE_ENTITY`, `DESTROY_ENTITY`, `STATE <payload>`.
- **Client entry**: `client_main.cpp`
  - Wraps game (`TheGame`) with networking (`NetworkedGame`).
  - Connects to server, registers, runs client thread, forwards input/movement.
- **Server entry**: `server_main.cpp`
  - Starts REP and PUB sockets, creates baseline world, runs server thread.
  - Processes client RPCs, steps simulation, broadcasts `STATE`.
- **Engine loop**: `Engine.{h,cpp}`
  - SDL init, window/renderer via `window_manager`, input polling, timeline, fixed updates.
  - Integrates `EntityManager` updates and rendering per frame.
- **Game logic**: `Game.{h,cpp}`
  - Demo content: static platforms, moving platform, player cat entity, input-driven velocity.
  - Collision checks and resolution via `Physics`.
- **Entities and state**: `entity_manager.*`, `entity_pool.*`, `entity.*`, `entity_id.h`, `structs.h`.
- **Physics**: `physics.{h,cpp}`
  - Gravity, SAT collisions (polygon, circle, ellipse approximation), resolution, positional correction.
- **Timing**: `Timeline.{h,cpp}` for scaled, pausable dt.
- **Window**: `window_manager.{h,cpp}`; scaling modes; renderer access.
- **Input**: `input.{h,cpp}`; abstract keys mapped to SDL scancodes.
- **Config**: `Config.{h,cpp}`; window size, caps, gravity, background color.

### Ports and Sockets
- Default ports: REQ/REP `5555`, PUB/SUB `5556`.
- Fallback: REQ/REP `5557`, PUB/SUB `5558` if bind/connect fails.
- Server binds: `tcp://*:<port>` (REP, PUB).
- Client connects: `tcp://localhost:<port>` (REQ, SUB), subscribes topic `STATE`.

### Message Contracts
- `REGISTER` (client→server, REQ): server creates an entity and returns numeric clientId.
- `MOVE <clientId> <x> <y> <vx> <vy> <timestamp>` (client→server, REQ): server updates that client's entity.
- `CREATE_ENTITY <x> <y> <sx> <sy> <textureID> <frames>` (client→server, REQ): server spawns entity and replies `OK`.
- `DESTROY_ENTITY <index> <generation>` (client→server, REQ): server removes entity and replies `OK`.
- `STATE <timestamp> <count> (id.index id.generation px py vx vy active clientId)*` (server→clients, PUB): full snapshot.

### Client Lifecycle (NetworkedGame)
1. Startup: connect REQ/SUB; if first port pair fails, try fallback.
2. `REGISTER`: receive `clientId`; start client thread (`clientLoop`).
3. Game init: load textures; create local content via `TheGame::init`.
4. Per-frame update:
   - Read input with `inputHandler` and set local velocities.
   - If `SPAWN`, request `CREATE_ENTITY` (uses sprite texture).
   - Queue latest movement to `movementQueue_` (debounced to latest only).
   - Apply server `STATE` snapshots to local entities (own entity keeps local velocity assignment).
5. Render via `Engine`: clear, render entities, debug, present.

### Server Lifecycle (GameServer)
1. Initialize sockets; if bind fails use fallback ports.
2. Initialize `EntityManager`; create static platforms and a moving platform.
3. Start server thread (`serverLoop`).
4. Loop:
   - Handle REQ messages non-blocking:
     - `REGISTER`: create entity for client, map clientId→EntityID, reply clientId.
     - `MOVE`: update authoritative position/velocity for that client's entity, reply `OK`.
     - `CREATE_ENTITY`/`DESTROY_ENTITY`: mutate world, reply `OK`.
   - Step world: move platform, apply gravity to physics-enabled entities, detect and resolve collisions, integrate.
   - Broadcast `STATE` roughly every ~16 ms (about 60 Hz).

### State Ownership and Sync
- Server is source of truth for entity transforms and activity.
- Client sends intents (last-only) to reduce load; server acknowledges opportunistically.
- Client applies `STATE` snapshots:
  - For own entity: maintains velocity assignment; position/velocity can be reconciled using server data when received.
  - For other entities: directly set position/velocity from snapshot.
- IDs: `EntityID { index:24, generation:8 }` prevents use-after-free on recycled slots.

### Entity Management
- Pool-backed storage (`EntityPool`): O(1) create/destroy, recycled indices, generation bumping.
- Deferred destruction via `DestructionQueue` processed at end of frame.
- Textures managed by `EntityManager`; per-entity `hitbox` and animation frame slicing.

### Physics and Collisions
- Gravity controlled by `Physics::gravityWeight` (tuned via `Config` → `Physics::setGravity`).
- SAT-based collision detection among polygons/circles; ellipses approximated to polygon.
- Resolution computes impulses and friction; positional correction separates overlaps.

### Engine Loop and Timing
- `Engine::run` owns SDL lifecycle, window, and renderer.
- `Timeline::tick` returns scaled dt; pause and 0.5×/2× scaling via input (P, Up/Down arrows).
- Fixed step `kFixedTimeStep = 1/60` for `fixedUpdate` with accumulator; variable step for render/update.
- Optional frame cap via `targetFps` and sleep.

### Input Map (inputHandler)
- Movement: `WASD` → `UP/DOWN/LEFT/RIGHT`.
- Spawn/action: `SPACE` → `SPAWN` (client also uses to spawn on server).
- Scaling toggle: `Q` → proportional scaling; `E` → constant scaling (client demo uses `Q`).
- Timeline: `P` pause toggle, `Up/Down` adjust time scale.

### Rendering and Scaling
- `window_manager` creates SDL window/renderer; detects display size unless `Config::setWindowSize` is set.
- Scaling modes:
  - Pixel mode: `SDL_LOGICAL_PRESENTATION_DISABLED`.
  - Percentage letterbox: `SDL_LOGICAL_PRESENTATION_LETTERBOX` with window logical size.
- Draw order: clear (background color from `Config`), `renderEntities`, `renderDebug`, present.

### Failure Handling
- Networking init: try fallback ports, log errors, continue where possible.
- Non-blocking REQ/REP handling to avoid stalls; client movement send/recv is best-effort.
- Entity creation failure paths log and skip without crashing.

### Build/Run
- Server: `server_main.cpp` binary; runs headless loop, broadcasts snapshots.
- Client: `client_main.cpp` binary; opens window and renders world; connects to server.


