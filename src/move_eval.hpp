#ifndef MOVE_EVAL_HPP
#define MOVE_EVAL_HPP

#include "game_state.hpp"
#include <array>
#include <vector>

struct CANDIDATE_MOVE {
    int from_idx = 0;
    int to_idx = 0;
    int score = 0;
};

void evaluateMovesCPU(
    const std::array<int, GameState::FLAT_SIZE>& flatBoard,
    std::vector<CANDIDATE_MOVE>& candidateMoves
);

void evaluateMovesGPU(
    const std::array<int, GameState::FLAT_SIZE>& flatBoard,
    std::vector<CANDIDATE_MOVE>& moves,
    int threads_per_block = 256
);

#endif // MOVE_EVAL_HPP