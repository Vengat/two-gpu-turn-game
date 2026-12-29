#include "turn_coordinator.hpp"
#include "turn_handoff.hpp"

#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

namespace fs = std::filesystem;

namespace turn_coordinator {

namespace {

std::string serializeScores(const std::vector<CANDIDATE_MOVE>& candidate_moves) {
    std::ostringstream out;
    out << "count=" << candidate_moves.size() << "\n";
    for (const auto& move : candidate_moves) {
        out << move.from_idx << "," << move.to_idx << "," << move.score << "\n";
    }
    return out.str();
}

} // namespace

bool runTurnCycle(
    const TurnPaths& paths,
    GameState& game_state,
    std::vector<CANDIDATE_MOVE>& candidate_moves,
    int poll_interval_ms
) {
    if (poll_interval_ms <= 0) {
        poll_interval_ms = 100;
    }

    // 1. Wait for external producer to finish writing input state and drop its lock
    while (!fs::exists(paths.in_lock_path)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(poll_interval_ms));
    }

    // 2. Read input state file (parsing hook for board/move updates)
    std::ifstream in_state(paths.in_state_path);
    if (!in_state.is_open()) {
        return false;
    }
    // Optional: parse board/turn/moves from in_state into game_state & candidate_moves
    // Example:
    // game_state.parseBoard(in_state);
    // candidate_moves = parseCandidateMoves(in_state);
    // in_state.close();
    

    // 3. Flatten 8x8 board into 64-element array for CPU/GPU scoring
    std::array<int, GameState::FLAT_SIZE> flatBoard{};
    game_state.toFlatArray(flatBoard);

#ifdef __CUDACC__
    evaluateMovesGPU(flatBoard, candidate_moves);
#else
    evaluateMovesCPU(flatBoard, candidate_moves);
#endif

    // 4. Release input lock, then write output payload before raising output lock
    turn_handoff::clearLock(paths.in_lock_path);
    const std::string payload = serializeScores(candidate_moves);
    return turn_handoff::writeTurnWithLock(paths.out_state_path, paths.out_lock_path, payload);
}

} // namespace turn_coordinator