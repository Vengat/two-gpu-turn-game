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
        case 1: return 10;   // Pawn
        case 2: return 30;   // Knight
        case 3: return 30;   // Bishop
        case 4: return 50;   // Rook
        case 5: return 90;   // Queen
        case 6: return 900;  // King
        default: return 0;
    }
}

__global__ void scoreCandidateMovesKernel(
    const int* d_board,
    CANDIDATE_MOVE* d_moves,
    int num_moves
) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= num_moves) {
        return;
    }

    CANDIDATE_MOVE move = d_moves[idx];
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
        score += 2;
    }

    d_moves[idx].score = score;
}

} // namespace

void evaluateMovesGPU(
    const std::array<int, GameState::FLAT_SIZE>& flatBoard,
    std::vector<CANDIDATE_MOVE>& moves,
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
    CANDIDATE_MOVE* d_moves = nullptr;

    checkCuda(
        cudaMalloc(&d_board, GameState::FLAT_SIZE * sizeof(int)),
        "cudaMalloc d_board"
    );
    checkCuda(
        cudaMalloc(&d_moves, static_cast<size_t>(num_moves) * sizeof(CANDIDATE_MOVE)),
        "cudaMalloc d_moves"
    );

    checkCuda(
        cudaMemcpy(d_board, flatBoard.data(), GameState::FLAT_SIZE * sizeof(int), cudaMemcpyHostToDevice),
        "cudaMemcpy flatBoard H2D"
    );
    checkCuda(
        cudaMemcpy(d_moves, moves.data(), static_cast<size_t>(num_moves) * sizeof(CANDIDATE_MOVE), cudaMemcpyHostToDevice),
        "cudaMemcpy moves H2D"
    );

    scoreCandidateMovesKernel<<<blocks_per_grid, threads_per_block>>>(d_board, d_moves, num_moves);
    checkCuda(cudaGetLastError(), "scoreCandidateMovesKernel launch");
    checkCuda(cudaDeviceSynchronize(), "scoreCandidateMovesKernel sync");

    checkCuda(
        cudaMemcpy(moves.data(), d_moves, static_cast<size_t>(num_moves) * sizeof(CANDIDATE_MOVE), cudaMemcpyDeviceToHost),
        "cudaMemcpy moves D2H"
    );

    cudaFree(d_moves);
    cudaFree(d_board);
}