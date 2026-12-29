#ifndef TURN_HANDOFF_HPP
#define TURN_HANDOFF_HPP

#include <filesystem>
#include <fstream>
#include <string>

namespace turn_handoff {

    enum class LockType {
        Generic,
        TurnA,
        TurnB
    };

    inline bool createLock(const std::string& lock_path,
        LockType lock_type = LockType::Generic
    )
    {
        std::error_code ec;
        //namespace fs = std::filesystem;

        std::filesystem::path p(lock_path);
        if (p.has_parent_path()) 
        {
            std::filesystem::create_directories(p.parent_path(), ec);
        }

        std::ofstream lock_file(p, std::ios::out | std::ios::trunc);
        if (!lock_file.is_open())
        {
            return false;
        }

        switch (lock_type)
        {
            case LockType::TurnA:
                lock_file << "owner=a\n";
                break;
            case LockType::TurnB:
                lock_file << "owner=b\n";
                break;
            case LockType::Generic:
            default:
                break;    
        }

        lock_file.flush();

        if (lock_file.fail())
        {
            return false;
        }
        lock_file.close();

        return std::filesystem::exists(p, ec);

    }

    inline bool writeTurnWithLock(
        const std::string& state_path,
        const std::string& lock_path,
        const std::string& payload,
        LockType lock_type = LockType::Generic
    ) {

        namespace fs = std::filesystem;
        std::error_code ec;

        fs::path state_p(state_path);
        if (state_p.has_parent_path())
        {
            fs::create_directories(state_p.parent_path(), ec);
            if (ec)
            {
                return false;
            }
        }

        std::ofstream out(state_p, std::ios::trunc);
        if (!out.is_open()) {
            return false;
        }

        // out << payload;
        out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
        out.flush();
        if (out.fail()) {
            return false;
        }
        out.close();

        return createLock(lock_path, lock_type);
    }

    inline void clearLock(const std::string& lock_path) {
        std::error_code ec;
        std::filesystem::remove(lock_path, ec);
    }

}

#endif // TURN_HANDOFF_HPP