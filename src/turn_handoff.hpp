#ifndef TURN_HANDOFF_HPP
#define TURN_HANDOFF_HPP

#include <filesystem>
#include <fstream>
#include <string>

namespace turn_handoff {
    
    inline bool writeTurnWithLock(
        const std::string& state_path,
        const std::string& lock_path,
        const std::string& payload
    ) {
        std::ofstream out(state_path, std::ios::trunc);
        if (!out.is_open()) {
            return false;
        }

        out << payload;
        out.flush();
        out.close();

        std::ofstream lock(lock_path, std::ios::trunc);
        if (!lock.is_open()) {
            return false;
        }

        lock << "locked";
        lock.flush();
        lock.close();
        return true;
    }

    inline void clearLock(const std::string& lock_path) {
        std::error_code ec;
        std::filesystem::remove(lock_path, ec);
    }
}

#endif // TURN_HANDOFF_HPP