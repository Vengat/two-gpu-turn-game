#include "game_state.hpp"
#include <iostream>

GameState::GameState() : board{}, turn_a(1), turn_b(0), move_count(0) {
    resetBoard();
}

void GameState::resetBoard() {
    // Back rank (row 0): Rook=4, Knight=2, Bishop=3, Queen=5, King=6, Bishop=3, Knight=2, Rook=4
    board[0] = {4, 2, 3, 5, 6, 3, 2, 4};
    // Pawns (row 1): Pawn=1
    board[1] = {1, 1, 1, 1, 1, 1, 1, 1};

    // Black / Player B (negative values, bottom rows, advancing toward decreasing rows)
    // Pawns (row 6): Pawn=-1
    board[6] = {-1, -1, -1, -1, -1, -1, -1, -1};
    // Back rank (row 7): Rook=-4, Knight=-2, Bishop=-3, Queen=-5, King=-6, Bishop=-3, Knight=-2, Rook=-4
    board[7] = {-4, -2, -3, -5, -6, -3, -2, -4};

    // Initial turn state: Player A starts in play, Player B waits
    turn_a = 1;
    turn_b = 0;
    move_count = 0;
}

int GameState::flattenIndex(int row, int col) {
    return row * BOARD_SIZE + col;
}

void GameState::toFlatArray(std::array<int, FLAT_SIZE>& flatArray) const {
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            flatArray[flattenIndex(row, col)] = board[row][col];
        }
    }
}

void GameState::printBoard() const {
    for (const auto& row : board) {
        for (const auto& cell : row) {
            std::cout << cell << " ";
        }
        std::cout << std::endl;
    }
}

void GameState::printFlatArray(const std::array<int, FLAT_SIZE>& flatArray) const {
    for (int i = 0; i < FLAT_SIZE; ++i) {
        std::cout << flatArray[i] << " ";
        if ((i + 1) % BOARD_SIZE == 0) {
            std::cout << std::endl;
        }
    }
}
