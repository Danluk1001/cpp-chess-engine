#ifndef APP_HPP
#define APP_HPP

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <string>
#include <map>
#include <memory>

#include "Theme.hpp"
#include "GameState.hpp"
#include "ChessEngine.hpp"
#include "Move.hpp"

enum class GameMode {
    HumanVsHuman,
    HumanVsCPU,
    CPUVsCPU
};

enum class Difficulty {
    Beginner,     // depth 1
    Easy,         // depth 2
    Intermediate, // depth 3
    Hard,         // depth 4
    Evil          // depth 5
};

class App {
public:
    App(unsigned int width, unsigned int height);
    void run();

private:
    void processEvents();
    void update();
    void render();
    void updateTileSize(); // Recalculate tile size based on current window size

    void drawBoard();
    void drawPieces();
    void drawMenuBar();

    void handleMouseClick(const sf::Vector2f& mousePos);

    void loadPieceTextures();
    void loadWindowIcon();
    void setupStartingPosition();
    
    void requestHint();
    void undoMove();
    void showLegalMoves(int rank, int file);
    void makeCPUMove();
    void checkGameOver();
    bool isGameOver() const;
    std::string getGameOverMessage() const;
    int getDifficultyDepth() const;
    void saveGame(const std::string& filename);
    void loadGame(const std::string& filename);
    void startMoveAnimation(const Move& move, char piece);
    void startNewGame(GameMode mode, bool playerIsWhite);
    void drawMoveLog();
    void drawColorSelectionPopup();
    std::string moveToNotation(const Move& move) const;
    void playMoveSound(bool isCapture);
    void updateClocks();
    void resetClocks();
    std::string formatTime(int seconds) const;

private:
    void loadFonts();
    void loadSounds();
    sf::RenderWindow m_window;
    Theme            m_theme;
    float            m_tileSize{0.f};

    // Game state and engine
    GameState m_gameState;
    ChessEngine m_engine;
    
    // Move history for undo
    struct MoveHistoryEntry {
        Move move;
        bool castlingRights[4];
        int enPassantRank;
        int enPassantFile;
        int halfmoveClock;
    };
    std::vector<MoveHistoryEntry> m_moveHistory;

    // Piece textures, keyed by "P","p","N","n",...
    std::map<std::string, sf::Texture> m_pieceTextures;

    // Themes
    int                      m_themeIndex{0};
    std::vector<Theme>       m_themes;
    std::vector<std::string> m_themeNames;

    // Font / menu bar
    sf::Font m_font;
    bool     m_fontLoaded{false};

    static constexpr float MENU_BAR_HEIGHT = 32.f;

    sf::FloatRect m_fileBounds{};
    sf::FloatRect m_editBounds{};

    bool m_fileMenuOpen{false};
    std::vector<sf::FloatRect> m_themeItemBounds; // for theme menu hit-testing

    // Piece selection
    bool m_hasSelection{false};
    int  m_selRank{-1};
    int  m_selFile{-1};
    
    // Legal moves for selected piece
    std::vector<Move> m_legalMoves;
    
    // Hint move (for highlighting)
    Move m_hintMove;
    bool m_hasHint{false};
    
    // Game mode and CPU settings
    GameMode m_gameMode{GameMode::HumanVsHuman};
    Difficulty m_difficulty{Difficulty::Intermediate};
    bool m_whiteIsHuman{true};
    bool m_blackIsHuman{true};
    
    // Last move tracking (for highlighting)
    Move m_lastMove;
    bool m_hasLastMove{false};
    
    // Game over state
    bool m_gameOver{false};
    std::string m_gameOverMessage;
    
    // CPU move tracking
    bool m_cpuMovePending{false};
    
    // Edit menu
    bool m_editMenuOpen{false};
    std::vector<sf::FloatRect> m_editItemBounds;
    
    // File menu submenus
    bool m_newGameSubmenuOpen{false};
    std::vector<sf::FloatRect> m_newGameItemBounds;
    std::vector<sf::FloatRect> m_fileItemBounds;
    
    // Difficulty submenu (for Human vs CPU)
    bool m_difficultySubmenuOpen{false};
    std::vector<sf::FloatRect> m_difficultyItemBounds;
    
    // Color selection popup
    bool m_showColorPopup{false};
    GameMode m_pendingGameMode{GameMode::HumanVsHuman};
    sf::FloatRect m_colorPopupWhiteBounds{};
    sf::FloatRect m_colorPopupBlackBounds{};
    
    // Move animation
    struct AnimatingPiece {
        char piece;
        sf::Vector2f startPos;
        sf::Vector2f endPos;
        float progress; // 0.0 to 1.0
        bool isKnight; // For L-shaped animation
        bool isDiagonal; // For bishop diagonal animation
        int fromRank, fromFile, toRank, toFile;
    };
    std::vector<AnimatingPiece> m_animatingPieces;
    static constexpr float ANIMATION_DURATION = 0.3f; // seconds
    sf::Clock m_animationClock;
    
    // Piece color customization
    sf::Color m_customWhiteColor{255, 255, 255};
    sf::Color m_customBlackColor{30, 30, 30};
    bool m_useCustomColors{false};
    std::vector<sf::FloatRect> m_pieceColorItemBounds;
    
    // Move log
    std::vector<std::string> m_moveLog;
    static constexpr float LOG_PANEL_WIDTH = 250.f;
    sf::FloatRect m_newGameButtonBounds{};
    sf::FloatRect m_hintButtonBounds{};
    sf::FloatRect m_undoButtonBounds{};
    
    // Sound effects
    sf::SoundBuffer m_moveSoundBuffer;
    sf::SoundBuffer m_captureSoundBuffer;
    std::unique_ptr<sf::Sound> m_moveSound;
    std::unique_ptr<sf::Sound> m_captureSound;
    bool m_soundsLoaded{false};
    
    // Clocks
    struct Clock {
        int totalSeconds;
        int incrementSeconds; // time added after each move
        sf::Clock timer;
        bool isRunning;
    };
    Clock m_whiteClock;
    Clock m_blackClock;
    bool m_clocksEnabled{false};
    int m_timeControlMinutes{10};
    int m_timeControlIncrement{0};
    
    // Game timer (for CPU games)
    sf::Clock m_gameTimer;
    bool m_gameTimerRunning{false};
    
    // Score tracking (captures)
    int m_whiteScore{0};
    int m_blackScore{0};
    
    // Board flip
    bool m_boardFlipped{false};
    
    // Font selection
    std::vector<std::string> m_availableFonts;
    int m_fontIndex{0};
    std::vector<sf::FloatRect> m_fontItemBounds;
    
    // Redo stack
    std::vector<MoveHistoryEntry> m_redoStack;
};

#endif // APP_HPP
