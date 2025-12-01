#include "ChessEngine.hpp"
#include <algorithm>
#include <cmath>

ChessEngine::ChessEngine() : m_nodesSearched(0), m_searchDepth(3) {
}

std::vector<Move> ChessEngine::generatePseudoMoves(const GameState& state) const {
    std::vector<Move> moves;
    
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            char piece = state.board[rank][file];
            if (piece == '.') continue;
            
            bool isWhite = (piece >= 'A' && piece <= 'Z');
            if (isWhite != state.whiteToMove) continue;
            
            switch (piece) {
                case 'P':
                case 'p':
                    generatePawnMoves(state, rank, file, moves);
                    break;
                case 'N':
                case 'n':
                    generateKnightMoves(state, rank, file, moves);
                    break;
                case 'B':
                case 'b':
                    generateBishopMoves(state, rank, file, moves);
                    break;
                case 'R':
                case 'r':
                    generateRookMoves(state, rank, file, moves);
                    break;
                case 'Q':
                case 'q':
                    generateQueenMoves(state, rank, file, moves);
                    break;
                case 'K':
                case 'k':
                    generateKingMoves(state, rank, file, moves);
                    break;
            }
        }
    }
    
    return moves;
}

std::vector<Move> ChessEngine::filterLegalMoves(const GameState& state, const std::vector<Move>& pseudoMoves) const {
    std::vector<Move> legalMoves;
    
    for (const Move& move : pseudoMoves) {
        // Make a copy of the state to test the move
        GameState testState = state;
        Move testMove = move;
        testState.makeMove(testMove);
        
        // Check if this move leaves our own king in check
        if (!testState.isInCheck(state.whiteToMove)) {
            legalMoves.push_back(move);
        }
    }
    
    return legalMoves;
}

std::vector<Move> ChessEngine::generateLegalMoves(const GameState& state) const {
    std::vector<Move> pseudoMoves = generatePseudoMoves(state);
    return filterLegalMoves(state, pseudoMoves);
}

bool ChessEngine::isMoveLegal(const GameState& state, const Move& move) const {
    std::vector<Move> legalMoves = generateLegalMoves(state);
    return std::find(legalMoves.begin(), legalMoves.end(), move) != legalMoves.end();
}

void ChessEngine::generatePawnMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const {
    bool isWhite = state.whiteToMove;
    int forwardDir = isWhite ? 1 : -1;
    int startRank = isWhite ? 1 : 6;
    int promotionRank = isWhite ? 7 : 0;
    
    // Forward move
    int newRank = rank + forwardDir;
    if (newRank >= 0 && newRank < 8 && state.board[newRank][file] == '.') {
        if (newRank == promotionRank) {
            // Promotion
            for (char promo : {'Q', 'R', 'B', 'N'}) {
                Move move(rank, file, newRank, file);
                move.isPromotion = true;
                move.promotionPiece = promo;
                moves.push_back(move);
            }
        } else {
            moves.push_back(Move(rank, file, newRank, file));
        }
        
        // Double push from starting rank
        if (rank == startRank) {
            int doubleRank = rank + 2 * forwardDir;
            if (doubleRank >= 0 && doubleRank < 8 && state.board[doubleRank][file] == '.') {
                moves.push_back(Move(rank, file, doubleRank, file));
            }
        }
    }
    
    // Captures
    for (int df : {-1, 1}) {
        int newFile = file + df;
        int newRank = rank + forwardDir;
        if (newFile >= 0 && newFile < 8 && newRank >= 0 && newRank < 8) {
            char target = state.board[newRank][newFile];
            if (target != '.') {
                bool isEnemy = (isWhite && target >= 'a' && target <= 'z') ||
                               (!isWhite && target >= 'A' && target <= 'Z');
                if (isEnemy) {
                    if (newRank == promotionRank) {
                        for (char promo : {'Q', 'R', 'B', 'N'}) {
                            Move move(rank, file, newRank, newFile);
                            move.isCapture = true;
                            move.isPromotion = true;
                            move.promotionPiece = promo;
                            moves.push_back(move);
                        }
                    } else {
                        Move move(rank, file, newRank, newFile);
                        move.isCapture = true;
                        moves.push_back(move);
                    }
                }
            }
        }
    }
    
    // En passant
    if (state.enPassantRank >= 0 && state.enPassantFile >= 0) {
        if (rank == (isWhite ? 4 : 3) && abs(file - state.enPassantFile) == 1) {
            int epRank = state.enPassantRank + (isWhite ? 1 : -1);
            Move move(rank, file, epRank, state.enPassantFile);
            move.isEnPassant = true;
            move.isCapture = true;
            moves.push_back(move);
        }
    }
}

