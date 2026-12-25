#ifndef TURN_COORDINATOR_HPP
#define TURN_COORDINATOR_HPP

#include "game_state.hpp"
#include "move_eval.hpp"

#include <string>
#include <vector>

namespace turn_coordinator {

    struct TurnPaths {
        std::string in_state_path;
        std::string in_lock_path;
        std::string out_state_path;
        std::string out_lock_path;
    };

    bool runTurnCycle(
        const TurnPaths& paths,
        GameState& game_state,
        std::vector<CANDIDATE_MOVE>& candidate_moves,
        int poll_interval_ms = 100
    );
}

#endif // TURN_COORDINATOR_HPP