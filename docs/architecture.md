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