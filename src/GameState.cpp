#include "GameState.hpp"
#include <algorithm>
#include <cstring>
#include <cmath>

GameState::GameState()
    : whiteToMove(true), enPassantRank(-1), enPassantFile(-1),
      halfmoveClock(0), fullmoveNumber(1)
{
    // Initialize castling rights (all true at start)
    castlingRights[0] = castlingRights[1] = castlingRights[2] = castlingRights[3] = true;
    
    // Initialize board to empty
    for (int r = 0; r < 8; ++r) {
        for (int f = 0; f < 8; ++f) {
            board[r][f] = '.';
        }
    }
}

void GameState::setBoard(const char b[8][8]) {
    std::memcpy(board, b, 64);
}

GameState::GameState(const GameState& other) {
    std::memcpy(board, other.board, 64);
    whiteToMove = other.whiteToMove;
    std::memcpy(castlingRights, other.castlingRights, 4);
    enPassantRank = other.enPassantRank;
    enPassantFile = other.enPassantFile;
    halfmoveClock = other.halfmoveClock;
    fullmoveNumber = other.fullmoveNumber;
}

GameState& GameState::operator=(const GameState& other) {
    if (this != &other) {
        std::memcpy(board, other.board, 64);
        whiteToMove = other.whiteToMove;
        std::memcpy(castlingRights, other.castlingRights, 4);
        enPassantRank = other.enPassantRank;
        enPassantFile = other.enPassantFile;
        halfmoveClock = other.halfmoveClock;
        fullmoveNumber = other.fullmoveNumber;
    }
    return *this;
}

void GameState::getKingPosition(bool white, int& rank, int& file) const {
    char king = white ? 'K' : 'k';
    for (int r = 0; r < 8; ++r) {
        for (int f = 0; f < 8; ++f) {
            if (board[r][f] == king) {
                rank = r;
                file = f;
                return;
            }
        }
    }
    // King not found (shouldn't happen in valid position)
    rank = file = -1;
}

bool GameState::isSquareAttacked(int rank, int file, bool byWhite) const {
    // Check pawn attacks
    int pawnDir = byWhite ? -1 : 1;
    for (int df : {-1, 1}) {
        int r = rank + pawnDir;
        int f = file + df;
        if (r >= 0 && r < 8 && f >= 0 && f < 8) {
            char piece = board[r][f];
            char pawn = byWhite ? 'P' : 'p';
            if (piece == pawn) return true;
        }
    }
    
    // Check knight attacks
    int knightDirs[8][2] = {{-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1}};
    char knight = byWhite ? 'N' : 'n';
    for (int i = 0; i < 8; ++i) {
        int r = rank + knightDirs[i][0];
        int f = file + knightDirs[i][1];
        if (r >= 0 && r < 8 && f >= 0 && f < 8 && board[r][f] == knight) {
            return true;
        }
    }
    
    // Check king attacks (one square in all directions)
    int kingDirs[8][2] = {{-1,-1}, {-1,0}, {-1,1}, {0,-1}, {0,1}, {1,-1}, {1,0}, {1,1}};
    char king = byWhite ? 'K' : 'k';
    for (int i = 0; i < 8; ++i) {
        int r = rank + kingDirs[i][0];
        int f = file + kingDirs[i][1];
        if (r >= 0 && r < 8 && f >= 0 && f < 8 && board[r][f] == king) {
            return true;
        }
    }
    
    // Check sliding pieces (bishop, rook, queen)
    // Diagonals (bishop/queen)
    int diagDirs[4][2] = {{-1,-1}, {-1,1}, {1,-1}, {1,1}};
    char bishop = byWhite ? 'B' : 'b';
    char queen = byWhite ? 'Q' : 'q';
    for (int i = 0; i < 4; ++i) {
        for (int dist = 1; dist < 8; ++dist) {
            int r = rank + diagDirs[i][0] * dist;
            int f = file + diagDirs[i][1] * dist;
            if (r < 0 || r >= 8 || f < 0 || f >= 8) break;
            char piece = board[r][f];
            if (piece != '.') {
                if (piece == bishop || piece == queen) return true;
                break;
            }
        }
    }
    
    // Orthogonals (rook/queen)
    int orthDirs[4][2] = {{-1,0}, {1,0}, {0,-1}, {0,1}};
    char rook = byWhite ? 'R' : 'r';
    for (int i = 0; i < 4; ++i) {
        for (int dist = 1; dist < 8; ++dist) {
            int r = rank + orthDirs[i][0] * dist;
            int f = file + orthDirs[i][1] * dist;
            if (r < 0 || r >= 8 || f < 0 || f >= 8) break;
            char piece = board[r][f];
            if (piece != '.') {
                if (piece == rook || piece == queen) return true;
                break;
            }
        }
    }
    
    return false;
}

bool GameState::isInCheck(bool white) const {
    int kingRank, kingFile;
    getKingPosition(white, kingRank, kingFile);
    if (kingRank < 0) return false; // King not found
    return isSquareAttacked(kingRank, kingFile, !white);
}

