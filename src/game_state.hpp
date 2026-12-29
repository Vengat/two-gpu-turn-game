#ifndef GAME_STATE_HPP
#define GAME_STATE_HPP

#include <array>
#include <istream>

struct GameState {
    static constexpr int BOARD_SIZE = 8;
    static constexpr int FLAT_SIZE = BOARD_SIZE * BOARD_SIZE;

    std::array<std::array<int, BOARD_SIZE>, BOARD_SIZE> board{};
    int turn_a = 1;
    int turn_b = 0;
    int move_count = 0;

    GameState();
    void resetBoard();
    static constexpr int flattenIndex(int row, int col) {
        return row * BOARD_SIZE + col;
    }
    void toFlatArray(std::array<int, FLAT_SIZE>& flat_board) const;
    void printBoard() const;
    void printFlatArray(const std::array<int, FLAT_SIZE>& flat_board) const;
    void parseBoard(std::istream& in);
};

#endif // GAME_STATE_HPP