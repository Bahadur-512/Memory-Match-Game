// AudioPack.hpp
// This header declares the AudioPack class.
// AudioPack is a tiny "sound library" for the game: it owns a few SoundBuffers
// (flip, match, win) and provides easy getters to access them.

#pragma once  // Prevents this header from being included multiple times in one build.

#include <SFML/Audio.hpp> // SFML audio types like sf::SoundBuffer

class AudioPack {
public:
    // Constructor builds (generates) all sound buffers once at startup.
    // After this, you can reuse them any time with sf::Sound::setBuffer(...) and play().
    AudioPack();

    // Getters that return references to the pre-built sound buffers.
    // Returning const reference avoids copying large audio buffers.
    const sf::SoundBuffer& flip() const { return m_flip; }   // card flip SFX
    const sf::SoundBuffer& match() const { return m_match; } // successful match SFX
    const sf::SoundBuffer& win() const { return m_win; }     // win chord SFX

private:
    // The actual audio data for each effect (kept in memory).
    sf::SoundBuffer m_flip;
    sf::SoundBuffer m_match;
    sf::SoundBuffer m_win;

    // Helper: generate a simple sine-tone buffer (beep).
    // hz     = frequency in Hertz
    // sec    = duration in seconds
    // volume = amplitude scaling (roughly 0..1)
    static sf::SoundBuffer makeTone(float hz, float sec, float volume);

    // Helper: generate a "win" chord by mixing multiple tones.
    static sf::SoundBuffer makeWinChord();
};
