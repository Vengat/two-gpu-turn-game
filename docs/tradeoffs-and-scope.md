# Trade-Offs, Bottlenecks & Scope Boundaries

## 1. Scope Boundaries (What Is In vs. Out)
- **In Scope:**
  - Representing a focused-scope chess board (`8 x 8` integer grid) and turn state (`0` = waiting, `1` = in play)
  - Parallel candidate-move evaluation (Map) and selection (Reduce) on a GPU
  - Turn coordination using `turn_a.lock` and `turn_b.lock` (including running two processes/threads on a single GPU)
- **Out of Scope:**
  - Full chess legality rules (castling, en passant, pawn promotion, check/checkmate, draw/repetition rules)
  - Deep multi-ply game-tree search (such as minimax / alpha-beta pruning)
  - Production multi-GPU cluster orchestration or low-level driver tuning

## 2. Key Design Trade-Offs
- **File + Lock Handoff vs. In-Memory / IPC Handoff:**
  - Writing state to a file and coordinating via `turn_a.lock` / `turn_b.lock` is easy to inspect, debug, and reason about across processes, but introduces disk/polling latency compared to shared memory or direct device-to-device transfers.
- **Heuristic Scoring vs. Deep Lookahead:**
  - Scoring candidate moves with lightweight heuristics (material weights, forward progress, center control, safety penalties) maps cleanly to parallel threads and keeps complexity bounded, at the expense of long-horizon tactics.
- **Simplicity vs. Rule Exhaustiveness:**
  - Scoping out edge-case chess rules keeps focus on parallel evaluation and turn sequencing rather than getting bogged down in rulebook edge cases.

## 3. Expected Bottlenecks
- **Coordination & File I/O Overhead:** Waiting on `.lock` files and reading/writing state files takes much longer than scoring a small set of candidate moves on a GPU.
- **Host-Device Data Transfers:** Copying board/move data back and forth across PCIe adds transfer overhead relative to pure compute.
- **Warp Divergence:** If threads within a 32-thread warp follow different conditional branches (such as distinct piece-evaluation paths), execution within that warp serializes until paths reconverge.
- **Memory Access & Bandwidth Efficiency:** Scattered or non-contiguous memory accesses across threads can require more memory transactions than contiguous, coalesced accesses—though for a small `8 x 8` board (`64` ints), coordination and transfer overhead will typically dominate.