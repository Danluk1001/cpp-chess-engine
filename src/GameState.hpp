#ifndef GAMESTATE_HPP
#define GAMESTATE_HPP

#include "Move.hpp"
#include <vector>

class GameState {
public:
    // Board representation: rank 0 = white home rank (bottom), rank 7 = black (top)
    // m_board[rank][file]
    char board[8][8];
    
    // Whose turn it is: true = white, false = black
    bool whiteToMove;
    
    // Castling rights: [white kingside, white queenside, black kingside, black queenside]
    bool castlingRights[4];
    
    // En passant target square (rank, file) or (-1, -1) if none
    int enPassantRank;
    int enPassantFile;
    
    // Move counters
    int halfmoveClock; // for 50-move rule
    int fullmoveNumber; // increments after black's move
    
    GameState();
    
    // Initialize from a board position
    void setBoard(const char b[8][8]);
    
    // Copy constructor
    GameState(const GameState& other);
    
    // Assignment operator
    GameState& operator=(const GameState& other);
    
    // Make a move (updates board and game state)
    // Note: move.capturedPiece will be set by this function
    void makeMove(Move& move);
    
    // Undo a move (restores board and game state)
    void undoMove(const Move& move);
    
    // Check if a square is attacked by the opponent
    bool isSquareAttacked(int rank, int file, bool byWhite) const;
    
    // Check if the current side to move is in check
    bool isInCheck(bool white) const;
    
    // Get the king's position
    void getKingPosition(bool white, int& rank, int& file) const;
    
    // Check if castling is legal
    bool canCastleKingside(bool white) const;
    bool canCastleQueenside(bool white) const;
    
    // Update castling rights after a move
    void updateCastlingRights(int rank, int file);
};

#endif // GAMESTATE_HPP

