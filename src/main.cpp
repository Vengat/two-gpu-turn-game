#include <iostream>
#include "game_state.hpp"

int main() {
    std::cout << "C++ is working!" << std::endl;
    GameState gs{};
    gs.printBoard();

    std::array<int, GameState::FLAT_SIZE> flatArray{};
    gs.toFlatArray(flatArray);

    for (int i =0; i < GameState::BOARD_SIZE; ++i) {
        for (int j = 0; j < GameState::BOARD_SIZE; ++j) {
            std::cout << flatArray[GameState::flattenIndex(i, j)] << " ";
            if (gs.board[i][j] == flatArray[GameState::flattenIndex(i, j)]) {
                std::cout << "[MATCH] ";
            }
        }
        std::cout << std::endl;
    }

    return 0;

}
