#include "game_state.hpp"

#include <iostream>

GameState::GameState() {
    resetBoard();
}

void GameState::resetBoard() {
    // White / Player A (positive values, top rows)
    // Back rank (row 0): Rook=4, Knight=2, Bishop=3, Queen=5, King=6, Bishop=3, Knight=2, Rook=4
    board[0] = {4, 2, 3, 5, 6, 3, 2, 4};
    // Pawns (row 1): Pawn=1
    board[1] = {1, 1, 1, 1, 1, 1, 1, 1};

    board[2].fill(0);
    board[3].fill(0);
    board[4].fill(0);
    board[5].fill(0);

    // Black / Player B (negative values, bottom rows)
    // Pawns (row 6): Pawn=-1
    board[6] = {-1, -1, -1, -1, -1, -1, -1, -1};
    // Back rank (row 7): Rook=-4, Knight=-2, Bishop=-3, Queen=-5, King=-6, Bishop=-3, Knight=-2, Rook=-4
    board[7] = {-4, -2, -3, -5, -6, -3, -2, -4};

    // Initial turn state: Player A starts in play, Player B waits
    turn_a = 1;
    turn_b = 0;
    move_count = 0;
}

void GameState::toFlatArray(std::array<int, FLAT_SIZE>& flat_board) const {
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            flat_board[flattenIndex(row, col)] = board[row][col];
        }
    }
}

void GameState::printBoard() const {
    for (const auto& row : board) {
        for (const auto& cell : row) {
            std::cout << cell << ' ';
        }
        std::cout << '\n';
    }
}

void GameState::printFlatArray(const std::array<int, FLAT_SIZE>& flat_board) const {
    for (int i = 0; i < FLAT_SIZE; ++i) {
        std::cout << flat_board[i] << ' ';
        if ((i + 1) % BOARD_SIZE == 0) {
            std::cout << '\n';
        }
    }
}

void GameState::parseBoard(std::istream& in) {
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (!(in >> board[row][col])) {
                std::cerr << "Error: Failed to read board value at (" << row << ", " << col << ")\n";
                return;
            } 
        }
    }
}