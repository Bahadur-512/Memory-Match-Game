// Game.hpp
// Header for the Game class (the game logic / rules).
//
// Game owns the state of the board (cards), move counter, and the
// matching logic (first pick, second pick, mismatch delay, win check).
//
// UI uses Game like this:
// - game.newGame(rows, cols)     -> create a shuffled board
// - game.select(index)           -> attempt to flip a card
// - game.update(dt)              -> advance animations + mismatch timer
// - game.cards()                 -> read card states for rendering
// - game.isWin() / game.moves()  -> show stats and end screen

#pragma once

#include <vector>     // std::vector for the cards container
#include <optional>   // std::optional to track selected indices cleanly
#include <random>     // RNG for shuffling
#include <cstdint>    // fixed-width integer types (uint16_t)
#include "Card.hpp"   // Card struct + CardState enum

class Game {
public:
    // Create a fresh game board of size rows x cols.
    // Cards are assigned pair IDs and then shuffled.
    void newGame(int rows, int cols);

    // Board dimensions (used by UI to know how to layout the grid).
    int rows() const { return m_rows; }
    int cols() const { return m_cols; }

    // Read-only access to cards (UI uses this to draw).
    const std::vector<Card>& cards() const { return m_cards; }

    // Mutable access to cards (kept here in case you later want UI/tools
    // to manipulate card state directly, but normally Game.cpp should own logic).
    std::vector<Card>& cards() { return m_cards; }

    // True if every card is matched.
    bool isWin() const;

    // Number of moves made so far.
    // In this game, a "move" increments when the player picks the 2nd card.
    int moves() const { return m_moves; }

    // Attempt to select a card by index (0..cards.size-1).
    // Returns true if selection was accepted (card flip started),
    // false if ignored (locked, invalid index, already face-up/matched, etc).
    bool select(int index);

    // Per-frame update:
    // - advances card flip animation + glow
    // - handles mismatch timer and auto-flips back down
    void update(float dt);

    // When locked, user input should be ignored (during mismatch delay).
    bool isLocked() const { return m_lock; }

private:
    // Current board size (defaults are 4x4).
    int m_rows{4};
    int m_cols{4};

    // Move counter (increments once per pair attempt).
    int m_moves{0};

    // The full list of cards, stored row-major (left-to-right, top-to-bottom).
    std::vector<Card> m_cards;

    // Indices of the two currently selected cards (if any).
    // Using optional avoids special "magic" values like -1.
    std::optional<int> m_first;
    std::optional<int> m_second;

    // When true, the game is temporarily locked to prevent extra clicks.
    // Used during mismatch delay so player can't spam clicks.
    bool m_lock{false};

    // Countdown timer (seconds) before mismatched cards are flipped back down.
    float m_mismatchTimer{0.f};

    // Random generator used for shuffling ids in newGame().
    std::mt19937 m_rng{ std::random_device{}() };

    // Helper to convert (row, col) -> 1D index.
    // Not used in the current UI code, but handy for future features.
    int idx(int r, int c) const { return r * m_cols + c; }
};
