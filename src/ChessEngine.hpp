#ifndef CHESSENGINE_HPP
#define CHESSENGINE_HPP

#include "GameState.hpp"
#include "Move.hpp"
#include <vector>

class ChessEngine {
public:
    ChessEngine();
    
    // Generate all legal moves for the current position
    std::vector<Move> generateLegalMoves(const GameState& state) const;
    
    // Generate pseudo-legal moves (may leave king in check)
    std::vector<Move> generatePseudoMoves(const GameState& state) const;
    
    // Filter out moves that leave own king in check
    std::vector<Move> filterLegalMoves(const GameState& state, const std::vector<Move>& pseudoMoves) const;
    
    // Check if a move is legal
    bool isMoveLegal(const GameState& state, const Move& move) const;
    
    // Engine search
    struct SearchResult {
        Move bestMove;
        int score;
        int nodesSearched;
    };
    
    SearchResult search(const GameState& state, int depth);
    
    // Evaluation function
    int evaluate(const GameState& state) const;
    
    // Minimax with alpha-beta pruning
    int minimax(GameState& state, int depth, int alpha, int beta, bool maximizing);
    
private:
    // Generate moves for specific piece types
    void generatePawnMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const;
    void generateKnightMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const;
    void generateBishopMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const;
    void generateRookMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const;
    void generateQueenMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const;
    void generateKingMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const;
    
    // Piece values for evaluation
    static constexpr int PAWN_VALUE = 100;
    static constexpr int KNIGHT_VALUE = 320;
    static constexpr int BISHOP_VALUE = 330;
    static constexpr int ROOK_VALUE = 500;
    static constexpr int QUEEN_VALUE = 900;
    static constexpr int KING_VALUE = 20000;
    
    // Search statistics
    mutable int m_nodesSearched;
    int m_searchDepth;
};

#endif // CHESSENGINE_HPP

