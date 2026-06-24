// UI.hpp
// Header for the UI system of the Memory Matching game.
//
// What this file does:
// - Declares the UI class (no implementation here, only declarations).
// - UI is responsible for: screens (Menu/Difficulty/HowTo/Playing/Win),
//   drawing everything, processing user input, and showing scores/time.
//
// How UI connects to the rest of the project:
// - UI talks to Game for game logic (cards, matching, win check, moves).
// - UI talks to Scoreboard for saving/loading best records.
// - UI talks to AudioPack for sound buffers (flip/match/win).
// - UI uses Button and RoundedRect for UI widgets.
//
// SFML 3 note:
// - We keep sf::Font inside UI and pass it to Buttons/Text.
// - init() is used to load the font and then rebuild buttons.

#pragma once

#include <SFML/Graphics.hpp> // window, rendering, shapes, text, colors
#include <SFML/Audio.hpp>    // sound playback
#include <vector>            // std::vector
#include <random>            // RNG for particles
#include <string>            // std::string

#include "Game.hpp"          // game logic + card list
#include "Scoreboard.hpp"    // best score persistence
#include "AudioPack.hpp"     // generated sound buffers
#include "Button.hpp"        // clickable UI button
#include "RoundedRect.hpp"   // rounded rectangle shape used for panels/cards/buttons

class UI {
public:
    // UI is constructed with references (it does not own these).
    // - win: the SFML window to draw into.
    // - game: the game logic (cards, moves, win).
    // - board: best score storage.
    // - audio: sound buffer pack.
    UI(sf::RenderWindow& win, Game& game, Scoreboard& board, AudioPack& audio);

    // Loads resources (font), rebuilds buttons, loads scoreboard, sets initial screen.
    // Returns false if font couldn't be loaded.
    bool init();

    // Receives SFML events from main loop:
    // - close window
    // - mouse move/click
    // - ESC key handling
    void onEvent(const sf::Event& e);

    // Per-frame update:
    // - background particles
    // - game updates (flip animations, mismatch delay)
    // - win detection and saving scores
    void update(float dt);

    // Per-frame draw:
    // - background
    // - draws active screen UI (menu/difficulty/how-to/playing/win)
    void draw();

private:
    // UI can be in one of these screens at any time.
    enum class Screen { Menu, Difficulty, HowTo, Playing, Win };

    // Small background particle used for visual effect (Aurora theme).
    struct Particle {
        sf::Vector2f pos; // current position (x,y)
        sf::Vector2f vel; // velocity per second (pixels/sec)
        float r{2.f};     // radius of the particle circle
        float a{140.f};   // alpha (transparency) in [0..255] (stored as float for easy animation)
    };

    // --- External references (owned elsewhere) ---
    sf::RenderWindow& m_win; // render target + input source
    Game& m_game;            // core game state/logic
    Scoreboard& m_board;     // persistent best scores
    AudioPack& m_audio;      // sound buffers

    // --- UI resources/state ---
    sf::Font m_font;                 // loaded in init()
    Screen m_screen{Screen::Menu};   // starting screen

    // Current board size (difficulty).
    // - Updated from difficulty screen
    // - Used to start new game
    int m_rows{4};
    int m_cols{4};

    // Runtime stats for the current run.
    float m_timeSec{0.f}; // elapsed seconds (stops increasing once you win)
    bool m_winSaved{false}; // ensures we only save score once per win

    // Sound effects
    // These are sf::Sound (players) that use buffers from AudioPack.
    sf::Sound m_sfxFlip;
    sf::Sound m_sfxMatch;
    sf::Sound m_sfxWin;

    // Background particles + RNG
    std::vector<Particle> m_particles;
    std::mt19937 m_rng{ std::random_device{}() };

    // Buttons used across screens.
    // They are created in constructor, then re-created in init() after font is loaded.
    Button m_btnStart;
    Button m_btnDifficulty;
    Button m_btnHow;
    Button m_btnQuit;

    Button m_btnEasy;
    Button m_btnMedium;
    Button m_btnHard;
    Button m_btnBack;

    Button m_btnRestart;
    Button m_btnMenu;

    // Track mouse position for hover states and for consistent behavior after screen changes.
    sf::Vector2f m_mouse{0.f, 0.f};

private:
    // Tries to load font from assets and fallback locations.
    bool loadFont();

    // Positions buttons based on current screen and window size.
    // This is important because hit-testing (contains) depends on where the button is.
    void layoutForScreen();              // ✅ NEW

    // Generates a string key used by Scoreboard for current difficulty.
    // Example: "4x4"
    std::string diffKey() const;

    // Reset timer and win-save flag when starting a new run.
    void resetRun();

    // Start a new game in Game, reset stats, switch to Playing screen.
    void startGame(int rows, int cols);

    // Particle system setup and update.
    void setupParticles();
    void updateParticles(float dt);

    // Draw background (solid base + particles + subtle vignette).
    void drawBackground() const;

    // Hover/click handling.
    // updateHover marks which button is hovered.
    // handleClick performs actions depending on screen and click location.
    void updateHover(sf::Vector2f mouse);
    void handleClick(sf::Vector2f mouse);

    // Board geometry helpers:
    // - boardTopLeft: where to start drawing the grid so it is centered
    // - cardIndexAt: convert mouse position into a card index (or -1 if no card)
    sf::Vector2f boardTopLeft(float tile, float gap) const;
    int cardIndexAt(sf::Vector2f p, float tile, float gap) const;

    // Draw each screen.
    void drawMenu() const;
    void drawDifficulty() const;
    void drawHowTo() const;
    void drawPlaying() const;
    void drawWin() const;

    // Draw a single card with flip animation and optional match glow.
    void drawCard(int i, sf::Vector2f pos, float size) const;

    // Helper to create sf::Text with consistent styling.
    sf::Text makeText(const std::string& s, unsigned size) const;
};
