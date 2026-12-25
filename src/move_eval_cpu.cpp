#include "move_eval.hpp"

namespace {
    int pieceValue(int piece) {
        int code = piece < 0 ? -piece : piece;
        switch (code) {
            case 1: return 10;   // Pawn
            case 2: return 30;   // Knight
            case 3: return 30;   // Bishop
            case 4: return 50;   // Rook
            case 5: return 90;   // Queen
            case 6: return 900;  // King
            default: return 0;
        }
    }
}

void evaluateMovesCPU (
    const std::array<int, GameState::FLAT_SIZE>& flatBoard,
    std::vector<CANDIDATE_MOVE>& moves
)
{
    for (auto& move : moves) {
        if (move.from_idx < 0 || move.from_idx >= GameState::FLAT_SIZE ||
            move.to_idx < 0 || move.to_idx >= GameState::FLAT_SIZE) {
            move.score = -1000000;
            continue;
        }

        int mover = flatBoard[move.from_idx];
        int target = flatBoard[move.to_idx];

        // Basic educational heuristic: reward capturing an opponent piece
        int score = 0;
        if (mover > 0 && target < 0) {
            score += pieceValue(target) * 10 - pieceValue(mover);
        } else if (mover < 0 && target > 0) {
            score += pieceValue(target) * 10 - pieceValue(mover);
        }

        // Small center-control bonus for landing on central 64-board squares
        int row = move.to_idx / GameState::BOARD_SIZE;
        int col = move.to_idx % GameState::BOARD_SIZE;
        if ((row == 3 || row == 4) && (col == 3 || col == 4)) {
            score += 2;
        }

        move.score = score;
    }

}