void ChessEngine::generateKnightMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const {
    bool isWhite = state.whiteToMove;
    int knightDirs[8][2] = {{-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1}};
    
    for (int i = 0; i < 8; ++i) {
        int newRank = rank + knightDirs[i][0];
        int newFile = file + knightDirs[i][1];
        if (newRank >= 0 && newRank < 8 && newFile >= 0 && newFile < 8) {
            char target = state.board[newRank][newFile];
            if (target == '.' || 
                (isWhite && target >= 'a' && target <= 'z') ||
                (!isWhite && target >= 'A' && target <= 'Z')) {
                Move move(rank, file, newRank, newFile);
                if (target != '.') move.isCapture = true;
                moves.push_back(move);
            }
        }
    }
}

void ChessEngine::generateBishopMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const {
    bool isWhite = state.whiteToMove;
    int diagDirs[4][2] = {{-1,-1}, {-1,1}, {1,-1}, {1,1}};
    
    for (int i = 0; i < 4; ++i) {
        for (int dist = 1; dist < 8; ++dist) {
            int newRank = rank + diagDirs[i][0] * dist;
            int newFile = file + diagDirs[i][1] * dist;
            if (newRank < 0 || newRank >= 8 || newFile < 0 || newFile >= 8) break;
            
            char target = state.board[newRank][newFile];
            if (target == '.') {
                moves.push_back(Move(rank, file, newRank, newFile));
            } else {
                bool isEnemy = (isWhite && target >= 'a' && target <= 'z') ||
                               (!isWhite && target >= 'A' && target <= 'Z');
                if (isEnemy) {
                    Move move(rank, file, newRank, newFile);
                    move.isCapture = true;
                    moves.push_back(move);
                }
                break;
            }
        }
    }
}

void ChessEngine::generateRookMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const {
    bool isWhite = state.whiteToMove;
    int orthDirs[4][2] = {{-1,0}, {1,0}, {0,-1}, {0,1}};
    
    for (int i = 0; i < 4; ++i) {
        for (int dist = 1; dist < 8; ++dist) {
            int newRank = rank + orthDirs[i][0] * dist;
            int newFile = file + orthDirs[i][1] * dist;
            if (newRank < 0 || newRank >= 8 || newFile < 0 || newFile >= 8) break;
            
            char target = state.board[newRank][newFile];
            if (target == '.') {
                moves.push_back(Move(rank, file, newRank, newFile));
            } else {
                bool isEnemy = (isWhite && target >= 'a' && target <= 'z') ||
                               (!isWhite && target >= 'A' && target <= 'Z');
                if (isEnemy) {
                    Move move(rank, file, newRank, newFile);
                    move.isCapture = true;
                    moves.push_back(move);
                }
                break;
            }
        }
    }
}

void ChessEngine::generateQueenMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const {
    // Queen = Rook + Bishop
    generateRookMoves(state, rank, file, moves);
    generateBishopMoves(state, rank, file, moves);
}

