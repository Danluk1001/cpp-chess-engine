#include "App.hpp"

#include <algorithm>
#include <iostream>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <filesystem>

#ifdef SFML_SYSTEM_WINDOWS
#include <windows.h>
#endif

App::App(unsigned int width, unsigned int height)
    : m_window(sf::VideoMode({width, height}), "ChessApp"),
      m_theme(defaultTheme())
{
    m_window.setFramerateLimit(60);

    // --- board sizing ---
    // --- board sizing ---
    // space vertically (below menu bar)
    const unsigned int usableHeight =
    (height > MENU_BAR_HEIGHT + 10.f)
        ? static_cast<unsigned int>(height - MENU_BAR_HEIGHT - 10.f)
        : height;

    // space horizontally (window width minus the log panel on the right)
    unsigned int usableWidth =
    (width > static_cast<unsigned int>(LOG_PANEL_WIDTH))
        ? static_cast<unsigned int>(width - LOG_PANEL_WIDTH)
        : width;

    // board is the largest square that fits in that area
    float boardSize = static_cast<float>(std::min(usableWidth, usableHeight));
    m_tileSize      = boardSize / 8.0f;
    
    // Set initial view
    sf::View view;
    view.setSize(sf::Vector2f(static_cast<float>(width), static_cast<float>(height)));
    view.setCenter(sf::Vector2f(static_cast<float>(width) / 2.f, static_cast<float>(height) / 2.f));
    m_window.setView(view);


    // --- themes ---
    m_themes.push_back(defaultTheme());
    m_themes.push_back(greenTheme());
    m_themes.push_back(blueTheme());
    m_themes.push_back(darkTheme());

    m_themeNames = { "Classic", "Green", "Blue", "Dark" };

    // --- font (put a .ttf in assets/) ---
    loadFonts();
    
    // --- sound effects ---
    loadSounds();
    
    // --- clocks ---
    m_clocksEnabled = false;
    m_whiteClock.totalSeconds = 600; // 10 minutes default
    m_whiteClock.incrementSeconds = 0;
    m_whiteClock.isRunning = false;
    m_blackClock.totalSeconds = 600;
    m_blackClock.incrementSeconds = 0;
    m_blackClock.isRunning = false;

    m_themeItemBounds.resize(m_themes.size());

    // --- chess content ---
    setupStartingPosition();
    loadPieceTextures();
    
    // --- window icon ---
    loadWindowIcon();
    
    // Initialize game mode
    m_gameMode = GameMode::HumanVsHuman;
    m_whiteIsHuman = true;
    m_blackIsHuman = true;
    m_difficulty = Difficulty::Intermediate;
    m_gameOver = false;
    m_hasLastMove = false;
    m_cpuMovePending = false;
}

void App::setupStartingPosition()
{
    // Standard chess opening position.
    // Rank 0: white major pieces (bottom)
    const char* whiteBackRank = "RNBQKBNR";
    const char* blackBackRank = "rnbqkbnr";

    char board[8][8];
    for (int file = 0; file < 8; ++file) {
        board[0][file] = whiteBackRank[file];
        board[1][file] = 'P';
        board[6][file] = 'p';
        board[7][file] = blackBackRank[file];
    }

    for (int rank = 2; rank <= 5; ++rank) {
        for (int file = 0; file < 8; ++file) {
            board[rank][file] = '.';
        }
    }
    
    m_gameState.setBoard(board);
    // Always start with white to move (standard chess rule)
    m_gameState.whiteToMove = true;
    m_moveHistory.clear();
    m_hasHint = false;
}

void App::loadPieceTextures()
{
    struct PieceImg {
        char        code;
        const char* filename;
    };

    const PieceImg images[] = {
        {'P', "pawn-w.png"},
        {'p', "pawn-b.png"},
        {'N', "knight-w.png"},
        {'n', "knight-b.png"},
        {'B', "bishop-w.png"},
        {'b', "bishop-b.png"},
        {'R', "rook-w.png"},
        {'r', "rook-b.png"},
        {'Q', "queen-w.png"},
        {'q', "queen-b.png"},
        {'K', "king-w.png"},
        {'k', "king-b.png"},
    };

    int loadedCount = 0;
    for (const auto& img : images) {
        std::string path = "assets/pieces/";
        path += img.filename;

        sf::Texture tex;
        if (!tex.loadFromFile(path)) {
            std::cerr << "WARNING: failed to load " << path << "\n";
            // Try alternative path (for development)
            std::string altPath = "../../assets/pieces/";
            altPath += img.filename;
            if (!tex.loadFromFile(altPath)) {
                std::cerr << "WARNING: also failed to load " << altPath << "\n";
                continue;
            }
            std::cout << "Loaded " << img.filename << " from alternative path\n";
        }
        
        loadedCount++;
        std::string key(1, img.code);
        m_pieceTextures.emplace(std::move(key), std::move(tex));
    }
    std::cout << "Loaded " << loadedCount << " piece textures\n";
}

void App::loadWindowIcon() {
    // Try to load icon image (supports .png, .jpg, etc.)
    // Try Icon.png first (with capital I), then lowercase variants
    std::vector<std::string> iconPaths = {
        "assets/Icon.png",
        "assets/icon.png",
        "assets/knight-icon.png",
        "assets/icon.jpg",
        "Icon.png",
        "icon.png"
    };
    
    sf::Image iconImage;
    bool loaded = false;
    std::string loadedPath;
    
    for (const auto& path : iconPaths) {
        if (iconImage.loadFromFile(path)) {
            loaded = true;
            loadedPath = path;
            std::cout << "Loaded window icon from: " << path << "\n";
            break;
        }
    }
    
    if (loaded) {
        // Get image size
        sf::Vector2u imageSize = iconImage.getSize();
        std::cout << "Icon size: " << imageSize.x << "x" << imageSize.y << "\n";
        
        // Note: setIcon is not available in this version of SFML
        // The icon image has been loaded and verified, but cannot be set as the window icon
        // due to API limitations in this SFML version.
        // 
        // To set the window icon, you would need to:
        // 1. Use a platform-specific approach (Win32 API, X11, etc.)
        // 2. Convert the PNG to an .ico file and embed it as a resource
        // 3. Use a different SFML version that supports setIcon
        //
        // For now, the icon is loaded and ready, but the window will use the default icon.
        std::cout << "Note: Icon loaded successfully, but setIcon is not available in this SFML version.\n";
        std::cout << "      The window will use the default application icon.\n";
    } else {
        std::cout << "Warning: Could not load window icon. Place Icon.png in assets/ folder.\n";
    }
}

void App::loadFonts() {
    // Try to find available fonts in assets/fonts/
    m_availableFonts.clear();
    
    // Common font files to try
    std::vector<std::string> fontFiles = {
        "Roboto.ttf",
        "Roboto-Regular.ttf",
        "OpenSans-Regular.ttf",
        "Arial.ttf",
        "DejaVuSans.ttf"
    };
    
    for (const auto& fontFile : fontFiles) {
        std::string path = "assets/fonts/" + fontFile;
        if (std::ifstream(path).good()) {
            m_availableFonts.push_back(fontFile);
        }
    }
    
    // Load default font
    if (m_availableFonts.empty()) {
        if (m_font.openFromFile("assets/fonts/Roboto.ttf")) {
            m_fontLoaded = true;
            m_availableFonts.push_back("Roboto.ttf");
        } else {
            m_fontLoaded = false;
        }
    } else {
        if (m_font.openFromFile("assets/fonts/" + m_availableFonts[0])) {
            m_fontLoaded = true;
            m_fontIndex = 0;
        } else {
            m_fontLoaded = false;
        }
    }
}

void App::updateTileSize() {
    const auto windowSize = m_window.getSize();
    float width = static_cast<float>(windowSize.x);
    float height = static_cast<float>(windowSize.y);
    
    // Calculate usable space (below menu bar, excluding log panel)
    float usableHeight = (height > MENU_BAR_HEIGHT + 10.f) 
        ? (height - MENU_BAR_HEIGHT - 10.f) 
        : height;
    
    float usableWidth = (width > LOG_PANEL_WIDTH) 
        ? (width - LOG_PANEL_WIDTH) 
        : width;
    
    // Board is the largest square that fits
    float boardSize = std::min(usableWidth, usableHeight);
    m_tileSize = boardSize / 8.0f;
}

void App::loadSounds() {
    // Try to load sound files (create simple sounds programmatically if files don't exist)
    // For now, we'll just set up the sound system
    // In a real implementation, you'd load .wav files here
    m_soundsLoaded = false;
    
    // Note: SFML requires actual sound files. For now, we'll skip sound loading
    // but leave the infrastructure in place. You can add .wav files later.
    // Initialize sound objects with buffers
    m_moveSound = std::make_unique<sf::Sound>(m_moveSoundBuffer);
    m_captureSound = std::make_unique<sf::Sound>(m_captureSoundBuffer);
}

