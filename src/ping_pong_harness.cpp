#include "ping_pong_harness.hpp"
#include "turn_handoff.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>

namespace {

    bool waitForLock(const std::string& lock_path,
        std::chrono::milliseconds timeout = std::chrono::seconds(5)) {
        std::error_code ec;

        const auto deadline = std::chrono::steady_clock::now() + timeout;
        while (std::chrono::steady_clock::now() < deadline) {
            if (std::filesystem::exists(lock_path, ec) && !ec) {
                return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
        }
        return false;
    }

    std::string readFile(const std::string& path) {
        std::ifstream in(path);
        std::ostringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }
}

namespace ping_pong_harness {

    int runPingPongTest(int max_turns,
        const std::string& state_path,
        const std::string& lock_a,
        const std::string& lock_b
    ) {
        using turn_handoff::LockType;
        using turn_handoff::clearLock;
        using turn_handoff::writeTurnWithLock;

        clearLock(lock_a);
        clearLock(lock_b);

        // Seed initial state before raising turn_a.lock
        if (!writeTurnWithLock(state_path, lock_a, "turn=0\nboard=init\n", LockType::TurnA)) {
            std::cerr << "Failed to seed initial turn\n";
            return 1;
        }

        bool a_turn = true;
        for (int turn = 0; turn < max_turns; ++turn) {
            const std::string& my_lock = a_turn ? lock_a : lock_b;
            const std::string& next_lock = a_turn ? lock_b : lock_a;

            const LockType nextType = a_turn? LockType::TurnB : LockType::TurnA;
            const char* actor = a_turn ? "A" : "B";

            if (!waitForLock(my_lock)) {
                std::cerr << "Timed out waiting for " << my_lock << " on turn " << turn << "\n";
                clearLock(lock_a);
                clearLock(lock_b);
                return 1;
            }

            const std::string incoming = readFile(state_path);
            clearLock(my_lock);

            std::ostringstream next_payload;
            next_payload << "turn = " << (turn + 1) << "\nlast actor = " << actor << "\nprev_bytes =" << incoming.size() << "\n";

            if(!writeTurnWithLock(state_path, next_lock, next_payload.str(), nextType)) {
                std::cerr << "Failed handoff on turn " << "\n";
                clearLock(lock_a);
                clearLock(lock_b);
                return 1;
            }

            std::cout << "Turn " << turn << " handled by " << actor << " -> handed to " << next_lock << "\n";
            a_turn = !a_turn;
        }
        clearLock(lock_a);
        clearLock(lock_b);

        std::error_code ec;
        std::cout << "Stale locks remaining? a = " << std::filesystem::exists(lock_a, ec) 
        << " b = " << std::filesystem::exists(lock_b, ec) << "\n";

        return 0;
    }
}