bool GameState::canCastleKingside(bool white) const {
    int idx = white ? 0 : 2;
    if (!castlingRights[idx]) return false;
    
    int rank = white ? 0 : 7;
    
    // Check that squares are empty and not attacked
    if (board[rank][5] != '.' || board[rank][6] != '.') return false;
    if (isSquareAttacked(rank, 4, !white) || isSquareAttacked(rank, 5, !white) || 
        isSquareAttacked(rank, 6, !white)) return false;
    
    return true;
}

bool GameState::canCastleQueenside(bool white) const {
    int idx = white ? 1 : 3;
    if (!castlingRights[idx]) return false;
    
    int rank = white ? 0 : 7;
    
    // Check that squares are empty and not attacked
    if (board[rank][1] != '.' || board[rank][2] != '.' || board[rank][3] != '.') return false;
    if (isSquareAttacked(rank, 4, !white) || isSquareAttacked(rank, 3, !white) || 
        isSquareAttacked(rank, 2, !white)) return false;
    
    return true;
}

void GameState::updateCastlingRights(int rank, int file) {
    // If king moves, lose all castling rights
    if (board[rank][file] == 'K') {
        castlingRights[0] = castlingRights[1] = false;
    } else if (board[rank][file] == 'k') {
        castlingRights[2] = castlingRights[3] = false;
    }
    
    // If rook moves, lose that side's castling right
    if (rank == 0) {
        if (file == 0) castlingRights[1] = false; // white queenside
        if (file == 7) castlingRights[0] = false; // white kingside
    } else if (rank == 7) {
        if (file == 0) castlingRights[3] = false; // black queenside
        if (file == 7) castlingRights[2] = false; // black kingside
    }
}

void GameState::makeMove(Move& move) {
    // Handle en passant capture first (before storing regular captured piece)
    if (move.isEnPassant) {
        // The captured pawn is on the same rank as the moving pawn, but on the target file
        int capturedRank = move.fromRank;
        move.capturedPiece = board[capturedRank][move.toFile];
        board[capturedRank][move.toFile] = '.';
    } else {
        // Store captured piece (for regular captures)
        move.capturedPiece = board[move.toRank][move.toFile];
    }
    
    // Handle castling
    if (move.isCastle) {
        int rank = move.fromRank;
        if (move.toFile == 6) { // Kingside
            board[rank][5] = board[rank][7];
            board[rank][7] = '.';
        } else if (move.toFile == 2) { // Queenside
            board[rank][3] = board[rank][0];
            board[rank][0] = '.';
        }
    }
    
    // Move the piece
    char piece = board[move.fromRank][move.fromFile];
    board[move.fromRank][move.fromFile] = '.';
    
    // Handle promotion
    if (move.isPromotion) {
        board[move.toRank][move.toFile] = move.promotionPiece;
    } else {
        board[move.toRank][move.toFile] = piece;
    }
    
    // Update castling rights
    updateCastlingRights(move.fromRank, move.fromFile);
    if (move.capturedPiece != '.' && (move.toFile == 0 || move.toFile == 7)) {
        updateCastlingRights(move.toRank, move.toFile);
    }
    
    // Update en passant square
    enPassantRank = -1;
    enPassantFile = -1;
    if ((piece == 'P' || piece == 'p') && abs(move.toRank - move.fromRank) == 2) {
        enPassantRank = (move.fromRank + move.toRank) / 2;
        enPassantFile = move.fromFile;
    }
    
    // Update move counters
    if (move.isCapture || piece == 'P' || piece == 'p') {
        halfmoveClock = 0;
    } else {
        halfmoveClock++;
    }
    
    if (!whiteToMove) {
        fullmoveNumber++;
    }
    
    // Switch turn
    whiteToMove = !whiteToMove;
}

void GameState::undoMove(const Move& move) {
    // Switch turn back
    whiteToMove = !whiteToMove;
    
    if (whiteToMove) {
        fullmoveNumber--;
    }
    
    // Restore the piece
    char piece = board[move.toRank][move.toFile];
    if (move.isPromotion) {
        piece = whiteToMove ? 'P' : 'p';
    }
    board[move.fromRank][move.fromFile] = piece;
    board[move.toRank][move.toFile] = move.capturedPiece;
    
    // Undo castling
    if (move.isCastle) {
        int rank = move.fromRank;
        if (move.toFile == 6) { // Kingside
            board[rank][7] = board[rank][5];
            board[rank][5] = '.';
        } else if (move.toFile == 2) { // Queenside
            board[rank][0] = board[rank][3];
            board[rank][3] = '.';
        }
    }
    
    // Undo en passant
    if (move.isEnPassant) {
        int capturedRank = move.fromRank;
        board[capturedRank][move.toFile] = move.capturedPiece;
    }
    
    // Note: Castling rights and en passant are restored from move history
    // (we'll store them in the move history)
}