void App::run() {
    while (m_window.isOpen()) {
        processEvents();
        update();
        render();
    }
}

void App::processEvents() {
    while (const auto event = m_window.pollEvent()) {

        if (event->is<sf::Event::Closed>()) {
            m_window.close();
            continue;
        }

        // Handle window resize
        if (const auto* resized = event->getIf<sf::Event::Resized>()) {
            // Update the view to match the new window size
            sf::View view;
            view.setSize(sf::Vector2f(static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)));
            view.setCenter(sf::Vector2f(static_cast<float>(resized->size.x) / 2.f, static_cast<float>(resized->size.y) / 2.f));
            m_window.setView(view);
            
            // Recalculate tile size based on new window dimensions
            updateTileSize();
            continue;
        }

        if (const auto* mouseDown = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (mouseDown->button == sf::Mouse::Button::Left) {
                sf::Vector2f mousePos(
                    static_cast<float>(mouseDown->position.x),
                    static_cast<float>(mouseDown->position.y)
                );
                handleMouseClick(mousePos);
            }
        }
    }
}

void App::handleMouseClick(const sf::Vector2f& mousePos)
{
    // --- 1) Menu bar area (File / Edit / View / Engine / Settings) ---
    if (mousePos.y >= 0.f && mousePos.y <= MENU_BAR_HEIGHT) {

        if (m_fileBounds.contains(mousePos)) {
            // Toggle File dropdown
            m_fileMenuOpen = !m_fileMenuOpen;
            m_editMenuOpen = false;
            return;
        }
        if (m_editBounds.contains(mousePos)) {
            // Toggle Edit dropdown
            m_editMenuOpen = !m_editMenuOpen;
            m_fileMenuOpen = false;
            return;
        }

        // Click elsewhere on bar closes dropdowns, but no board interaction
        m_fileMenuOpen = false;
        m_editMenuOpen = false;
        m_newGameSubmenuOpen = false;
        m_difficultySubmenuOpen = false;
        return;
    }
    
    // Check color popup
    if (m_showColorPopup) {
        if (m_colorPopupWhiteBounds.contains(mousePos)) {
            startNewGame(m_pendingGameMode, true);
            m_showColorPopup = false;
            return;
        } else if (m_colorPopupBlackBounds.contains(mousePos)) {
            startNewGame(m_pendingGameMode, false);
            m_showColorPopup = false;
            return;
        }
    }
    
    // Check New Game, Hint, and Undo buttons in log panel
    if (m_newGameButtonBounds.contains(mousePos)) {
        // Open File menu with New Game submenu
        m_fileMenuOpen = true;
        m_newGameSubmenuOpen = true;
        return;
    }
    if (m_hintButtonBounds.contains(mousePos)) {
        requestHint();
        return;
    }
    if (m_undoButtonBounds.contains(mousePos)) {
        undoMove();
        return;
    }

    // --- 2) File dropdown (if open) ---
    if (m_fileMenuOpen) {
        bool clickedFile = false;
        
        // Check difficulty submenu (for Human vs CPU)
        if (m_difficultySubmenuOpen) {
            for (std::size_t i = 0; i < m_difficultyItemBounds.size(); ++i) {
                if (m_difficultyItemBounds[i].contains(mousePos)) {
                    // Set difficulty based on selection
                    switch (i) {
                        case 0: m_difficulty = Difficulty::Beginner; break;
                        case 1: m_difficulty = Difficulty::Easy; break;
                        case 2: m_difficulty = Difficulty::Intermediate; break;
                        case 3: m_difficulty = Difficulty::Hard; break;
                        case 4: m_difficulty = Difficulty::Evil; break;
                    }
                    // Now show color popup
                    m_pendingGameMode = GameMode::HumanVsCPU;
                    m_showColorPopup = true;
                    m_difficultySubmenuOpen = false;
                    m_newGameSubmenuOpen = false;
                    clickedFile = true;
                    break;
                }
            }
        }
        // Check New Game submenu
        else if (m_newGameSubmenuOpen) {
            for (std::size_t i = 0; i < m_newGameItemBounds.size(); ++i) {
                if (m_newGameItemBounds[i].contains(mousePos)) {
                    if (i == 0) { // Human vs Human
                        startNewGame(GameMode::HumanVsHuman, true);
                        clickedFile = true;
                        m_newGameSubmenuOpen = false;
                    } else if (i == 1) { // Human vs CPU
                        // Open difficulty submenu instead of color popup directly
                        m_difficultySubmenuOpen = true;
                        clickedFile = true;
                    }
                    break;
                }
            }
        } else {
            // Check main file menu items (skip separator at index 3)
            for (std::size_t i = 0; i < m_fileItemBounds.size(); ++i) {
                if (m_fileItemBounds[i].contains(mousePos)) {
                    if (i == 0) { // New Game (opens submenu)
                        m_newGameSubmenuOpen = true;
                        clickedFile = true;
                    } else if (i == 1) { // Save
                        saveGame("chess_game.save");
                        clickedFile = true;
                    } else if (i == 2) { // Load
                        loadGame("chess_game.save");
                        clickedFile = true;
                    } else if (i == 4) { // Hint (skip separator at 3)
                        requestHint();
                        clickedFile = true;
                    } else if (i == 5) { // Undo
                        undoMove();
                        clickedFile = true;
                    }
                    break;
                }
            }
        }
        
        if (clickedFile && !m_newGameSubmenuOpen && !m_difficultySubmenuOpen) {
            m_fileMenuOpen = false;
        } else if (!clickedFile) {
            // Click outside menus - close all submenus
            m_newGameSubmenuOpen = false;
            m_difficultySubmenuOpen = false;
        }
        if (clickedFile) {
            return;
        }
    }
    
    // --- 2b) Edit dropdown (if open) ---
    if (m_editMenuOpen) {
        bool clickedEdit = false;
        
        // Check theme items
        for (std::size_t i = 0; i < m_themeItemBounds.size(); ++i) {
            if (m_themeItemBounds[i].contains(mousePos)) {
                m_themeIndex = static_cast<int>(i);
                m_theme      = m_themes[i];
                clickedEdit = true;
                break;
            }
        }
        
        // Check piece color items
        if (!clickedEdit) {
            for (std::size_t i = 0; i < m_pieceColorItemBounds.size(); ++i) {
                if (m_pieceColorItemBounds[i].contains(mousePos)) {
                    if (i == 0) { // Toggle custom colors
                        m_useCustomColors = !m_useCustomColors;
                    } else if (i == 1) { // White color picker
                        static int whiteColorIndex = 0;
                        sf::Color whiteColors[] = {
                            sf::Color(255, 255, 255),
                            sf::Color(240, 240, 240),
                            sf::Color(255, 255, 200),
                            sf::Color(200, 255, 255),
                        };
                        whiteColorIndex = (whiteColorIndex + 1) % 4;
                        m_customWhiteColor = whiteColors[whiteColorIndex];
                        m_useCustomColors = true;
                    } else if (i == 2) { // Black color picker
                        static int blackColorIndex = 0;
                        sf::Color blackColors[] = {
                            sf::Color(30, 30, 30),
                            sf::Color(0, 0, 0),
                            sf::Color(50, 50, 100),
                            sf::Color(100, 50, 50),
                        };
                        blackColorIndex = (blackColorIndex + 1) % 4;
                        m_customBlackColor = blackColors[blackColorIndex];
                        m_useCustomColors = true;
                    }
                    clickedEdit = true;
                    break;
                }
            }
        }
        
        m_editMenuOpen = false;
        if (clickedEdit) {
            return;
        }
    }

    
    

    // --- 3) Board clicks: select & move pieces ---
    const auto winSize = m_window.getSize();
    float windowWidth  = static_cast<float>(winSize.x);

    float boardPixelSize = m_tileSize * 8.0f;
    float availableWidth = windowWidth - LOG_PANEL_WIDTH;
    float leftOffset     = (availableWidth - boardPixelSize) / 2.0f;
    float topOffset      = MENU_BAR_HEIGHT + 10.0f;
    float bottomOffset   = topOffset + boardPixelSize;

    // Only react if click is on the board area
    if (mousePos.x < leftOffset ||
        mousePos.x >= leftOffset + boardPixelSize ||
        mousePos.y < topOffset ||
        mousePos.y >= bottomOffset) {
        return;
    }

    int fileIndex = static_cast<int>((mousePos.x - leftOffset) / m_tileSize);
    int rowFromTop = static_cast<int>((mousePos.y - topOffset) / m_tileSize);
    // Account for board flip
    int rankIndex = m_boardFlipped ? rowFromTop : (7 - rowFromTop);

    if (fileIndex < 0 || fileIndex > 7 || rankIndex < 0 || rankIndex > 7)
        return;

    char piece = m_gameState.board[rankIndex][fileIndex];
    bool isWhite = (piece >= 'A' && piece <= 'Z');

    // Don't allow moves if game is over or if it's not a human's turn
    if (m_gameOver) {
        return;
    }
    
    bool currentPlayerIsHuman = m_gameState.whiteToMove ? m_whiteIsHuman : m_blackIsHuman;
    if (!currentPlayerIsHuman) {
        return; // CPU's turn, ignore clicks
    }
    
    if (!m_hasSelection) {
        // First click: select a piece (must not be empty and must be your turn)
        if (piece != '.' && isWhite == m_gameState.whiteToMove) {
            m_hasSelection = true;
            m_selRank      = rankIndex;
            m_selFile      = fileIndex;
            showLegalMoves(rankIndex, fileIndex);
        }
    } else {
        // Second click: try to make the move if it's legal
        Move move(m_selRank, m_selFile, rankIndex, fileIndex);
        
        // Check if this is a legal move
        bool isLegal = false;
        for (const Move& legalMove : m_legalMoves) {
            if (legalMove.fromRank == move.fromRank && legalMove.fromFile == move.fromFile &&
                legalMove.toRank == move.toRank && legalMove.toFile == move.toFile) {
                move = legalMove; // Use the full move with flags
                isLegal = true;
                break;
            }
        }
        
        if (isLegal) {
            // Store state for undo
            MoveHistoryEntry entry;
            entry.move = move;
            std::memcpy(entry.castlingRights, m_gameState.castlingRights, 4);
            entry.enPassantRank = m_gameState.enPassantRank;
            entry.enPassantFile = m_gameState.enPassantFile;
            entry.halfmoveClock = m_gameState.halfmoveClock;
            
            // Get piece before making the move (for animation)
            char movingPiece = m_gameState.board[move.fromRank][move.fromFile];
            
            // Make the move
            m_gameState.makeMove(move);
            m_moveHistory.push_back(entry);
            m_redoStack.clear(); // Clear redo stack on new move
            
            // Play sound
            playMoveSound(move.isCapture);
            
            // Update clocks
            if (m_clocksEnabled) {
                updateClocks();
            }
            
            // Start animation after move is made
            startMoveAnimation(move, movingPiece);
            
            // Track last move for highlighting
            m_lastMove = move;
            m_hasLastMove = true;
            
            // Add to move log (before turn switches, so log who just moved)
            std::string moveNotation = moveToNotation(move);
            bool wasWhite = !m_gameState.whiteToMove; // before turn switch
            bool isHuman = wasWhite ? m_whiteIsHuman : m_blackIsHuman;
            std::string playerName;
            if (isHuman) {
                playerName = "Player (" + std::string(wasWhite ? "White" : "Black") + ")";
            } else {
                playerName = "Computer";
            }
            std::string logEntry = playerName + ": " + moveNotation;
            m_moveLog.push_back(logEntry);
            
            // Update score if capture (after turn switch, so check who just moved)
            if (move.isCapture) {
                if (wasWhite) {
                    // White just captured
                    m_whiteScore++;
                } else {
                    // Black just captured
                    m_blackScore++;
                }
            }
            
            // Clear hint
            m_hasHint = false;
            
            // Check for game over
            checkGameOver();
            
            // If it's now CPU's turn, mark CPU move as pending
            if (!m_gameOver) {
                bool currentPlayerIsHuman = m_gameState.whiteToMove ? m_whiteIsHuman : m_blackIsHuman;
                if (!currentPlayerIsHuman) {
                    m_cpuMovePending = true;
                }
            }
        }
        
        m_hasSelection = false;
        m_selRank = m_selFile = -1;
        m_legalMoves.clear();
    }
}

