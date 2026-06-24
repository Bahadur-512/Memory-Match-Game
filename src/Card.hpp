// Card.hpp
// This file defines the Card "model" used by the Memory Matching game.
//
// A Card is mostly just state + a tiny bit of animation logic.
// The UI (UI.cpp) decides how to draw it, but the Card stores:
//   - which pair it belongs to (id)
//   - whether it's face down / face up / matched
//   - flip animation progress (flipT)
//   - a small glow effect when a match happens (matchGlow)
//
// Important idea:
// We don’t instantly snap between face down/up visually.
// Instead we set a "target" (targetFaceUp) and smoothly animate flipT toward it.

#pragma once

#include <SFML/Graphics.hpp> // not strictly required for Card itself, but OK if you use SFML types elsewhere
#include <cstdint>           // std::uint16_t
#include <cmath>             // std::sin
#include <algorithm>         // std::max

// The logical state of a card.
enum class CardState {
    FaceDown,  // not matched, currently meant to be down
    FaceUp,    // not matched, currently meant to be up (not heavily used here; we rely on targetFaceUp)
    Matched    // matched pair found; stays face up forever
};

struct Card {
    // Pair identifier.
    // Two cards with the same id are a matching pair.
    std::uint16_t id{0};

    // Current logical state of the card.
    CardState state{CardState::FaceDown};

    // Animation target:
    // - true  => card should flip toward face-up
    // - false => card should flip toward face-down
    bool targetFaceUp{false};

    // Flip animation progress in range [0..1]
    //   0.0 => fully face down
    //   1.0 => fully face up
    float flipT{0.f};

    // Small "matched" glow effect intensity in range [0..1]
    //   1.0 => full glow right after matching
    //   0.0 => no glow
    float matchGlow{0.f};

    // Request the card to be face-up or face-down (animation target).
    // If the card is already matched, we force it to stay face-up.
    void setFaceUp(bool up) {
        targetFaceUp = up;

        // Matched cards should never flip back down.
        if (state == CardState::Matched) {
            targetFaceUp = true;
        }
    }

    // Mark the card as matched.
    // This locks it face-up and triggers a glow effect.
    void setMatched() {
        state = CardState::Matched;
        targetFaceUp = true;  // matched cards stay revealed
        matchGlow = 1.f;      // start glow at full intensity
    }

    // Advance animation timers.
    // dt = seconds since last frame.
    void update(float dt) {
        // How quickly the card flips (bigger = faster).
        const float speed = 6.5f;

        // Move flipT toward the target:
        // - if targetFaceUp is true => increase flipT
        // - otherwise              => decrease flipT
        const float dir = targetFaceUp ? 1.f : -1.f;
        flipT += dir * speed * dt;

        // Clamp flipT to [0..1] so it doesn't overshoot.
        if (flipT < 0.f) flipT = 0.f;
        if (flipT > 1.f) flipT = 1.f;

        // Fade the glow over time after a match.
        if (matchGlow > 0.f) {
            matchGlow -= dt * 1.6f;   // how quickly glow fades
            if (matchGlow < 0.f) matchGlow = 0.f;
        }
    }

    // "Visual" check: are we on the second half of the flip?
    // UI uses this to decide when to show the front icon/number.
    bool visuallyFaceUp() const {
        return flipT > 0.5f;
    }

    // Returns an X scale value used for the flip effect.
    // At the middle of the flip we want the card to look very thin.
    //
    // We use a sine wave:
    //   sin(0) = 0
    //   sin(pi/2) = 1   (middle)
    //   sin(pi) = 0
    //
    // So "1 - sin(...)" dips near the middle, making the card narrow there.
    float flipScaleX() const {
        static constexpr float pi = 3.1415926535f;

        // p goes from 0..1 during the flip
        const float p = flipT;

        // Scale dips near the middle (p ~ 0.5)
        const float s = 1.f - std::sin(p * pi) * 0.92f;

        // Never allow it to go to 0 (0 scale can cause rendering artifacts).
        return std::max(0.06f, s);
    }
};
