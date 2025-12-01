#ifndef MOVE_HPP
#define MOVE_HPP

struct Move {
    int fromRank;
    int fromFile;
    int toRank;
    int toFile;
    
    // Move flags
    bool isCapture;
    bool isPromotion;
    bool isCastle;
    bool isEnPassant;
    char promotionPiece; // 'Q', 'R', 'B', 'N' for promotion
    
    // For undo: store captured piece
    char capturedPiece;
    
    Move() 
        : fromRank(-1), fromFile(-1), toRank(-1), toFile(-1),
          isCapture(false), isPromotion(false), isCastle(false), 
          isEnPassant(false), promotionPiece('Q'), capturedPiece('.') {}
    
    Move(int fr, int ff, int tr, int tf)
        : fromRank(fr), fromFile(ff), toRank(tr), toFile(tf),
          isCapture(false), isPromotion(false), isCastle(false),
          isEnPassant(false), promotionPiece('Q'), capturedPiece('.') {}
    
    bool isValid() const {
        return fromRank >= 0 && fromRank < 8 && fromFile >= 0 && fromFile < 8 &&
               toRank >= 0 && toRank < 8 && toFile >= 0 && toFile < 8;
    }
    
    bool operator==(const Move& other) const {
        return fromRank == other.fromRank && fromFile == other.fromFile &&
               toRank == other.toRank && toFile == other.toFile &&
               isPromotion == other.isPromotion && promotionPiece == other.promotionPiece;
    }
};

#endif // MOVE_HPP