void App::update() {
    // Update animations
    float deltaTime = m_animationClock.restart().asSeconds();
    for (auto& anim : m_animatingPieces) {
        anim.progress += deltaTime / ANIMATION_DURATION;
        if (anim.progress >= 1.0f) {
            anim.progress = 1.0f;
        }
    }
    
    // Remove completed animations
    m_animatingPieces.erase(
        std::remove_if(m_animatingPieces.begin(), m_animatingPieces.end(),
            [](const AnimatingPiece& a) { return a.progress >= 1.0f; }),
        m_animatingPieces.end()
    );
    
    // Check if CPU should move (only if no animations running)
    if (m_cpuMovePending && !m_gameOver && !m_hasSelection && m_animatingPieces.empty()) {
        bool currentPlayerIsHuman = m_gameState.whiteToMove ? m_whiteIsHuman : m_blackIsHuman;
        if (!currentPlayerIsHuman) {
            m_cpuMovePending = false;
            makeCPUMove();
        }
    }
}

void App::render() {
    m_window.clear(sf::Color::Black);

    drawBoard();
    drawPieces();
    drawMenuBar();
    drawMoveLog();
    drawColorSelectionPopup();

    m_window.display();
}

void App::drawBoard() {
    const auto windowSize = m_window.getSize();
    float windowWidth  = static_cast<float>(windowSize.x);

    float boardPixelSize = m_tileSize * 8.0f;

    // only use the area to the left of the log panel
    float availableWidth = windowWidth - LOG_PANEL_WIDTH;
    float leftOffset     = (availableWidth - boardPixelSize) / 2.0f;
    float topOffset      = MENU_BAR_HEIGHT + 10.0f;


    sf::RectangleShape square({m_tileSize, m_tileSize});

    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            bool isLight = ((file + rank) % 2 == 0);
            square.setFillColor(isLight ? m_theme.board.lightSquare
                                        : m_theme.board.darkSquare);

            float x = leftOffset + file * m_tileSize;
            // Apply board flip: if flipped, rank 7 is at bottom instead of rank 0
            int displayRank = m_boardFlipped ? (7 - rank) : rank;
            float y = topOffset + (7 - displayRank) * m_tileSize;

            square.setPosition({x, y});
            m_window.draw(square);
        }
    }

    // Highlight last move
    if (m_hasLastMove && m_lastMove.isValid()) {
        float x1 = leftOffset + m_lastMove.fromFile * m_tileSize;
        int displayFromRank = m_boardFlipped ? (7 - m_lastMove.fromRank) : m_lastMove.fromRank;
        float y1 = topOffset + (7 - displayFromRank) * m_tileSize;
        float x2 = leftOffset + m_lastMove.toFile * m_tileSize;
        int displayToRank = m_boardFlipped ? (7 - m_lastMove.toRank) : m_lastMove.toRank;
        float y2 = topOffset + (7 - displayToRank) * m_tileSize;
        
        sf::RectangleShape highlight1({m_tileSize, m_tileSize});
        highlight1.setFillColor(sf::Color(255, 200, 0, 150)); // orange
        highlight1.setPosition({x1, y1});
        m_window.draw(highlight1);
        
        sf::RectangleShape highlight2({m_tileSize, m_tileSize});
        highlight2.setFillColor(sf::Color(255, 200, 0, 150)); // orange
        highlight2.setPosition({x2, y2});
        m_window.draw(highlight2);
    }
    
    // Highlight legal move squares
    for (const Move& move : m_legalMoves) {
        float x = leftOffset + move.toFile * m_tileSize;
        int displayRank = m_boardFlipped ? (7 - move.toRank) : move.toRank;
        float y = topOffset + (7 - displayRank) * m_tileSize;
        
        sf::RectangleShape highlight({m_tileSize, m_tileSize});
        highlight.setFillColor(sf::Color(0, 255, 0, 100)); // translucent green
        highlight.setPosition({x, y});
        m_window.draw(highlight);
    }
    
    // Highlight hint move
    if (m_hasHint && m_hintMove.isValid()) {
        float x1 = leftOffset + m_hintMove.fromFile * m_tileSize;
        int displayFromRank = m_boardFlipped ? (7 - m_hintMove.fromRank) : m_hintMove.fromRank;
        float y1 = topOffset + (7 - displayFromRank) * m_tileSize;
        float x2 = leftOffset + m_hintMove.toFile * m_tileSize;
        int displayToRank = m_boardFlipped ? (7 - m_hintMove.toRank) : m_hintMove.toRank;
        float y2 = topOffset + (7 - displayToRank) * m_tileSize;
        
        sf::RectangleShape highlight1({m_tileSize, m_tileSize});
        highlight1.setFillColor(sf::Color(0, 255, 0, 180)); // bright green
        highlight1.setPosition({x1, y1});
        m_window.draw(highlight1);
        
        sf::RectangleShape highlight2({m_tileSize, m_tileSize});
        highlight2.setFillColor(sf::Color(0, 255, 0, 180)); // bright green
        highlight2.setPosition({x2, y2});
        m_window.draw(highlight2);
    }
    
    // Highlight selected square, if any
    if (m_hasSelection) {
        float x = leftOffset + m_selFile * m_tileSize;
        int displayRank = m_boardFlipped ? (7 - m_selRank) : m_selRank;
        float y = topOffset + (7 - displayRank) * m_tileSize;

        sf::RectangleShape highlight({m_tileSize, m_tileSize});
        highlight.setFillColor(sf::Color(255, 255, 0, 120)); // translucent yellow
        highlight.setPosition({x, y});

        m_window.draw(highlight);
    }
}

