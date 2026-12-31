#include "game_state.hpp"
#include "move_eval.hpp"
#include "turn_coordinator.hpp"
#include "turn_handoff.hpp"
#include "ping_pong_harness.hpp"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

#ifdef RUN_HANDOFF_TEST
namespace {

std::string readWholeFile(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        return "";
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

int runHandoffSmokeTest() {
    const turn_coordinator::TurnPaths paths{
        "test_in_state.txt",
        "test_in.lock",
        "test_out_state.txt",
        "test_out.lock"
    };

    turn_handoff::clearLock(paths.in_lock_path);
    turn_handoff::clearLock(paths.out_lock_path);
    std::error_code ec;
    fs::remove(paths.in_state_path, ec);
    fs::remove(paths.out_state_path, ec);

    if (!turn_handoff::writeTurnWithLock(paths.in_state_path, paths.in_lock_path, "dummy_input_state\n")) {
        std::cerr << "[FAIL] Could not create dummy input state/lock files.\n";
        return 1;
    }

    GameState game_state{};
    std::vector<CANDIDATE_MOVE> candidate_moves = {
        {GameState::flattenIndex(1, 4), GameState::flattenIndex(3, 4), 0},
        {GameState::flattenIndex(1, 3), GameState::flattenIndex(4, 3), 0},
        {GameState::flattenIndex(0, 6), GameState::flattenIndex(2, 5), 0},
    };

    const bool ok = turn_coordinator::runTurnCycle(paths, game_state, candidate_moves, 10);
    const bool in_lock_removed = !fs::exists(paths.in_lock_path);
    const bool out_lock_created = fs::exists(paths.out_lock_path);

    std::cout << "runTurnCycle returned : " << (ok ? "true" : "false") << '\n';
    std::cout << "in_lock removed       : " << (in_lock_removed ? "PASS" : "FAIL") << '\n';
    std::cout << "out_lock created      : " << (out_lock_created ? "PASS" : "FAIL") << '\n';
    std::cout << "\n--- " << paths.out_state_path << " ---\n" << readWholeFile(paths.out_state_path);
    std::cout << "--- " << paths.out_lock_path << " ---\n" << readWholeFile(paths.out_lock_path) << '\n';

    return (ok && in_lock_removed && out_lock_created) ? 0 : 1;
}

} // namespace
#endif

int main() {
#ifdef RUN_HANDOFF_TEST
    return runHandoffSmokeTest();
#else
    std::cout << "C++ is working!\n";

    GameState game_state{};
    game_state.printBoard();

    std::array<int, GameState::FLAT_SIZE> flat_board{};
    game_state.toFlatArray(flat_board);

    for (int row = 0; row < GameState::BOARD_SIZE; ++row) {
        for (int col = 0; col < GameState::BOARD_SIZE; ++col) {
            const int idx = GameState::flattenIndex(row, col);
            std::cout << flat_board[idx] << " ";
            if (game_state.board[row][col] == flat_board[idx]) {
                std::cout << "[MATCH] ";
            }
        }
        std::cout << '\n';
    }

    // Sample candidate moves (e.g., e2->e4 equivalent indices in 0..63)
    std::vector<CANDIDATE_MOVE> moves = {
        {GameState::flattenIndex(1, 4), GameState::flattenIndex(3, 4), 0},
        {GameState::flattenIndex(1, 3), GameState::flattenIndex(4, 3), 0},
        {GameState::flattenIndex(0, 6), GameState::flattenIndex(2, 5), 0},
    };

    evaluateMovesCPU(flat_board, moves);

    std::cout << "\nCPU Scored Moves:\n";
    for (const auto& move : moves) {
        std::cout << "from=" << move.from_idx
                  << " to=" << move.to_idx
                  << " score=" << move.score << '\n';
    }

    // Inside main():
    int rc = ping_pong_harness::runPingPongTest(4);
    if (rc != 0) {
        return rc;
    }
    return 0;
#endif
}