// main.cpp
// Entry point of the whole game.
// This file is intentionally small: it creates the window, constructs the game
// objects (Game, Scoreboard, AudioPack, UI), and then runs the main loop.
//
// Think of it like this:
// - Game      = rules + state (cards, moves, matching logic)
// - Scoreboard= best scores saved to a file
// - AudioPack = generates simple sound effects in memory
// - UI        = handles input, screen navigation, drawing, and calling Game logic

#include <SFML/Graphics.hpp>   // SFML window + rendering
#include "Game.hpp"            // core game logic
#include "Scoreboard.hpp"      // save/load best scores
#include "AudioPack.hpp"       // sound effects
#include "UI.hpp"              // menus + rendering + input handling

int main() {
    // Create the main window (1280x720) with a title.
    // SFML 3 uses sf::VideoMode({width, height}) style.
    sf::RenderWindow window(sf::VideoMode({1280u, 720u}), "Memory Matching (SFML 3)");

    // VSync helps keep animations smooth and prevents the game from running
    // too fast on high-refresh systems.
    window.setVerticalSyncEnabled(true);

    // Create the game logic object (board, cards, win checking, etc.).
    Game game;

    // Scoreboard writes best results to a text file.
    // This file will be created in the current working directory (usually your build/run folder).
    Scoreboard scoreboard("scores.txt");

    // AudioPack procedurally generates small sound buffers (flip, match, win).
    AudioPack audio;

    // UI owns the menus, gameplay screen rendering, and user input routing.
    // We pass references so UI can talk to these systems.
    UI ui(window, game, scoreboard, audio);

    // UI::init loads fonts and prepares internal objects.
    // If it fails, we exit early (common reason: font path not found).
    if (!ui.init()) {
        return 1; // font not found
    }

    // Clock is used to measure "dt" (delta time): how many seconds passed
    // since the last frame. This makes movement/animation frame-rate independent.
    sf::Clock clock;

    // Main game loop: runs until the window is closed.
    while (window.isOpen()) {
        // Handle all pending events (keyboard/mouse/window close, etc.)
        while (auto ev = window.pollEvent()) {
            // UI decides what to do with each event based on current screen state.
            ui.onEvent(*ev);
        }

        // Calculate delta time in seconds since last frame.
        float dt = clock.restart().asSeconds();

        // Update UI and game logic (animations, timers, win detection).
        ui.update(dt);

        // Render pass:
        // clear -> draw -> display
        window.clear();
        ui.draw();
        window.display();
    }

    return 0; // clean exit
}