void App::drawPieces()
{
    const auto windowSize = m_window.getSize();
    float windowWidth  = static_cast<float>(windowSize.x);

    float boardPixelSize = m_tileSize * 8.0f;
    float availableWidth = windowWidth - LOG_PANEL_WIDTH;
    float leftOffset     = (availableWidth - boardPixelSize) / 2.0f;
    float topOffset      = MENU_BAR_HEIGHT + 10.0f;
    
    // Track which pieces are animating
    std::set<std::pair<int, int>> animatingSquares;
    for (const auto& anim : m_animatingPieces) {
        animatingSquares.insert({anim.fromRank, anim.fromFile});
        animatingSquares.insert({anim.toRank, anim.toFile});
    }

    // Draw static pieces (not animating)
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            // Skip if this square has an animating piece
            if (animatingSquares.find({rank, file}) != animatingSquares.end()) {
                continue;
            }
            
            char piece = m_gameState.board[rank][file];
            if (piece == '.')
                continue;

            std::string key(1, piece);
            auto it = m_pieceTextures.find(key);
            if (it == m_pieceTextures.end())
                continue; // texture not loaded

            sf::Sprite sprite(it->second);

            auto texSize = it->second.getSize();
            float scaleX = m_tileSize / static_cast<float>(texSize.x);
            float scaleY = m_tileSize / static_cast<float>(texSize.y);
            sprite.setScale({scaleX, scaleY});

            float x = leftOffset + file * m_tileSize;
            int displayRank = m_boardFlipped ? (7 - rank) : rank;
            float y = topOffset + (7 - displayRank) * m_tileSize;
            sprite.setPosition({x, y});

            bool isWhite = (piece >= 'A' && piece <= 'Z');
            if (m_useCustomColors) {
                sprite.setColor(isWhite ? m_customWhiteColor : m_customBlackColor);
            } else {
                sprite.setColor(isWhite ? m_theme.pieces.whitePieces
                                        : m_theme.pieces.blackPieces);
            }

            m_window.draw(sprite);
        }
    }
    
    // Draw animating pieces
    for (const auto& anim : m_animatingPieces) {
        std::string key(1, anim.piece);
        auto it = m_pieceTextures.find(key);
        if (it == m_pieceTextures.end())
            continue;
        
        sf::Sprite sprite(it->second);
        auto texSize = it->second.getSize();
        float scaleX = m_tileSize / static_cast<float>(texSize.x);
        float scaleY = m_tileSize / static_cast<float>(texSize.y);
        sprite.setScale({scaleX, scaleY});
        
        // Calculate animated position (already in screen coordinates from startMoveAnimation)
        sf::Vector2f currentPos;
        if (anim.isKnight) {
            // L-shaped path for knight: first horizontal, then vertical (or vice versa)
            float t = anim.progress;
            float midX, midY;
            int rankDiff = anim.toRank - anim.fromRank;
            int fileDiff = anim.toFile - anim.fromFile;
            
            if (abs(rankDiff) == 2) {
                // Move 2 ranks first, then 1 file
                midX = anim.startPos.x;
                midY = anim.startPos.y + (anim.endPos.y - anim.startPos.y) * 0.5f;
            } else {
                // Move 2 files first, then 1 rank
                midX = anim.startPos.x + (anim.endPos.x - anim.startPos.x) * 0.5f;
                midY = anim.startPos.y;
            }
            
            if (t < 0.5f) {
                float t2 = t * 2.0f;
                currentPos.x = anim.startPos.x + (midX - anim.startPos.x) * t2;
                currentPos.y = anim.startPos.y + (midY - anim.startPos.y) * t2;
            } else {
                float t2 = (t - 0.5f) * 2.0f;
                currentPos.x = midX + (anim.endPos.x - midX) * t2;
                currentPos.y = midY + (anim.endPos.y - midY) * t2;
            }
        } else if (anim.isDiagonal) {
            // Straight diagonal for bishop
            currentPos.x = anim.startPos.x + (anim.endPos.x - anim.startPos.x) * anim.progress;
            currentPos.y = anim.startPos.y + (anim.endPos.y - anim.startPos.y) * anim.progress;
        } else {
            // Straight line for other pieces
            currentPos.x = anim.startPos.x + (anim.endPos.x - anim.startPos.x) * anim.progress;
            currentPos.y = anim.startPos.y + (anim.endPos.y - anim.startPos.y) * anim.progress;
        }
        
        sprite.setPosition(currentPos);
        
        bool isWhite = (anim.piece >= 'A' && anim.piece <= 'Z');
        if (m_useCustomColors) {
            sprite.setColor(isWhite ? m_customWhiteColor : m_customBlackColor);
        } else {
            sprite.setColor(isWhite ? m_theme.pieces.whitePieces
                                    : m_theme.pieces.blackPieces);
        }
        
        m_window.draw(sprite);
    }
}

