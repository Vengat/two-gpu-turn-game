#ifndef PING_PONG_HARNESS_HPP
#define PING_PONG_HARNESS_HPP

#include <string>

namespace ping_pong_harness {

    int runPingPongTest(int max_turns = 4,
    const std::string& state_path = "game_state.txt",
    const std::string& lock_a = "turn_a.lock",
    const std::string& lock_b = "turn_b.lock");
}

#endif