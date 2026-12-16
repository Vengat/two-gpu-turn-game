# Turn & Lock-File Coordination Protocol

## 1. Purpose
This document defines the turn-sequencing and file-lock handshake used to coordinate **Competitor A (White / GPU A)** and **Competitor B (Black / GPU B)** across turns. The protocol prevents race conditions, prevents reading half-written game states, and allows two independent worker processes or threads to take turns cleanly—even when sharing a single physical GPU in a demonstration or test environment.

---

## 2. State & Lock Artifacts
Coordination relies on one shared board/state snapshot and two turn-ready lock files:

| Artifact | Owner / Writer | Purpose |
| :--- | :--- | :--- |
| `game_state.dat` (or `.txt` / `.csv`) | Active competitor (`turn == 1`) | Stores the `8 x 8` integer board, `0`/`1` turn indicators (`turn_a`, `turn_b`), and current move/turn counter. |
| `turn_a.lock` | Created by Competitor B (or initializer); removed by Competitor A | Signals that `game_state.dat` is completely written, closed, and ready for Competitor A's turn. |
| `turn_b.lock` | Created by Competitor A; removed by Competitor B | Signals that `game_state.dat` is completely written, closed, and ready for Competitor B's turn. |

### Turn Flag Convention
- `1`: **In play** (active competitor owns the state file and evaluates its next move).
- `0`: **Waiting** (inactive competitor polls for its turn-ready `.lock` file and does not modify `game_state.dat`).

---

## 3. Initialization (Before Turn 1)
1. Remove any stale `turn_a.lock` or `turn_b.lock` files left over from a previous run or interrupted session.
2. Write the initial `8 x 8` starting board to `game_state.dat` with `turn_a = 1`, `turn_b = 0`, and `move_count = 0`, then **close** `game_state.dat` completely.
3. Create an empty `turn_a.lock` file and close it immediately so Competitor A can begin Turn 1.

---

## 4. Turn-by-Turn Handoff Sequence

### Competitor A's Turn (White / GPU A)
1. **Poll for Turn Readiness:** Competitor A checks for the presence of `turn_a.lock` (sleeping briefly between checks rather than busy-spinning).
2. **Read & Compute:** Once `turn_a.lock` exists, Competitor A opens `game_state.dat`, verifies `turn_a == 1`, loads the `8 x 8` board, and runs its GPU parallel candidate-move evaluation to select its best move.
3. **Write & Close Updated State:** Competitor A applies the chosen move to the board, increments `move_count`, sets `turn_a = 0` and `turn_b = 1`, writes the updated snapshot to `game_state.dat`, and **explicitly closes** the file stream (`close()`) so all bytes are flushed to disk.
4. **Hand Off the Lock:** Only *after* `game_state.dat` is closed, Competitor A removes `turn_a.lock` and creates `turn_b.lock` (closing the lock file immediately).

### Competitor B's Turn (Black / GPU B)
1. **Poll for Turn Readiness:** Competitor B waits until `turn_b.lock` exists.
2. **Read & Compute:** Competitor B opens `game_state.dat`, verifies `turn_b == 1`, loads the updated `8 x 8` board, and runs its GPU parallel candidate-move evaluation to select its response move.
3. **Write & Close Updated State:** Competitor B applies its chosen move, increments `move_count`, sets `turn_b = 0` and `turn_a = 1`, writes the snapshot to `game_state.dat`, and **explicitly closes** the file stream.
4. **Hand Off the Lock:** Only *after* `game_state.dat` is closed, Competitor B removes `turn_b.lock` and creates `turn_a.lock`.

---

## 5. Turn Lifecycle Diagram

```text
Initializer           Competitor A (White / GPU A)         Competitor B (Black / GPU B)
    │                              │                                    │
    ├─ Write initial game_state    │                                    │
    ├─ Close game_state            │                                    │
    ├─ Create turn_a.lock ────────►│                                    │
    │                              ├─ Sees turn_a.lock                  │
    │                              ├─ Reads game_state (turn_a == 1)    │
    │                              ├─ Evaluates moves on GPU (Map/Red.) │
    │                              ├─ Writes new board (turn_a=0, b=1)  │
    │                              ├─ Closes game_state                 │
    │                              ├─ Removes turn_a.lock               │
    │                              ├─ Creates turn_b.lock ─────────────►│
    │                              │                                    ├─ Sees turn_b.lock
    │                              │                                    ├─ Reads game_state (turn_b == 1)
    │                              │                                    ├─ Evaluates moves on GPU (Map/Red.)
    │                              │                                    ├─ Writes new board (turn_b=0, a=1)
    │                              │                                    ├─ Closes game_state
    │                              │                                    ├─ Removes turn_b.lock
    │                              │◄──────────── Creates turn_a.lock ──┤