void App::drawMenuBar()
{
    const auto windowSize = m_window.getSize();
    float windowWidth  = static_cast<float>(windowSize.x);

    // Bar background
    sf::RectangleShape bar({windowWidth, MENU_BAR_HEIGHT});
    bar.setFillColor(sf::Color(40, 40, 40));
    bar.setPosition({0.f, 0.f});
    m_window.draw(bar);

    if (!m_fontLoaded)
        return;

    // File / Edit labels (created each frame)
    sf::Text fileText(m_font, "File", 16);
    sf::Text editText(m_font, "Edit", 16);

    fileText.setFillColor(sf::Color::White);
    editText.setFillColor(sf::Color::White);

    fileText.setPosition({10.f, 6.f});
    auto fileBounds = fileText.getGlobalBounds();

    editText.setPosition({fileBounds.position.x + fileBounds.size.x + 30.f, 6.f});
    auto editBounds = editText.getGlobalBounds();

    m_fileBounds = fileBounds;
    m_editBounds = editBounds;

    m_window.draw(fileText);
    m_window.draw(editText);
    
    // Turn indicator (right side of menu bar, before log panel)
    std::string turnText;
    if (m_gameOver) {
        turnText = m_gameOverMessage;
    } else {
        bool currentPlayerIsHuman = m_gameState.whiteToMove ? m_whiteIsHuman : m_blackIsHuman;
        std::string player = currentPlayerIsHuman ? "Human" : "CPU";
        turnText = (m_gameState.whiteToMove ? "White" : "Black") + std::string(" to move (") + player + ")";
    }
    sf::Text turnIndicator(m_font, turnText, 14);
    turnIndicator.setFillColor(sf::Color(200, 200, 200));
    float turnX = windowWidth - LOG_PANEL_WIDTH - turnIndicator.getGlobalBounds().size.x - 10.f;
    turnIndicator.setPosition({turnX, 8.f});
    m_window.draw(turnIndicator);

    // Dropdown under File
    if (m_fileMenuOpen) {
        float itemHeight = 24.f;
        float menuWidth  = 180.f;
        
        std::vector<std::string> fileItems = {"New Game >", "Save Game", "Load Game", "---", "Hint", "Undo"};
        m_fileItemBounds.clear();
        m_fileItemBounds.resize(fileItems.size());

        float menuX = fileBounds.position.x;
        float menuY = MENU_BAR_HEIGHT;
        int numItems = static_cast<int>(fileItems.size());

        sf::RectangleShape menuBg({menuWidth, itemHeight * static_cast<float>(numItems)});
        menuBg.setPosition({menuX, menuY});
        menuBg.setFillColor(sf::Color(60, 60, 60));
        menuBg.setOutlineColor(sf::Color(100, 100, 100));
        menuBg.setOutlineThickness(1.f);
        m_window.draw(menuBg);

        for (int i = 0; i < numItems; ++i) {
            float yOffset = menuY + itemHeight * static_cast<float>(i);
            
            if (fileItems[i] == "---") {
                sf::RectangleShape separator({menuWidth - 2.f, 1.f});
                separator.setPosition({menuX + 1.f, yOffset + itemHeight / 2.f});
                separator.setFillColor(sf::Color(100, 100, 100));
                m_window.draw(separator);
                continue;
            }

            sf::RectangleShape itemBg({menuWidth, itemHeight});
            itemBg.setPosition({menuX, yOffset});
            itemBg.setFillColor(sf::Color(70, 70, 70));
            m_window.draw(itemBg);

            sf::Text itemText(m_font, fileItems[i], 14);
            itemText.setFillColor(sf::Color::White);
            itemText.setPosition({menuX + 6.f, yOffset + 4.f});
            m_window.draw(itemText);

            m_fileItemBounds[i] = itemBg.getGlobalBounds();
        }
        
        // Draw New Game submenu if open
        if (m_newGameSubmenuOpen) {
            float submenuX = menuX + menuWidth;
            float submenuY = menuY;
            std::vector<std::string> newGameItems = {"Human vs Human", "Human vs CPU >"};
            m_newGameItemBounds.clear();
            m_newGameItemBounds.resize(newGameItems.size());
            
            sf::RectangleShape submenuBg({menuWidth, itemHeight * static_cast<float>(newGameItems.size())});
            submenuBg.setPosition({submenuX, submenuY});
            submenuBg.setFillColor(sf::Color(60, 60, 60));
            submenuBg.setOutlineColor(sf::Color(100, 100, 100));
            submenuBg.setOutlineThickness(1.f);
            m_window.draw(submenuBg);
            
            for (std::size_t i = 0; i < newGameItems.size(); ++i) {
                float yOffset = submenuY + itemHeight * static_cast<float>(i);
                
                sf::RectangleShape itemBg({menuWidth, itemHeight});
                itemBg.setPosition({submenuX, yOffset});
                itemBg.setFillColor(sf::Color(70, 70, 70));
                m_window.draw(itemBg);
                
                sf::Text itemText(m_font, newGameItems[i], 14);
                itemText.setFillColor(sf::Color::White);
                itemText.setPosition({submenuX + 6.f, yOffset + 4.f});
                m_window.draw(itemText);
                
                m_newGameItemBounds[i] = itemBg.getGlobalBounds();
            }
        }
        
        // Draw difficulty submenu if open (for Human vs CPU)
        if (m_difficultySubmenuOpen) {
            float difficultySubmenuX = menuX + menuWidth * 2.f; // To the right of New Game submenu
            float difficultySubmenuY = menuY + itemHeight; // Below "Human vs CPU >" item
            std::vector<std::string> difficultyItems = {"Beginner", "Easy", "Intermediate", "Hard", "Evil"};
            m_difficultyItemBounds.clear();
            m_difficultyItemBounds.resize(difficultyItems.size());
            
            sf::RectangleShape difficultySubmenuBg({menuWidth, itemHeight * static_cast<float>(difficultyItems.size())});
            difficultySubmenuBg.setPosition({difficultySubmenuX, difficultySubmenuY});
            difficultySubmenuBg.setFillColor(sf::Color(60, 60, 60));
            difficultySubmenuBg.setOutlineColor(sf::Color(100, 100, 100));
            difficultySubmenuBg.setOutlineThickness(1.f);
            m_window.draw(difficultySubmenuBg);
            
            for (std::size_t i = 0; i < difficultyItems.size(); ++i) {
                float yOffset = difficultySubmenuY + itemHeight * static_cast<float>(i);
                
                sf::RectangleShape itemBg({menuWidth, itemHeight});
                itemBg.setPosition({difficultySubmenuX, yOffset});
                // Highlight selected difficulty
                bool isSelected = false;
                switch (i) {
                    case 0: isSelected = (m_difficulty == Difficulty::Beginner); break;
                    case 1: isSelected = (m_difficulty == Difficulty::Easy); break;
                    case 2: isSelected = (m_difficulty == Difficulty::Intermediate); break;
                    case 3: isSelected = (m_difficulty == Difficulty::Hard); break;
                    case 4: isSelected = (m_difficulty == Difficulty::Evil); break;
                }
                itemBg.setFillColor(isSelected ? sf::Color(80, 120, 80) : sf::Color(70, 70, 70));
                m_window.draw(itemBg);
                
                sf::Text itemText(m_font, difficultyItems[i], 14);
                itemText.setFillColor(sf::Color::White);
                itemText.setPosition({difficultySubmenuX + 6.f, yOffset + 4.f});
                m_window.draw(itemText);
                
                m_difficultyItemBounds[i] = itemBg.getGlobalBounds();
            }
        }
    }
    
    // Dropdown under Edit
    if (m_editMenuOpen) {
        float itemHeight = 24.f;
        float menuWidth  = 200.f;
        
        int numThemes = static_cast<int>(m_themes.size());
        int numPieceColorItems = 3; // Toggle, White, Black
        int totalItems = numThemes + 1 + numPieceColorItems; // themes + separator + piece colors

        float menuX = editBounds.position.x;
        float menuY = MENU_BAR_HEIGHT;

        sf::RectangleShape menuBg({menuWidth, itemHeight * static_cast<float>(totalItems)});
        menuBg.setPosition({menuX, menuY});
        menuBg.setFillColor(sf::Color(60, 60, 60));
        menuBg.setOutlineColor(sf::Color(100, 100, 100));
        menuBg.setOutlineThickness(1.f);
        m_window.draw(menuBg);

        m_themeItemBounds.clear();
        m_themeItemBounds.resize(m_themes.size());
        m_pieceColorItemBounds.clear();
        m_pieceColorItemBounds.resize(numPieceColorItems);

        // Draw themes
        for (std::size_t i = 0; i < m_themes.size(); ++i) {
            float yOffset = menuY + itemHeight * static_cast<float>(i);

            sf::RectangleShape itemBg({menuWidth, itemHeight});
            itemBg.setPosition({menuX, yOffset});
            itemBg.setFillColor(sf::Color(70, 70, 70));
            m_window.draw(itemBg);

            sf::Text themeText(m_font, m_themeNames[i], 14);
            themeText.setFillColor(sf::Color::White);
            themeText.setPosition({menuX + 6.f, yOffset + 4.f});
            m_window.draw(themeText);

            m_themeItemBounds[i] = itemBg.getGlobalBounds();
        }
        
        // Draw separator
        float sepY = menuY + itemHeight * static_cast<float>(numThemes);
        sf::RectangleShape separator({menuWidth - 2.f, 1.f});
        separator.setPosition({menuX + 1.f, sepY + itemHeight / 2.f});
        separator.setFillColor(sf::Color(100, 100, 100));
        m_window.draw(separator);
        
        // Draw piece color options
        std::vector<std::string> pieceColorItems = {
            m_useCustomColors ? "Custom Colors: ON" : "Custom Colors: OFF",
            "White Piece Color",
            "Black Piece Color"
        };
        
        for (int i = 0; i < numPieceColorItems; ++i) {
            float yOffset = menuY + itemHeight * static_cast<float>(numThemes + 1 + i);

            sf::RectangleShape itemBg({menuWidth, itemHeight});
            itemBg.setPosition({menuX, yOffset});
            itemBg.setFillColor(sf::Color(70, 70, 70));
            m_window.draw(itemBg);

            sf::Text itemText(m_font, pieceColorItems[i], 14);
            itemText.setFillColor(sf::Color::White);
            itemText.setPosition({menuX + 6.f, yOffset + 4.f});
            m_window.draw(itemText);

            m_pieceColorItemBounds[i] = itemBg.getGlobalBounds();
        }
    }
    
    
}

void App::showLegalMoves(int rank, int file) {
    m_legalMoves.clear();
    
    // Get all legal moves for the selected piece
    std::vector<Move> allMoves = m_engine.generateLegalMoves(m_gameState);
    
    for (const Move& move : allMoves) {
        if (move.fromRank == rank && move.fromFile == file) {
            m_legalMoves.push_back(move);
        }
    }
}

void App::requestHint() {
    m_hasHint = false;
    
    // Search for best move
    ChessEngine::SearchResult result = m_engine.search(m_gameState, 3);
    
    if (result.bestMove.isValid()) {
        m_hintMove = result.bestMove;
        m_hasHint = true;
        std::cout << "Hint: " << result.nodesSearched << " nodes searched, score: " << result.score << "\n";
    }
}

