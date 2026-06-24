// Game.cpp
// This file contains the core "game rules" for Memory Matching.
//
// Think of Game as the brain:
// - It creates a shuffled board of pairs.
// - It handles selecting cards.
// - It decides when a match happens, when a mismatch happens,
//   and when to flip cards back.
// - It tracks moves and detects the win condition.
//
// Important separation:
// - Game does NOT draw anything.
// - UI.cpp is responsible for visuals and input.
// - Game only manages logic + timing.

#include "Game.hpp"
#include <algorithm> // std::shuffle

// Start a new game with a board of size rows x cols.
void Game::newGame(int rows, int cols) {
    // Save board size
    m_rows = rows;
    m_cols = cols;

    // Reset game stats and selection state
    m_moves = 0;
    m_first.reset();   // no first card selected
    m_second.reset();  // no second card selected
    m_lock = false;    // not locked (player can click)
    m_mismatchTimer = 0.f;

    // Total number of cards and number of pairs
    const int n = m_rows * m_cols;
    const int pairs = n / 2;

    // Build a list of ids where each id appears twice (pair)
    // Example for 4 pairs: [0,0,1,1,2,2,3,3]
    std::vector<std::uint16_t> ids;
    ids.reserve(n);
    for (int i = 0; i < pairs; ++i) {
        ids.push_back((std::uint16_t)i);
        ids.push_back((std::uint16_t)i);
    }

    // Shuffle the ids so the board is random every run
    std::shuffle(ids.begin(), ids.end(), m_rng);

    // Create n cards and assign ids from the shuffled list
    m_cards.assign(n, {}); // fill with default-constructed Cards
    for (int i = 0; i < n; ++i) {
        m_cards[i].id = ids[i];               // pair id
        m_cards[i].state = CardState::FaceDown; // start face-down
        m_cards[i].flipT = 0.f;               // flip animation at start
        m_cards[i].targetFaceUp = false;      // target is face-down
        m_cards[i].matchGlow = 0.f;           // no glow initially
    }
}

// Returns true if all cards are matched (and board isn't empty).
bool Game::isWin() const {
    // If any card is not matched yet, game isn't finished.
    for (const auto& c : m_cards) {
        if (c.state != CardState::Matched) return false;
    }
    // If there are no cards at all (edge case), treat as not a win.
    return !m_cards.empty();
}

// Try to select a card by index.
// Returns true if selection did something (flip happened), false otherwise.
bool Game::select(int index) {
    // If we're locked (waiting to flip mismatch back), ignore clicks.
    if (m_lock) return false;

    // Validate index
    if (index < 0 || index >= (int)m_cards.size()) return false;

    Card& c = m_cards[index];

    // Can't select already matched cards
    if (c.state == CardState::Matched) return false;

    // If it's already heading to face up, don't allow re-select
    if (c.targetFaceUp) return false;

    // Flip the chosen card face up (animation target)
    c.setFaceUp(true);

    // If this is the first selection in the pair:
    if (!m_first.has_value()) {
        m_first = index;
        return true;
    }

    // If player clicked the same card again, ignore
    if (m_first.value() == index) return false;

    // If this is the second selection in the pair:
    if (!m_second.has_value()) {
        m_second = index;

        // One "move" is counted when the second card is chosen
        m_moves++;

        // Reference the two selected cards
        const Card& a = m_cards[m_first.value()];
        const Card& b = m_cards[m_second.value()];

        // Match check: same id means pair found
        if (a.id == b.id) {
            // Mark both cards as matched (locks them face up)
            m_cards[m_first.value()].setMatched();
            m_cards[m_second.value()].setMatched();

            // Clear selections so user can continue
            m_first.reset();
            m_second.reset();

            // No lock needed because match is immediate
            m_lock = false;
            m_mismatchTimer = 0.f;
        } else {
            // Mismatch:
            // Lock input and start a timer. After timer expires,
            // update() will flip them back down.
            m_lock = true;
            m_mismatchTimer = 0.85f; // seconds to show mismatch before hiding
        }

        return true;
    }

    // If we already had two cards selected (shouldn't happen often),
    // ignore further selection attempts.
    return false;
}

// Called every frame to advance animations and handle mismatch timing.
void Game::update(float dt) {
    // Update each card's animation (flipT and glow)
    for (auto& c : m_cards) c.update(dt);

    // If mismatch lock is active, count down
    if (m_lock) {
        m_mismatchTimer -= dt;

        // When timer runs out, flip the two selected cards back down
        if (m_mismatchTimer <= 0.f) {
            if (m_first.has_value() && m_second.has_value()) {
                m_cards[m_first.value()].setFaceUp(false);
                m_cards[m_second.value()].setFaceUp(false);
            }

            // Clear selection and unlock input
            m_first.reset();
            m_second.reset();
            m_lock = false;
            m_mismatchTimer = 0.f;
        }
    }
}
