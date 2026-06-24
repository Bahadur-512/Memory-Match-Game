// AudioPack.cpp
// This file generates small sound effects in code (no external audio files needed).
// It creates SFML SoundBuffers from raw PCM samples (16-bit mono at 44.1kHz).

#include "AudioPack.hpp"

// Standard library includes used here:
// - vector: store generated audio samples
// - cmath: sin() to generate sine waves
// - cstdint: fixed-size integer types like int16_t, uint64_t
// - algorithm: std::max used for envelope clamp
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>

// Global sample rate for all generated sounds (CD quality).
// 44100 samples per second is standard for games/audio.
static constexpr unsigned sampleRate = 44100;

// makeTone()
// Creates a simple sine-wave "beep" sound at a given frequency (hz),
// duration (sec), and volume (0..1 range is typical).
sf::SoundBuffer AudioPack::makeTone(float hz, float sec, float volume) {

    // Total number of samples we need for (duration seconds * sampleRate).
    // Using uint64_t so we can safely hold large counts.
    const std::uint64_t count = (std::uint64_t)(sampleRate * sec);

    // This vector holds the final PCM samples in 16-bit signed format.
    // SFML expects int16 samples for SoundBuffer::loadFromSamples.
    std::vector<std::int16_t> s(count);

    // 2*pi constant used in sine wave calculation.
    const float twoPi = 6.283185307f;

    // Generate each audio sample one by one.
    for (std::uint64_t i = 0; i < count; ++i) {

        // Convert sample index into time in seconds.
        float t = (float)i / (float)sampleRate;

        // A basic sine wave: sin(2*pi*frequency*time)
        float wave = std::sin(twoPi * hz * t);

        // Envelope value (volume shaping) to avoid harsh clicks at start/end.
        float env = 1.f;

        // tiny attack/release so it feels less harsh
        // "attack" = fade in, "release" = fade out
        float a = 0.02f, r = 0.05f;

        // Fade in at the start (0 -> 1 over 'a' seconds)
        if (t < a) env = t / a;

        // Fade out near the end (1 -> 0 over 'r' seconds)
        if (t > sec - r) env = std::max(0.f, (sec - t) / r);

        // Final sample value after envelope and volume scaling.
        float v = wave * env * volume;

        // Convert float [-1..1] range into int16 [-32768..32767].
        // 32767 is max positive value in int16.
        s[i] = (std::int16_t)(v * 32767.f);
    }

    // Create a SoundBuffer and load our sample array into it.
    sf::SoundBuffer buf;

    // loadFromSamples arguments:
    // 1) pointer to sample data
    // 2) sample count
    // 3) channel count (1 = mono)
    // 4) sample rate
    // 5) channel map (SFML 3 uses SoundChannel enum)
    const bool ok = buf.loadFromSamples(
        s.data(),
        count,
        1,
        sampleRate,
        { sf::SoundChannel::Mono }
    );

    // We don't use 'ok' here, but keeping it avoids compiler warnings.
    // In normal conditions, ok should be true.
    (void)ok; // avoid nodiscard warning; ok should be true in normal conditions

    // Return a fully built buffer that can be played by sf::Sound.
    return buf;
}

// makeWinChord()
// Creates a "win" sound by mixing three sine waves (a chord).
// Mixing = summing multiple sine waves together with different weights.
sf::SoundBuffer AudioPack::makeWinChord() {

    // Duration for the win sound
    const float sec = 0.55f;

    // Number of samples for that duration
    const std::uint64_t count = (std::uint64_t)(sampleRate * sec);

    // PCM sample buffer (mono, 16-bit)
    std::vector<std::int16_t> s(count);

    // Frequencies for a pleasant chord:
    // C5, E5, G5 (a C major chord)
    float aHz = 523.25f; // C5
    float bHz = 659.25f; // E5
    float cHz = 783.99f; // G5

    // 2*pi constant for sine waves
    const float twoPi = 6.283185307f;

    // Build the samples
    for (std::uint64_t i = 0; i < count; ++i) {

        // Time in seconds for this sample
        float t = (float)i / (float)sampleRate;

        // Mix 3 sine waves with different weights.
        // Weights sum < 1 to avoid clipping (too loud).
        float wave =
            0.50f * std::sin(twoPi * aHz * t) +
            0.35f * std::sin(twoPi * bHz * t) +
            0.25f * std::sin(twoPi * cHz * t);

        // Envelope again: fade in/out so it doesn't click
        float env = 1.f;
        float a = 0.02f, r = 0.12f;

        // Fade in (attack)
        if (t < a) env = t / a;

        // Fade out (release) near the end
        if (t > sec - r) env = std::max(0.f, (sec - t) / r);

        // Final value with a fixed overall volume (0.65 here)
        float v = wave * env * 0.65f;

        // Convert to int16 PCM sample
        s[i] = (std::int16_t)(v * 32767.f);
    }

    // Load generated samples into an SFML buffer
    sf::SoundBuffer buf;
    const bool ok = buf.loadFromSamples(
        s.data(),
        count,
        1,
        sampleRate,
        { sf::SoundChannel::Mono }
    );

    // Ignore result but silence warnings
    (void)ok;

    // Return the chord sound buffer
    return buf;
}

// AudioPack constructor
// Pre-generates all sound effects once so gameplay can just "play()" them instantly.
AudioPack::AudioPack() {

    // Flip: short high beep
    m_flip = makeTone(820.f, 0.08f, 0.55f);

    // Match: slightly higher beep
    m_match = makeTone(1040.f, 0.10f, 0.55f);

    // Win: chord sound
    m_win = makeWinChord();
}