void App::undoMove() {
    if (m_moveHistory.empty()) {
        return;
    }
    
    MoveHistoryEntry entry = m_moveHistory.back();
    m_moveHistory.pop_back();
    
    // Restore castling rights and en passant
    std::memcpy(m_gameState.castlingRights, entry.castlingRights, 4);
    m_gameState.enPassantRank = entry.enPassantRank;
    m_gameState.enPassantFile = entry.enPassantFile;
    m_gameState.halfmoveClock = entry.halfmoveClock;
    
    // Undo score if it was a capture (after undo, turn switches back, so check who just moved)
    if (entry.move.isCapture) {
        // After undoMove, turn switches back, so m_gameState.whiteToMove tells us who just moved
        if (m_gameState.whiteToMove) {
            // White just moved (before undo), so white captured
            m_whiteScore = std::max(0, m_whiteScore - 1);
        } else {
            // Black just moved (before undo), so black captured
            m_blackScore = std::max(0, m_blackScore - 1);
        }
    }
    
    // Undo the move
    m_gameState.undoMove(entry.move);
    
    // Add to redo stack
    m_redoStack.push_back(entry);
    
    // Remove from move log
    if (!m_moveLog.empty()) {
        m_moveLog.pop_back();
    }
    
    // Update clocks
    if (m_clocksEnabled) {
        updateClocks();
    }
    
    // Clear selection and hint
    m_hasSelection = false;
    m_hasHint = false;
    m_legalMoves.clear();
    
    // Update game over state
    m_gameOver = false;
    m_gameOverMessage.clear();
}

void App::makeCPUMove() {
    if (m_gameOver) return;
    
    // Get difficulty depth
    int depth = getDifficultyDepth();
    
    // Search for best move
    ChessEngine::SearchResult result = m_engine.search(m_gameState, depth);
    
    if (result.bestMove.isValid()) {
        // Get piece before making the move (for animation)
        char movingPiece = m_gameState.board[result.bestMove.fromRank][result.bestMove.fromFile];
        
        // Store state for undo
        MoveHistoryEntry entry;
        entry.move = result.bestMove;
        std::memcpy(entry.castlingRights, m_gameState.castlingRights, 4);
        entry.enPassantRank = m_gameState.enPassantRank;
        entry.enPassantFile = m_gameState.enPassantFile;
        entry.halfmoveClock = m_gameState.halfmoveClock;
        
        // Make the move
        m_gameState.makeMove(result.bestMove);
        m_moveHistory.push_back(entry);
        m_redoStack.clear(); // Clear redo stack on new move
        
        // Play sound
        playMoveSound(result.bestMove.isCapture);
        
        // Update clocks
        if (m_clocksEnabled) {
            updateClocks();
        }
        
        // Start animation after move is made
        startMoveAnimation(result.bestMove, movingPiece);
        
        // Track last move for highlighting
        m_lastMove = result.bestMove;
        m_hasLastMove = true;
        
        // Add to move log
        std::string moveNotation = moveToNotation(result.bestMove);
        std::string logEntry = "Computer: " + moveNotation;
        m_moveLog.push_back(logEntry);
        
        // Update score if capture (after turn switch, check who just moved)
        if (result.bestMove.isCapture) {
            // After makeMove, turn switches, so !whiteToMove means white just moved
            bool wasWhite = !m_gameState.whiteToMove;
            if (wasWhite) {
                // White (CPU) just captured
                m_whiteScore++;
            } else {
                // Black (CPU) just captured
                m_blackScore++;
            }
        }
        
        // Check for game over
        checkGameOver();
        
        std::cout << "CPU move: depth " << depth << ", nodes: " << result.nodesSearched 
                  << ", score: " << result.score << "\n";
    }
}

void App::startMoveAnimation(const Move& move, char piece) {
    const auto windowSize = m_window.getSize();
    float windowWidth = static_cast<float>(windowSize.x);
    float boardPixelSize = m_tileSize * 8.0f;
    float availableWidth = windowWidth - LOG_PANEL_WIDTH;
    float leftOffset = (availableWidth - boardPixelSize) / 2.0f;
    float topOffset = MENU_BAR_HEIGHT + 10.0f;
    
    // Calculate start and end positions
    float startX = leftOffset + move.fromFile * m_tileSize;
    int displayFromRank = m_boardFlipped ? (7 - move.fromRank) : move.fromRank;
    float startY = topOffset + (7 - displayFromRank) * m_tileSize;
    float endX = leftOffset + move.toFile * m_tileSize;
    int displayToRank = m_boardFlipped ? (7 - move.toRank) : move.toRank;
    float endY = topOffset + (7 - displayToRank) * m_tileSize;
    
    // Check if it's a knight (L-shaped move)
    bool isKnight = (piece == 'N' || piece == 'n');
    int rankDiff = abs(move.toRank - move.fromRank);
    int fileDiff = abs(move.toFile - move.fromFile);
    bool isKnightMove = isKnight && ((rankDiff == 2 && fileDiff == 1) || (rankDiff == 1 && fileDiff == 2));
    
    // Check if it's a diagonal move (bishop/queen)
    bool isDiagonal = (rankDiff == fileDiff && rankDiff > 0);
    bool isBishopMove = (piece == 'B' || piece == 'b' || piece == 'Q' || piece == 'q') && isDiagonal;
    
    AnimatingPiece anim;
    anim.piece = piece;
    anim.startPos = sf::Vector2f(startX, startY);
    anim.endPos = sf::Vector2f(endX, endY);
    anim.progress = 0.0f;
    anim.isKnight = isKnightMove;
    anim.isDiagonal = isBishopMove;
    anim.fromRank = move.fromRank;
    anim.fromFile = move.fromFile;
    anim.toRank = move.toRank;
    anim.toFile = move.toFile;
    
    m_animatingPieces.push_back(anim);
    m_animationClock.restart();
}

void App::checkGameOver() {
    std::vector<Move> legalMoves = m_engine.generateLegalMoves(m_gameState);
    
    if (legalMoves.empty()) {
        m_gameOver = true;
        if (m_gameState.isInCheck(m_gameState.whiteToMove)) {
            // Checkmate
            m_gameOverMessage = m_gameState.whiteToMove ? "Black wins by checkmate!" : "White wins by checkmate!";
        } else {
            // Stalemate
            m_gameOverMessage = "Draw by stalemate!";
        }
    } else {
        m_gameOver = false;
        m_gameOverMessage.clear();
    }
}

bool App::isGameOver() const {
    return m_gameOver;
}

std::string App::getGameOverMessage() const {
    return m_gameOverMessage;
}

int App::getDifficultyDepth() const {
    switch (m_difficulty) {
        case Difficulty::Beginner: return 1;
        case Difficulty::Easy: return 2;
        case Difficulty::Intermediate: return 3;
        case Difficulty::Hard: return 4;
        case Difficulty::Evil: return 5;
        default: return 3;
    }
}

void App::startNewGame(GameMode mode, bool playerIsWhite) {
    setupStartingPosition();
    m_gameMode = mode;
    m_whiteIsHuman = mode == GameMode::HumanVsHuman ? true : playerIsWhite;
    m_blackIsHuman = mode == GameMode::HumanVsHuman ? true : !playerIsWhite;
    m_gameOver = false;
    m_hasLastMove = false;
    m_hasHint = false;
    m_hasSelection = false;
    m_animatingPieces.clear();
    m_moveLog.clear();
    m_moveLog.push_back("New game started");
    m_redoStack.clear();
    
    // Reset scores
    m_whiteScore = 0;
    m_blackScore = 0;
    
    // Start game timer if playing vs CPU
    if (mode == GameMode::HumanVsCPU) {
        m_gameTimer.restart();
        m_gameTimerRunning = true;
        
        // Flip board if player is playing as black (so their pieces are at the bottom)
        m_boardFlipped = !playerIsWhite;
    } else {
        m_gameTimerRunning = false;
        // Don't flip board for Human vs Human
        m_boardFlipped = false;
    }
    
    if (m_clocksEnabled) {
        resetClocks();
    }
    
    // If white is CPU, set CPU move pending so it makes the first move
    // (white always moves first in chess)
    if (mode == GameMode::HumanVsCPU && !m_whiteIsHuman) {
        m_cpuMovePending = true;
    } else {
        m_cpuMovePending = false;
    }
}

std::string App::moveToNotation(const Move& move) const {
    std::string notation;
    char files[] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'};
    char ranks[] = {'1', '2', '3', '4', '5', '6', '7', '8'};
    
    char piece = m_gameState.board[move.toRank][move.toFile];
    if (piece == '.') {
        // Get piece from source (before move)
        piece = 'P'; // Default, should be improved
    }
    
    // Simple notation: from-to (e.g., "e2-e4")
    notation += files[move.fromFile];
    notation += ranks[move.fromRank];
    notation += "-";
    notation += files[move.toFile];
    notation += ranks[move.toRank];
    
    if (move.isPromotion) {
        notation += "=";
        notation += move.promotionPiece;
    }
    if (move.isCapture) {
        notation = files[move.fromFile] + std::string("x") + files[move.toFile] + ranks[move.toRank];
    }
    if (move.isCastle) {
        notation = move.toFile == 6 ? "O-O" : "O-O-O";
    }
    
    return notation;
}

