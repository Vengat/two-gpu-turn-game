# Two-GPU Turn-Based Game Architecture (Focused-Scope Chess)

## 1. Overview
This document outlines a two-GPU turn-based game architecture using a **focused-scope chess** board as the shared state and two competing GPU strategies taking turns. Because full chess rule legality and deep game-tree search add heavy complexity, this design focuses on:
- Representing board and turn state cleanly
- Evaluating candidate moves in parallel on a GPU
- Coordinating turns safely between two competitors (including lock-file handoffs for single-GPU environments)

## 2. Board & Game State Representation
- **Board Grid:** An `8 x 8` integer grid (`std::array<std::array<int, 8>, 8>` on the host, flattened to 1D row-major when passed to a GPU kernel).
- **Piece Encoding:**
  - `0`: Empty square
  - Positive integers (`1`..`6`): White / Player A pieces (e.g., `4` = White Rook)
  - Negative integers (`-1`..`-6`): Black / Player B pieces (e.g., `-4` = Black Rook)

| Piece | White / Player A Value | Black / Player B Value | Base Heuristic Weight |
| :--- | :---: | :---: | :---: |
| Empty | `0` | `0` | `0` |
| Pawn | `1` | `-1` | `10` |
| Knight | `2` | `-2` | `30` |
| Bishop | `3` | `-3` | `30` |
| Rook | `4` | `-4` | `50` |
| Queen | `5` | `-5` | `90` |
| King | `6` | `-6` | `900` |

- **Row Direction Convention:**
  - White starts on the top rows (`row = 0` and `row = 1`) and advances toward **increasing rows**.
  - Black starts on the bottom rows (`row = max_row - 1` and `row = max_row - 2`) and advances toward **decreasing rows**.
- **Turn & Game State:**
  - Combines the `8 x 8` board with turn indicators (`0` = waiting to play, `1` = in play) and move/turn tracking so both competitors see a consistent snapshot.

## 3. Two Competing GPU Strategies
Both competitors follow the same parallel move-scoring structure, but use different heuristic priorities:
- **Competitor A (White / GPU A):** Prioritizes piece captures/material advantage and advancing pieces forward.
- **Competitor B (Black / GPU B):** Prioritizes positional control/safety and protecting higher-value pieces.

## 4. Inside a Turn: Parallel Candidate Move Evaluation
1. **Input:** Current game state + candidate moves for the active competitor (`turn == 1`).
2. **Parallel Scoring (Map):** GPU threads/blocks evaluate candidate moves in parallel, computing a heuristic score for each candidate.
3. **Move Selection (Reduce):** Scores are reduced/compared to select the highest-scoring move and output the chosen move and updated board state.

## 5. Turn Handoff & Lock-File Coordination
To prevent race conditions or reading half-written state files—and to support running two GPU-backed processes/threads on a single GPU:
1. Active competitor reads the current board state and evaluates candidate moves on its GPU.
2. It writes the **updated board state** and flips the `0`/`1` turn flags, then **closes** the state file completely.
3. Only *after* the state file is closed does it remove its own lock (`turn_a.lock` / `turn_b.lock`) and create the opponent's lock file to signal that the next turn is ready.

## 6. Heuristic Scoring & Move Evaluation Details
To keep the design focused and concrete without implementing full tournament chess rules:
- **Piece Material Weights (Base Values):**
  - Pawn (`±1`): `10`
  - Knight (`±2`): `30`
  - Bishop (`±3`): `30`
  - Rook (`±4`): `50`
  - Queen (`±5`): `90`
  - King (`±6`): `900`
- **Differentiated GPU Evaluation Functions:**
  - **Competitor A (Aggressive / Material-First):** Scores candidate moves primarily by immediate material capture gain plus a forward-progress bonus (advancing toward higher row indices).
  - **Competitor B (Positional / Safety-First):** Scores candidate moves by balancing material value with center-square control (rows `3..4`, cols `3..4`) and penalizing moves that leave high-value pieces exposed.
- **Parallel Reduction Step:**
  - After each thread/block scores its assigned candidate move, a parallel reduction (or host-side max scan for small candidate counts) selects the move with the highest score and breaks ties deterministically.

## 7. Anticipated Bottlenecks, Trade-Offs & Scope Boundaries
- **Scoped-Out Rules:** Special rules such as castling, en passant, pawn promotion, threefold repetition, and deep multi-ply alpha-beta search are intentionally out of scope so the design stays focused on GPU parallelism and turn coordination.
- **Warp Divergence Risk:** Evaluating different piece types (e.g., sliding rooks/bishops vs. jumping knights) within the same warp introduces conditional branches; grouping candidate moves by piece type or using uniform candidate representations helps minimize divergence.
- **Coordination & Transfer Latency:** File I/O and lock-file polling (`turn_a.lock` / `turn_b.lock`) add orders of magnitude more latency than GPU arithmetic—an acceptable trade-off for a two-process / single-GPU demonstration harness, whereas a production multi-GPU engine would use direct device-to-device transfers (NVLink/PCIe) or shared memory IPC.