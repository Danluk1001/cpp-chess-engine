#ifndef THEME_HPP
#define THEME_HPP

#include <SFML/Graphics/Color.hpp>

struct BoardTheme {
    sf::Color lightSquare;
    sf::Color darkSquare;
};

struct PieceTheme {
    sf::Color whitePieces;
    sf::Color blackPieces;
};

struct Theme {
    BoardTheme board;
    PieceTheme pieces;
};

// Default wood theme
inline Theme defaultTheme() {
    Theme t;
    t.board.lightSquare = sf::Color(240, 217, 181);
    t.board.darkSquare  = sf::Color(181, 136, 99);
    t.pieces.whitePieces = sf::Color::White;
    t.pieces.blackPieces = sf::Color(30, 30, 30);
    return t;
}

inline Theme greenTheme() {
    Theme t;
    t.board.lightSquare = sf::Color(234, 237, 207);
    t.board.darkSquare  = sf::Color(119, 154, 88);
    t.pieces.whitePieces = sf::Color::White;
    t.pieces.blackPieces = sf::Color(30, 30, 30);
    return t;
}

inline Theme blueTheme() {
    Theme t;
    t.board.lightSquare = sf::Color(222, 227, 235);
    t.board.darkSquare  = sf::Color(97, 122, 150);
    t.pieces.whitePieces = sf::Color(255, 255, 255);
    t.pieces.blackPieces = sf::Color(20, 20, 20);
    return t;
}

inline Theme darkTheme() {
    Theme t;
    t.board.lightSquare = sf::Color(120, 120, 120);
    t.board.darkSquare  = sf::Color(60, 60, 60);
    t.pieces.whitePieces = sf::Color(200, 200, 200);
    t.pieces.blackPieces = sf::Color(10, 10, 10);
    return t;
}

#endif