void App::drawMoveLog() {
    const auto windowSize = m_window.getSize();
    float windowWidth = static_cast<float>(windowSize.x);
    float windowHeight = static_cast<float>(windowSize.y);
    
    float logX = windowWidth - LOG_PANEL_WIDTH;
    float logY = MENU_BAR_HEIGHT;
    float logHeight = windowHeight - MENU_BAR_HEIGHT;
    
    // Draw log panel background
    sf::RectangleShape logPanel({LOG_PANEL_WIDTH, logHeight});
    logPanel.setPosition({logX, logY});
    logPanel.setFillColor(sf::Color(50, 50, 50));
    logPanel.setOutlineColor(sf::Color(100, 100, 100));
    logPanel.setOutlineThickness(2.f);
    m_window.draw(logPanel);
    
    if (!m_fontLoaded) return;
    
    // Draw New Game, Hint, and Undo buttons
    float buttonHeight = 30.f;
    float buttonY = logY + 10.f;
    float buttonSpacing = 5.f;
    float buttonWidth = (LOG_PANEL_WIDTH - 30.f - buttonSpacing * 2.f) / 3.f;
    
    // New Game button
    sf::RectangleShape newGameBtn({buttonWidth, buttonHeight});
    newGameBtn.setPosition({logX + 10.f, buttonY});
    newGameBtn.setFillColor(sf::Color(70, 120, 70));
    newGameBtn.setOutlineColor(sf::Color(100, 150, 100));
    newGameBtn.setOutlineThickness(1.f);
    m_window.draw(newGameBtn);
    m_newGameButtonBounds = newGameBtn.getGlobalBounds();
    
    sf::Text newGameText(m_font, "New Game", 14);
    newGameText.setFillColor(sf::Color::White);
    auto newGameBounds = newGameText.getGlobalBounds();
    newGameText.setPosition({logX + 10.f + (buttonWidth - newGameBounds.size.x) / 2.f, buttonY + 6.f});
    m_window.draw(newGameText);
    
    // Hint button
    sf::RectangleShape hintBtn({buttonWidth, buttonHeight});
    hintBtn.setPosition({logX + 10.f + buttonWidth + buttonSpacing, buttonY});
    hintBtn.setFillColor(sf::Color(70, 120, 120));
    hintBtn.setOutlineColor(sf::Color(100, 150, 150));
    hintBtn.setOutlineThickness(1.f);
    m_window.draw(hintBtn);
    m_hintButtonBounds = hintBtn.getGlobalBounds();
    
    sf::Text hintText(m_font, "Hint", 14);
    hintText.setFillColor(sf::Color::White);
    auto hintBounds = hintText.getGlobalBounds();
    hintText.setPosition({logX + 10.f + buttonWidth + buttonSpacing + (buttonWidth - hintBounds.size.x) / 2.f, buttonY + 6.f});
    m_window.draw(hintText);
    
    // Undo button
    sf::RectangleShape undoBtn({buttonWidth, buttonHeight});
    undoBtn.setPosition({logX + 10.f + (buttonWidth + buttonSpacing) * 2.f, buttonY});
    undoBtn.setFillColor(sf::Color(120, 70, 70));
    undoBtn.setOutlineColor(sf::Color(150, 100, 100));
    undoBtn.setOutlineThickness(1.f);
    m_window.draw(undoBtn);
    m_undoButtonBounds = undoBtn.getGlobalBounds();
    
    sf::Text undoText(m_font, "Undo", 14);
    undoText.setFillColor(sf::Color::White);
    auto undoBounds = undoText.getGlobalBounds();
    undoText.setPosition({logX + 10.f + (buttonWidth + buttonSpacing) * 2.f + (buttonWidth - undoBounds.size.x) / 2.f, buttonY + 6.f});
    m_window.draw(undoText);
    
    // Draw clocks if enabled
    float logStartY = buttonY + buttonHeight + 20.f;
    if (m_clocksEnabled) {
        // White clock (bottom)
        int whiteSeconds = m_whiteClock.totalSeconds;
        if (m_whiteClock.isRunning) {
            auto elapsed = m_whiteClock.timer.getElapsedTime();
            whiteSeconds = std::max(0, m_whiteClock.totalSeconds - static_cast<int>(elapsed.asSeconds()));
        }
        std::string whiteTime = formatTime(whiteSeconds);
        sf::Text whiteClockText(m_font, "White: " + whiteTime, 14);
        whiteClockText.setFillColor(sf::Color(255, 255, 200));
        whiteClockText.setPosition({logX + 10.f, logStartY});
        m_window.draw(whiteClockText);
        logStartY += 20.f;
        
        // Black clock (top)
        int blackSeconds = m_blackClock.totalSeconds;
        if (m_blackClock.isRunning) {
            auto elapsed = m_blackClock.timer.getElapsedTime();
            blackSeconds = std::max(0, m_blackClock.totalSeconds - static_cast<int>(elapsed.asSeconds()));
        }
        std::string blackTime = formatTime(blackSeconds);
        sf::Text blackClockText(m_font, "Black: " + blackTime, 14);
        blackClockText.setFillColor(sf::Color(200, 200, 255));
        blackClockText.setPosition({logX + 10.f, logStartY});
        m_window.draw(blackClockText);
        logStartY += 25.f;
    }
    
    // Draw game timer (if running)
    if (m_gameTimerRunning) {
        int elapsedSeconds = static_cast<int>(m_gameTimer.getElapsedTime().asSeconds());
        std::string timeStr = formatTime(elapsedSeconds);
        sf::Text timerText(m_font, "Time: " + timeStr, 14);
        timerText.setFillColor(sf::Color(200, 255, 200));
        timerText.setPosition({logX + 10.f, logStartY});
        m_window.draw(timerText);
        logStartY += 20.f;
    }
    
    // Draw score tracker
    std::string scoreStr = "Score - White: " + std::to_string(m_whiteScore) + " | Black: " + std::to_string(m_blackScore);
    sf::Text scoreText(m_font, scoreStr, 14);
    scoreText.setFillColor(sf::Color(255, 255, 200));
    scoreText.setPosition({logX + 10.f, logStartY});
    m_window.draw(scoreText);
    logStartY += 25.f;
    
    float lineHeight = 18.f;
    int maxLines = static_cast<int>((logHeight - (logStartY - logY) - 20.f) / lineHeight);
    
    // Check for check/checkmate
    if (m_gameState.isInCheck(true)) {
        sf::Text checkText(m_font, "CHECK (White)", 16);
        checkText.setFillColor(sf::Color(255, 0, 0));
        checkText.setPosition({logX + 10.f, logStartY});
        m_window.draw(checkText);
        logStartY += lineHeight + 5.f;
    }
    if (m_gameState.isInCheck(false)) {
        sf::Text checkText(m_font, "CHECK (Black)", 16);
        checkText.setFillColor(sf::Color(255, 0, 0));
        checkText.setPosition({logX + 10.f, logStartY});
        m_window.draw(checkText);
        logStartY += lineHeight + 5.f;
    }
    if (m_gameOver) {
        sf::Text checkmateText(m_font, "CHECKMATE!", 18);
        checkmateText.setFillColor(sf::Color(255, 100, 100));
        checkmateText.setPosition({logX + 10.f, logStartY});
        m_window.draw(checkmateText);
        logStartY += lineHeight + 10.f;
    }
    
    // Draw move history with "MOVE" header
    sf::Text moveHeaderText(m_font, "MOVE", 14);
    moveHeaderText.setFillColor(sf::Color::White);
    moveHeaderText.setStyle(sf::Text::Bold);
    moveHeaderText.setPosition({logX + 10.f, logStartY});
    m_window.draw(moveHeaderText);
    logStartY += lineHeight + 5.f;
    
    int startIdx = std::max(0, static_cast<int>(m_moveLog.size()) - maxLines);
    for (int i = startIdx; i < static_cast<int>(m_moveLog.size()); ++i) {
        sf::Text logText(m_font, m_moveLog[i], 12);
        logText.setFillColor(sf::Color(200, 200, 200));
        logText.setPosition({logX + 10.f, logStartY + (i - startIdx) * lineHeight});
        m_window.draw(logText);
    }
}