void ChessEngine::generateKingMoves(const GameState& state, int rank, int file, std::vector<Move>& moves) const {
    bool isWhite = state.whiteToMove;
    int kingDirs[8][2] = {{-1,-1}, {-1,0}, {-1,1}, {0,-1}, {0,1}, {1,-1}, {1,0}, {1,1}};
    
    for (int i = 0; i < 8; ++i) {
        int newRank = rank + kingDirs[i][0];
        int newFile = file + kingDirs[i][1];
        if (newRank >= 0 && newRank < 8 && newFile >= 0 && newFile < 8) {
            char target = state.board[newRank][newFile];
            if (target == '.' || 
                (isWhite && target >= 'a' && target <= 'z') ||
                (!isWhite && target >= 'A' && target <= 'Z')) {
                Move move(rank, file, newRank, newFile);
                if (target != '.') move.isCapture = true;
                moves.push_back(move);
            }
        }
    }
    
    // Castling
    if (state.canCastleKingside(isWhite)) {
        Move move(rank, file, rank, 6);
        move.isCastle = true;
        moves.push_back(move);
    }
    if (state.canCastleQueenside(isWhite)) {
        Move move(rank, file, rank, 2);
        move.isCastle = true;
        moves.push_back(move);
    }
}

int ChessEngine::evaluate(const GameState& state) const {
    int score = 0;
    
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            char piece = state.board[rank][file];
            if (piece == '.') continue;
            
            int value = 0;
            switch (piece) {
                case 'P': value = PAWN_VALUE; break;
                case 'p': value = -PAWN_VALUE; break;
                case 'N': value = KNIGHT_VALUE; break;
                case 'n': value = -KNIGHT_VALUE; break;
                case 'B': value = BISHOP_VALUE; break;
                case 'b': value = -BISHOP_VALUE; break;
                case 'R': value = ROOK_VALUE; break;
                case 'r': value = -ROOK_VALUE; break;
                case 'Q': value = QUEEN_VALUE; break;
                case 'q': value = -QUEEN_VALUE; break;
                case 'K': value = KING_VALUE; break;
                case 'k': value = -KING_VALUE; break;
            }
            score += value;
        }
    }
    
    // Check bonus/penalty
    if (state.isInCheck(true)) score -= 50;
    if (state.isInCheck(false)) score += 50;
    
    return score;
}

int ChessEngine::minimax(GameState& state, int depth, int alpha, int beta, bool maximizing) {
    m_nodesSearched++;
    
    if (depth == 0) {
        return evaluate(state);
    }
    
    std::vector<Move> moves = generateLegalMoves(state);
    if (moves.empty()) {
        // Checkmate or stalemate
        if (state.isInCheck(state.whiteToMove)) {
            return maximizing ? -100000 : 100000; // Checkmate
        }
        return 0; // Stalemate
    }
    
    if (maximizing) {
        int maxEval = -1000000;
        for (const Move& move : moves) {
            Move testMove = move;
            state.makeMove(testMove);
            int eval = minimax(state, depth - 1, alpha, beta, false);
            state.undoMove(move);
            maxEval = std::max(maxEval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break; // Alpha-beta pruning
        }
        return maxEval;
    } else {
        int minEval = 1000000;
        for (const Move& move : moves) {
            Move testMove = move;
            state.makeMove(testMove);
            int eval = minimax(state, depth - 1, alpha, beta, true);
            state.undoMove(move);
            minEval = std::min(minEval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break; // Alpha-beta pruning
        }
        return minEval;
    }
}

ChessEngine::SearchResult ChessEngine::search(const GameState& state, int depth) {
    m_nodesSearched = 0;
    m_searchDepth = depth;
    
    std::vector<Move> moves = generateLegalMoves(state);
    if (moves.empty()) {
        SearchResult result;
        result.bestMove = Move();
        result.score = 0;
        result.nodesSearched = 0;
        return result;
    }
    
    GameState testState = state;
    Move bestMove = moves[0];
    int bestScore = state.whiteToMove ? -1000000 : 1000000;
    
    for (const Move& move : moves) {
        Move testMove = move;
        testState.makeMove(testMove);
        int score = minimax(testState, depth - 1, -1000000, 1000000, !state.whiteToMove);
        testState.undoMove(move);
        
        if (state.whiteToMove) {
            if (score > bestScore) {
                bestScore = score;
                bestMove = move;
            }
        } else {
            if (score < bestScore) {
                bestScore = score;
                bestMove = move;
            }
        }
    }
    
    SearchResult result;
    result.bestMove = bestMove;
    result.score = bestScore;
    result.nodesSearched = m_nodesSearched;
    return result;
}

