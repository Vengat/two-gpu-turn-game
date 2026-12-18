#include "move_eval.hpp"

#include <cuda_runtime.h>
#include <cstdio>
#include <cstdlib>

namespace {

void checkCuda(cudaError_t err, const char* context) {
    if (err != cudaSuccess) {
        std::fprintf(stderr, "CUDA error (%s): %s\n", context, cudaGetErrorString(err));
        std::exit(EXIT_FAILURE);
    }
}

__device__ int pieceValue(int piece) {
    int code = piece < 0 ? -piece : piece;
    switch (code) {
        case 1: return 100;  // Pawn
        case 2: return 320;  // Knight
        case 3: return 330;  // Bishop
        case 4: return 500;  // Rook
        case 5: return 900;  // Queen
        case 6: return 20000; // King
        default: return 0;
    }
}

__global__ void scoreCandidateMovesKernel(
    const int* d_board,
    CandidateMove* d_moves,
    int num_moves
) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= num_moves) {
        return;
    }

    CandidateMove move = d_moves[idx];
    if (move.from_idx < 0 || move.from_idx >= GameState::FLAT_SIZE ||
        move.to_idx < 0 || move.to_idx >= GameState::FLAT_SIZE) {
        d_moves[idx].score = -1000000;
        return;
    }

    int mover = d_board[move.from_idx];
    int target = d_board[move.to_idx];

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
        score += 15;
    }

    d_moves[idx].score = score;
}

} // namespace

void evaluateMovesGpu(
    const std::array<int, GameState::FLAT_SIZE>& flat_board,
    std::vector<CandidateMove>& moves,
    int threads_per_block
) {
    if (moves.empty()) {
        return;
    }

    if (threads_per_block <= 0) {
        threads_per_block = 256;
    }

    const int num_moves = static_cast<int>(moves.size());
    const int blocks_per_grid = (num_moves + threads_per_block - 1) / threads_per_block;

    int* d_board = nullptr;
    CandidateMove* d_moves = nullptr;

    checkCuda(
        cudaMalloc(&d_board, GameState::FLAT_SIZE * sizeof(int)),
        "cudaMalloc d_board"
    );
    checkCuda(
        cudaMalloc(&d_moves, static_cast<size_t>(num_moves) * sizeof(CandidateMove)),
        "cudaMalloc d_moves"
    );

    checkCuda(
        cudaMemcpy(d_board, flat_board.data(), GameState::FLAT_SIZE * sizeof(int), cudaMemcpyHostToDevice),
        "cudaMemcpy flat_board H2D"
    );
    checkCuda(
        cudaMemcpy(d_moves, moves.data(), static_cast<size_t>(num_moves) * sizeof(CandidateMove), cudaMemcpyHostToDevice),
        "cudaMemcpy moves H2D"
    );

    scoreCandidateMovesKernel<<<blocks_per_grid, threads_per_block>>>(d_board, d_moves, num_moves);
    checkCuda(cudaGetLastError(), "scoreCandidateMovesKernel launch");
    checkCuda(cudaDeviceSynchronize(), "scoreCandidateMovesKernel sync");

    checkCuda(
        cudaMemcpy(moves.data(), d_moves, static_cast<size_t>(num_moves) * sizeof(CandidateMove), cudaMemcpyDeviceToHost),
        "cudaMemcpy moves D2H"
    );

    cudaFree(d_moves);
    cudaFree(d_board);
}