void App::drawColorSelectionPopup() {
    if (!m_showColorPopup) return;
    
    const auto windowSize = m_window.getSize();
    float centerX = static_cast<float>(windowSize.x) / 2.f;
    float centerY = static_cast<float>(windowSize.y) / 2.f;
    float popupWidth = 300.f;
    float popupHeight = 150.f;
    
    // Draw popup background
    sf::RectangleShape popup({popupWidth, popupHeight});
    popup.setPosition({centerX - popupWidth / 2.f, centerY - popupHeight / 2.f});
    popup.setFillColor(sf::Color(60, 60, 60));
    popup.setOutlineColor(sf::Color(150, 150, 150));
    popup.setOutlineThickness(2.f);
    m_window.draw(popup);
    
    if (!m_fontLoaded) return;
    
    // Draw title
    sf::Text title(m_font, "Choose Your Color", 18);
    title.setFillColor(sf::Color::White);
    auto titleBounds = title.getGlobalBounds();
    title.setPosition({centerX - titleBounds.size.x / 2.f, centerY - popupHeight / 2.f + 10.f});
    m_window.draw(title);
    
    // Draw White button
    float buttonWidth = 120.f;
    float buttonHeight = 40.f;
    float buttonY = centerY + 10.f;
    
    sf::RectangleShape whiteBtn({buttonWidth, buttonHeight});
    whiteBtn.setPosition({centerX - buttonWidth - 10.f, buttonY});
    whiteBtn.setFillColor(sf::Color(240, 240, 240));
    whiteBtn.setOutlineColor(sf::Color::White);
    whiteBtn.setOutlineThickness(2.f);
    m_window.draw(whiteBtn);
    m_colorPopupWhiteBounds = whiteBtn.getGlobalBounds();
    
    sf::Text whiteText(m_font, "White", 16);
    whiteText.setFillColor(sf::Color(30, 30, 30));
    auto whiteBounds = whiteText.getGlobalBounds();
    whiteText.setPosition({centerX - buttonWidth - 10.f + (buttonWidth - whiteBounds.size.x) / 2.f, 
                           buttonY + (buttonHeight - whiteBounds.size.y) / 2.f});
    m_window.draw(whiteText);
    
    // Draw Black button
    sf::RectangleShape blackBtn({buttonWidth, buttonHeight});
    blackBtn.setPosition({centerX + 10.f, buttonY});
    blackBtn.setFillColor(sf::Color(30, 30, 30));
    blackBtn.setOutlineColor(sf::Color(150, 150, 150));
    blackBtn.setOutlineThickness(2.f);
    m_window.draw(blackBtn);
    m_colorPopupBlackBounds = blackBtn.getGlobalBounds();
    
    sf::Text blackText(m_font, "Black", 16);
    blackText.setFillColor(sf::Color::White);
    auto blackBounds = blackText.getGlobalBounds();
    blackText.setPosition({centerX + 10.f + (buttonWidth - blackBounds.size.x) / 2.f, 
                          buttonY + (buttonHeight - blackBounds.size.y) / 2.f});
    m_window.draw(blackText);
}

void App::saveGame(const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to save game to " << filename << "\n";
        return;
    }
    
    // Write board
    file.write(reinterpret_cast<const char*>(m_gameState.board), 64);
    
    // Write game state
    file.write(reinterpret_cast<const char*>(&m_gameState.whiteToMove), sizeof(bool));
    file.write(reinterpret_cast<const char*>(m_gameState.castlingRights), 4 * sizeof(bool));
    file.write(reinterpret_cast<const char*>(&m_gameState.enPassantRank), sizeof(int));
    file.write(reinterpret_cast<const char*>(&m_gameState.enPassantFile), sizeof(int));
    file.write(reinterpret_cast<const char*>(&m_gameState.halfmoveClock), sizeof(int));
    file.write(reinterpret_cast<const char*>(&m_gameState.fullmoveNumber), sizeof(int));
    
    // Write move history size
    size_t historySize = m_moveHistory.size();
    file.write(reinterpret_cast<const char*>(&historySize), sizeof(size_t));
    
    // Write move history
    for (const auto& entry : m_moveHistory) {
        file.write(reinterpret_cast<const char*>(&entry.move), sizeof(Move));
        file.write(reinterpret_cast<const char*>(entry.castlingRights), 4 * sizeof(bool));
        file.write(reinterpret_cast<const char*>(&entry.enPassantRank), sizeof(int));
        file.write(reinterpret_cast<const char*>(&entry.enPassantFile), sizeof(int));
        file.write(reinterpret_cast<const char*>(&entry.halfmoveClock), sizeof(int));
    }
    
    file.close();
    std::cout << "Game saved to " << filename << "\n";
}

void App::loadGame(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to load game from " << filename << "\n";
        return;
    }
    
    // Read board
    file.read(reinterpret_cast<char*>(m_gameState.board), 64);
    
    // Read game state
    file.read(reinterpret_cast<char*>(&m_gameState.whiteToMove), sizeof(bool));
    file.read(reinterpret_cast<char*>(m_gameState.castlingRights), 4 * sizeof(bool));
    file.read(reinterpret_cast<char*>(&m_gameState.enPassantRank), sizeof(int));
    file.read(reinterpret_cast<char*>(&m_gameState.enPassantFile), sizeof(int));
    file.read(reinterpret_cast<char*>(&m_gameState.halfmoveClock), sizeof(int));
    file.read(reinterpret_cast<char*>(&m_gameState.fullmoveNumber), sizeof(int));
    
    // Read move history size
    size_t historySize;
    file.read(reinterpret_cast<char*>(&historySize), sizeof(size_t));
    
    // Read move history
    m_moveHistory.clear();
    m_moveHistory.resize(historySize);
    for (auto& entry : m_moveHistory) {
        file.read(reinterpret_cast<char*>(&entry.move), sizeof(Move));
        file.read(reinterpret_cast<char*>(entry.castlingRights), 4 * sizeof(bool));
        file.read(reinterpret_cast<char*>(&entry.enPassantRank), sizeof(int));
        file.read(reinterpret_cast<char*>(&entry.enPassantFile), sizeof(int));
        file.read(reinterpret_cast<char*>(&entry.halfmoveClock), sizeof(int));
    }
    
    // Reset UI state
    m_hasSelection = false;
    m_hasHint = false;
    m_hasLastMove = false;
    m_animatingPieces.clear();
    m_gameOver = false;
    m_gameOverMessage.clear();
    checkGameOver();
    
    file.close();
    std::cout << "Game loaded from " << filename << "\n";
}

void App::playMoveSound(bool isCapture) {
    if (!m_soundsLoaded || !m_moveSound || !m_captureSound) return;
    
    if (isCapture && m_captureSound->getStatus() != sf::SoundSource::Status::Playing) {
        m_captureSound->play();
    } else if (!isCapture && m_moveSound->getStatus() != sf::SoundSource::Status::Playing) {
        m_moveSound->play();
    }
}

void App::updateClocks() {
    if (!m_clocksEnabled) return;
    
    // Stop the clock of the player who just moved
    if (m_gameState.whiteToMove) {
        // Black just moved, stop black's clock and start white's
        if (m_blackClock.isRunning) {
            auto elapsed = m_blackClock.timer.getElapsedTime();
            m_blackClock.totalSeconds = std::max(0, m_blackClock.totalSeconds - static_cast<int>(elapsed.asSeconds()));
            m_blackClock.totalSeconds += m_blackClock.incrementSeconds; // Add increment
            m_blackClock.isRunning = false;
        }
        if (!m_gameOver) {
            m_whiteClock.isRunning = true;
            m_whiteClock.timer.restart();
        }
    } else {
        // White just moved, stop white's clock and start black's
        if (m_whiteClock.isRunning) {
            auto elapsed = m_whiteClock.timer.getElapsedTime();
            m_whiteClock.totalSeconds = std::max(0, m_whiteClock.totalSeconds - static_cast<int>(elapsed.asSeconds()));
            m_whiteClock.totalSeconds += m_whiteClock.incrementSeconds; // Add increment
            m_whiteClock.isRunning = false;
        }
        if (!m_gameOver) {
            m_blackClock.isRunning = true;
            m_blackClock.timer.restart();
        }
    }
    
    // Check for time loss
    if (m_whiteClock.totalSeconds <= 0 && m_whiteClock.isRunning) {
        m_gameOver = true;
        m_gameOverMessage = "Black wins on time!";
    }
    if (m_blackClock.totalSeconds <= 0 && m_blackClock.isRunning) {
        m_gameOver = true;
        m_gameOverMessage = "White wins on time!";
    }
}

void App::resetClocks() {
    m_whiteClock.totalSeconds = m_timeControlMinutes * 60;
    m_whiteClock.isRunning = m_gameState.whiteToMove && !m_gameOver;
    m_whiteClock.timer.restart();
    
    m_blackClock.totalSeconds = m_timeControlMinutes * 60;
    m_blackClock.isRunning = !m_gameState.whiteToMove && !m_gameOver;
    m_blackClock.timer.restart();
}

std::string App::formatTime(int seconds) const {
    int minutes = seconds / 60;
    int secs = seconds % 60;
    std::stringstream ss;
    ss << std::setfill('0') << std::setw(2) << minutes << ":" 
       << std::setfill('0') << std::setw(2) << secs;
    return ss.str();
}
