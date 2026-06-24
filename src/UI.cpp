// UI.cpp
// Implements the UI (screens + drawing + input handling) for the Memory Matching game.
//
// Big picture:
// - UI owns the "presentation layer": menu screens, buttons, drawing cards, and background effects.
// - Game owns the "game logic": card states, matching rules, moves, win detection.
// - Scoreboard stores best scores on disk.
// - AudioPack generates simple sound buffers (flip/match/win).
//
// UI flow:
// - init(): loads font, builds buttons, loads scoreboard, spawns particles, starts on Menu screen.
// - onEvent(): reads SFML events and routes mouse/keyboard to updateHover() / handleClick().
// - update(): advances particles + game state, saves score if won.
// - draw(): draws background and whichever screen is active.
//

#include "UI.hpp"
#include <sstream>    // std::ostringstream
#include <iomanip>    // std::setprecision, std::fixed
#include <cmath>      // std::sin, std::cos
#include <algorithm>  // std::max, std::min
#include <cstdint>    // std::uint8_t

// Helper: clamp a float to [0,255] and return it as an 8-bit value.
// Used for alpha values so we never overflow sf::Color alpha.
static std::uint8_t clampU8(float v) {
    if (v < 0.f) v = 0.f;
    if (v > 255.f) v = 255.f;
    return static_cast<std::uint8_t>(v);
}

// UI constructor
// - Stores references to window/game/scoreboard/audio.
// - Creates sf::Sound objects from the AudioPack buffers.
// - Buttons are initialized using m_font, but the font isn't loaded yet.
//   That's why init() "rebuilds" buttons after loading the font.
UI::UI(sf::RenderWindow& win, Game& game, Scoreboard& board, AudioPack& audio)
: m_win(win),
  m_game(game),
  m_board(board),
  m_audio(audio),
  m_sfxFlip(audio.flip()),
  m_sfxMatch(audio.match()),
  m_sfxWin(audio.win()),
  m_btnStart(m_font, "Start"),
  m_btnDifficulty(m_font, "Difficulty"),
  m_btnHow(m_font, "How to Play"),
  m_btnQuit(m_font, "Quit"),
  m_btnEasy(m_font, "Easy  4 x 4"),
  m_btnMedium(m_font, "Medium  6 x 6"),
  m_btnHard(m_font, "Hard  8 x 8"),
  m_btnBack(m_font, "Back"),
  m_btnRestart(m_font, "Restart"),
  m_btnMenu(m_font, "Menu")
{
    // Nothing else here: font is loaded in init().
}

// Loads the UI font.
// Tries project font first, then common fallbacks on Windows.
bool UI::loadFont() {
    // You have assets/fonts/main.ttf, so load that first
    if (m_font.openFromFile("assets/fonts/main.ttf")) return true;
    if (m_font.openFromFile("assets/fonts/Inter-Regular.ttf")) return true;
    if (m_font.openFromFile("C:/Windows/Fonts/segoeui.ttf")) return true;
    if (m_font.openFromFile("C:/Windows/Fonts/arial.ttf")) return true;
    return false;
}

// One-time initialization for UI.
// - Load font
// - Re-create buttons using the loaded font (important for SFML 3)
// - Load scoreboard from file
// - Create moving background particles
// - Reset current run timer and switch to Menu screen
bool UI::init() {
    if (!loadFont()) return false;

    // Re-create buttons now that font exists
    m_btnStart      = Button(m_font, "Start");
    m_btnDifficulty = Button(m_font, "Difficulty");
    m_btnHow        = Button(m_font, "How to Play");
    m_btnQuit       = Button(m_font, "Quit");

    m_btnEasy   = Button(m_font, "Easy  4 x 4", 20);
    m_btnMedium = Button(m_font, "Medium  6 x 6", 20);
    m_btnHard   = Button(m_font, "Hard  8 x 8", 20);
    m_btnBack   = Button(m_font, "Back");

    m_btnRestart = Button(m_font, "Restart");
    m_btnMenu    = Button(m_font, "Menu");

    // Load best-scores file into memory.
    m_board.load();

    setupParticles();
    resetRun();
    m_screen = Screen::Menu;

    // Place buttons according to the current screen.
    layoutForScreen(); // ✅ important

    // Start with hover off-screen so no button appears hovered at launch.
    updateHover({-9999.f, -9999.f});

    return true;
}

// Utility for creating text with common styling.
// Keeps text color consistent across screens.
sf::Text UI::makeText(const std::string& s, unsigned size) const {
    sf::Text t(m_font, s, size);
    t.setFillColor(sf::Color(240, 240, 245, 255));
    return t;
}

// Positions/sizes buttons depending on which screen we are on.
// This makes input detection correct because Button::contains()
// uses the button's current shape bounds.
void UI::layoutForScreen() {
    const float w = (float)m_win.getSize().x;
    const float h = (float)m_win.getSize().y;

    // Main menu layout
    if (m_screen == Screen::Menu) {
        const float cx = w * 0.5f - 140.f;
        float y = 220.f;

        m_btnStart.setPosition({cx, y});      y += 76.f;
        m_btnDifficulty.setPosition({cx, y}); y += 76.f;
        m_btnHow.setPosition({cx, y});        y += 76.f;
        m_btnQuit.setPosition({cx, y});
    }

    // Difficulty menu layout (bigger width buttons)
    if (m_screen == Screen::Difficulty) {
        const float cx = w * 0.5f - 170.f;
        float y = 220.f;

        m_btnEasy.setSize({340.f, 56.f});
        m_btnMedium.setSize({340.f, 56.f});
        m_btnHard.setSize({340.f, 56.f});

        m_btnEasy.setPosition({cx, y});   y += 76.f;
        m_btnMedium.setPosition({cx, y}); y += 76.f;
        m_btnHard.setPosition({cx, y});   y += 90.f;

        m_btnBack.setPosition({cx, y});
    }

    // Bottom buttons for gameplay/win screens
    if (m_screen == Screen::Playing || m_screen == Screen::Win) {
        float y = h - 90.f;
        m_btnRestart.setPosition({70.f, y});
        m_btnMenu.setPosition({370.f, y});
    }
}

// Creates particle background data.
// Each particle is a small circle with random position/velocity/radius/alpha.
void UI::setupParticles() {
    m_particles.clear();
    std::uniform_real_distribution<float> rx(0.f, (float)m_win.getSize().x);
    std::uniform_real_distribution<float> ry(0.f, (float)m_win.getSize().y);
    std::uniform_real_distribution<float> rv(14.f, 55.f);
    std::uniform_real_distribution<float> rr(1.2f, 3.2f);
    std::uniform_real_distribution<float> ra(60.f, 150.f);

    const int n = 70;
    m_particles.resize(n);
    for (auto& p : m_particles) {
        p.pos = { rx(m_rng), ry(m_rng) };
        float sp = rv(m_rng);
        float ang = rx(m_rng) * 0.01f;
        p.vel = { std::cos(ang) * sp, std::sin(ang) * sp };
        p.r = rr(m_rng);
        p.a = ra(m_rng);
    }
}

// Moves particles each frame.
// Wrap-around logic: when a particle exits one side, it appears on the opposite side.
void UI::updateParticles(float dt) {
    const float w = (float)m_win.getSize().x;
    const float h = (float)m_win.getSize().y;

    for (auto& p : m_particles) {
        p.pos += p.vel * dt;

        if (p.pos.x < -20) p.pos.x = w + 20;
        if (p.pos.x > w + 20) p.pos.x = -20;
        if (p.pos.y < -20) p.pos.y = h + 20;
        if (p.pos.y > h + 20) p.pos.y = -20;
    }
}

// Draws the background:
// - solid base color
// - floating particles
// - a subtle rounded "vignette" panel
void UI::drawBackground() const {
    sf::RectangleShape bg({(float)m_win.getSize().x, (float)m_win.getSize().y});
    bg.setFillColor(sf::Color(18, 18, 28, 255));
    m_win.draw(bg);

    for (const auto& p : m_particles) {
        sf::CircleShape c(p.r);
        c.setPosition(p.pos);
        c.setFillColor(sf::Color(120, 190, 255, clampU8(p.a)));
        m_win.draw(c);
    }

    RoundedRect panel({(float)m_win.getSize().x - 60.f, (float)m_win.getSize().y - 60.f}, 26.f, 14);
    panel.setPosition({30.f, 30.f});
    panel.setFillColor(sf::Color(0, 0, 0, 45));
    panel.setOutlineThickness(1.f);
    panel.setOutlineColor(sf::Color(255, 255, 255, 25));
    m_win.draw(panel);
}

// Generates the key used by Scoreboard for current rows/cols.
// Example: "4x4"
std::string UI::diffKey() const {
    std::ostringstream ss;
    ss << m_rows << "x" << m_cols;
    return ss.str();
}

// Resets current run (timer + "already saved win" flag).
// Called when starting a new game.
void UI::resetRun() {
    m_timeSec = 0.f;
    m_winSaved = false;
}

// Start a new game and switch UI to Playing screen.
// Also repositions bottom gameplay buttons after switching screens.
void UI::startGame(int rows, int cols) {
    m_rows = rows;
    m_cols = cols;
    m_game.newGame(rows, cols);
    resetRun();
    m_screen = Screen::Playing;
    layoutForScreen();
    updateHover(m_mouse);
}

// Main event handler (called from main loop).
// Handles window close, mouse move, clicks, and ESC to go back.
void UI::onEvent(const sf::Event& e) {
    // Window close event
    if (e.is<sf::Event::Closed>()) {
        m_win.close();
        return;
    }

    // Mouse move -> update hover states
    if (const auto* mm = e.getIf<sf::Event::MouseMoved>()) {
        m_mouse = { (float)mm->position.x, (float)mm->position.y };
        updateHover(m_mouse);
    }

    // Mouse click -> handle actions
    if (const auto* mb = e.getIf<sf::Event::MouseButtonPressed>()) {
        if (mb->button == sf::Mouse::Button::Left) {
            sf::Vector2f p{ (float)mb->position.x, (float)mb->position.y };
            handleClick(p);
        }
    }

    // Keyboard ESC -> back navigation
    if (const auto* key = e.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            if (m_screen == Screen::Playing) m_screen = Screen::Menu;
            else if (m_screen == Screen::Difficulty || m_screen == Screen::HowTo) m_screen = Screen::Menu;
            layoutForScreen();
            updateHover(m_mouse);
        }
    }
}

// Updates hover status for relevant buttons based on current screen.
void UI::updateHover(sf::Vector2f mouse) {
    // Ensure buttons are positioned before checking bounds.
    layoutForScreen();

    auto hoverButtons = [&](Button& a, Button& b, Button& c, Button& d) {
        a.updateHover(mouse);
        b.updateHover(mouse);
        c.updateHover(mouse);
        d.updateHover(mouse);
    };

    if (m_screen == Screen::Menu) hoverButtons(m_btnStart, m_btnDifficulty, m_btnHow, m_btnQuit);
    if (m_screen == Screen::Difficulty) hoverButtons(m_btnEasy, m_btnMedium, m_btnHard, m_btnBack);

    // Gameplay has only 2 buttons
    if (m_screen == Screen::Playing || m_screen == Screen::Win) {
        m_btnRestart.updateHover(mouse);
        m_btnMenu.updateHover(mouse);
    }
}

// Handles click logic depending on current screen.
void UI::handleClick(sf::Vector2f mouse) {
    // Make sure positions are correct before hit-testing.
    layoutForScreen();

    // --- MENU SCREEN ---
    if (m_screen == Screen::Menu) {
        if (m_btnStart.contains(mouse)) startGame(m_rows, m_cols);
        else if (m_btnDifficulty.contains(mouse)) m_screen = Screen::Difficulty;
        else if (m_btnHow.contains(mouse)) m_screen = Screen::HowTo;
        else if (m_btnQuit.contains(mouse)) m_win.close();

        // After changing screen, reposition and refresh hover state.
        layoutForScreen();
        updateHover(mouse);
        return;
    }

    // --- DIFFICULTY SCREEN ---
    if (m_screen == Screen::Difficulty) {
        // Selecting difficulty sets new rows/cols and returns to Menu
        if (m_btnEasy.contains(mouse))   { m_rows = 4; m_cols = 4; m_screen = Screen::Menu; }
        else if (m_btnMedium.contains(mouse)) { m_rows = 6; m_cols = 6; m_screen = Screen::Menu; }
        else if (m_btnHard.contains(mouse))   { m_rows = 8; m_cols = 8; m_screen = Screen::Menu; }
        else if (m_btnBack.contains(mouse))   m_screen = Screen::Menu;

        layoutForScreen();
        updateHover(mouse);
        return;
    }

    // --- HOW TO PLAY SCREEN ---
    // Any click returns to Menu (simple UX)
    if (m_screen == Screen::HowTo) {
        m_screen = Screen::Menu;
        layoutForScreen();
        updateHover(mouse);
        return;
    }

    // --- PLAYING/WIN SCREENS: bottom buttons ---
    if (m_screen == Screen::Playing || m_screen == Screen::Win) {
        if (m_btnRestart.contains(mouse)) { startGame(m_rows, m_cols); return; }
        if (m_btnMenu.contains(mouse))    { m_screen = Screen::Menu; layoutForScreen(); updateHover(mouse); return; }
    }

    // --- PLAYING SCREEN: clicking the card grid ---
    if (m_screen == Screen::Playing) {
        const float tile = 78.f;
        const float gap  = 14.f;

        // Convert mouse position into a card index (or -1 if none hit)
        int idx = cardIndexAt(mouse, tile, gap);
        if (idx >= 0) {
            // Ask the Game logic to select/flip the card.
            bool ok = m_game.select(idx);

            // Play "flip" if selection was accepted.
            if (ok) m_sfxFlip.play();

            // If the selected card is already Matched (meaning a match was formed),
            // play match sound. (Quick heuristic: game sets Matched immediately.)
            if (m_game.cards()[idx].state == CardState::Matched) m_sfxMatch.play();
        }
    }
}

// Computes where the card board starts (top-left corner) so the grid is centered.
sf::Vector2f UI::boardTopLeft(float tile, float gap) const {
    const float w = (float)m_win.getSize().x;
    const float h = (float)m_win.getSize().y;

    float boardW = m_cols * tile + (m_cols - 1) * gap;
    float boardH = m_rows * tile + (m_rows - 1) * gap;

    // center the board, then push down a bit
    float x = (w - boardW) * 0.5f;
    float y = (h - boardH) * 0.5f + 30.f;

    return { x, y };
}

// Given a mouse position, determine which card index is clicked.
int UI::cardIndexAt(sf::Vector2f p, float tile, float gap) const {
    const sf::Vector2f topLeft = boardTopLeft(tile, gap);
    for (int r = 0; r < m_game.rows(); ++r) {
        for (int c = 0; c < m_game.cols(); ++c) {
            const int i = r * m_game.cols() + c;
            sf::FloatRect box(
                { topLeft.x + c * (tile + gap), topLeft.y + r * (tile + gap) },
                { tile, tile }
            );
            if (box.contains(p)) return i;
        }
    }
    return -1;
}

// Per-frame update:
// - move particles
// - update game logic while playing
// - detect win and save best score once
void UI::update(float dt) {
    updateParticles(dt);

    if (m_screen == Screen::Playing) {
        // Timer runs only until you win
        if (!m_game.isWin()) m_timeSec += dt;

        // Update cards animation (flip transitions, glow fade)
        m_game.update(dt);

        // When win happens, save best score once and switch to Win screen
        if (m_game.isWin()) {
            if (!m_winSaved) {
                m_board.updateIfBetter(diffKey(), m_timeSec, m_game.moves());
                m_winSaved = true;
                m_sfxWin.play();
            }
            m_screen = Screen::Win;
            layoutForScreen();
            updateHover(m_mouse);
        }
    }

    // Still animate cards in Win screen (glow can fade, etc.)
    if (m_screen == Screen::Win) {
        m_game.update(dt);
    }
}

// Draw everything for current frame:
// - background
// - screen content (menu/difficulty/how-to/playing/win)
void UI::draw() {
    // Keep UI layout consistent, even if window resized.
    layoutForScreen();

    drawBackground();

    if (m_screen == Screen::Menu) drawMenu();
    else if (m_screen == Screen::Difficulty) drawDifficulty();
    else if (m_screen == Screen::HowTo) drawHowTo();
    else if (m_screen == Screen::Playing) drawPlaying();
    else if (m_screen == Screen::Win) drawWin();
}

// Draw the main menu screen (title, subtitle, current difficulty, best score, buttons).
void UI::drawMenu() const {
    auto title = makeText("Memory Matching", 46);
    title.setPosition({70.f, 70.f});
    m_win.draw(title);

    auto sub = makeText("Find all pairs with minimum moves and time.", 20);
    sub.setPosition({72.f, 128.f});
    sub.setFillColor(sf::Color(210, 210, 220, 220));
    m_win.draw(sub);

    auto info = makeText("Current difficulty: " + diffKey(), 18);
    info.setPosition({72.f, 180.f});
    info.setFillColor(sf::Color(200, 200, 210, 210));
    m_win.draw(info);

    // If a best score exists for this difficulty, show it.
    if (auto best = m_board.get(diffKey())) {
        std::ostringstream ss;
        ss << "Best: " << std::fixed << std::setprecision(1) << best->bestTimeSec
           << "s, " << best->bestMoves << " moves";
        auto t = makeText(ss.str(), 18);
        t.setPosition({72.f, 206.f});
        t.setFillColor(sf::Color(200, 200, 210, 210));
        m_win.draw(t);
    }

    // Draw buttons (positions already set by layoutForScreen()).
    m_btnStart.draw(m_win);
    m_btnDifficulty.draw(m_win);
    m_btnHow.draw(m_win);
    m_btnQuit.draw(m_win);
}

// Draw the difficulty selection screen.
void UI::drawDifficulty() const {
    auto title = makeText("Difficulty", 40);
    title.setPosition({70.f, 70.f});
    m_win.draw(title);

    m_btnEasy.draw(m_win);
    m_btnMedium.draw(m_win);
    m_btnHard.draw(m_win);
    m_btnBack.draw(m_win);
}

// Draw instructions screen.
// Any click returns back to menu (handled in handleClick()).
void UI::drawHowTo() const {
    auto title = makeText("How to Play", 40);
    title.setPosition({70.f, 70.f});
    m_win.draw(title);

    // Panel behind instructions text
    RoundedRect panel({(float)m_win.getSize().x - 140.f, 260.f}, 20.f, 14);
    panel.setPosition({70.f, 160.f});
    panel.setFillColor(sf::Color(30, 30, 46, 200));
    panel.setOutlineThickness(1.f);
    panel.setOutlineColor(sf::Color(255, 255, 255, 35));
    m_win.draw(panel);

    auto t1 = makeText("Click a card to flip it.", 22);
    t1.setPosition({95.f, 190.f});
    m_win.draw(t1);

    auto t2 = makeText("Flip two cards. If they match, they stay open.", 22);
    t2.setPosition({95.f, 230.f});
    m_win.draw(t2);

    auto t3 = makeText("Try to finish with fewer moves and less time.", 22);
    t3.setPosition({95.f, 270.f});
    m_win.draw(t3);

    auto t4 = makeText("Press ESC anytime to go back.", 20);
    t4.setPosition({95.f, 320.f});
    t4.setFillColor(sf::Color(210, 210, 220, 210));
    m_win.draw(t4);

    auto hint = makeText("Click anywhere to return.", 18);
    hint.setPosition({70.f, 450.f});
    hint.setFillColor(sf::Color(200, 200, 210, 200));
    m_win.draw(hint);
}

// Draw a single card at index i.
// Uses Card::flipT to animate scale (fake 3D flip).
void UI::drawCard(int i, sf::Vector2f pos, float size) const {
    const Card& c = m_game.cards()[i];

    // Base rounded rectangle
    RoundedRect box({size, size}, 14.f, 12);
    box.setPosition(pos);

    // Determine whether we *visually* show face-up right now (flip animation)
    bool faceUp = c.visuallyFaceUp();
    if (c.state == CardState::Matched) faceUp = true;

    // Color palette for card back/face
    sf::Color backB(32, 32, 50, 230);
    sf::Color faceA(70, 120, 255, 230);
    sf::Color faceB(25, 25, 40, 235);

    // Choose fill based on faceUp state
    box.setFillColor(faceUp ? faceB : backB);
    box.setOutlineThickness(1.f);
    box.setOutlineColor(sf::Color(255, 255, 255, faceUp ? 55 : 35));

    // Flip animation: scale X shrinks in middle of flip
    float sx = c.flipScaleX();
    box.setOrigin({size * 0.5f, size * 0.5f});
    box.setPosition({pos.x + size * 0.5f, pos.y + size * 0.5f});
    box.setScale({sx, 1.f});

    m_win.draw(box);

    // If face-up, draw a simple icon + id number
    if (faceUp) {
        sf::CircleShape icon(size * 0.22f, 6);
        icon.setOrigin({icon.getRadius(), icon.getRadius()});
        icon.setPosition({pos.x + size * 0.5f, pos.y + size * 0.5f});
        icon.setFillColor(faceA);
        m_win.draw(icon);

        auto num = makeText(std::to_string((int)c.id + 1), 18);
        auto lb = num.getLocalBounds();
        num.setOrigin({lb.position.x + lb.size.x * 0.5f, lb.position.y + lb.size.y * 0.5f});
        num.setPosition({pos.x + size * 0.5f, pos.y + size * 0.5f});
        num.setFillColor(sf::Color(255, 255, 255, 235));
        m_win.draw(num);
    }

    // Glow effect when a match happens (fades out via c.matchGlow)
    if (c.matchGlow > 0.f) {
        RoundedRect glow({size + 8.f, size + 8.f}, 16.f, 12);
        glow.setOrigin({(size + 8.f) * 0.5f, (size + 8.f) * 0.5f});
        glow.setPosition({pos.x + size * 0.5f, pos.y + size * 0.5f});
        glow.setFillColor(sf::Color(0, 0, 0, 0));
        glow.setOutlineThickness(3.f);
        glow.setOutlineColor(sf::Color(120, 210, 255, clampU8(160.f * c.matchGlow)));
        m_win.draw(glow);
    }
}

// Draw the main gameplay screen:
// - title + stats
// - card grid
// - bottom buttons
// - best score line for current difficulty
void UI::drawPlaying() const {
    auto title = makeText("Playing  (" + diffKey() + ")", 26);
    title.setPosition({70.f, 60.f});
    m_win.draw(title);

    std::ostringstream ss;
    ss << "Time: " << std::fixed << std::setprecision(1) << m_timeSec << "s"
       << "   Moves: " << m_game.moves();

    auto stats = makeText(ss.str(), 18);
    stats.setPosition({72.f, 98.f});
    stats.setFillColor(sf::Color(210, 210, 220, 210));
    m_win.draw(stats);

    // Draw grid centered
    const float tile = 78.f;
    const float gap  = 14.f;
    const sf::Vector2f topLeft = boardTopLeft(tile, gap);

    for (int r = 0; r < m_game.rows(); ++r) {
        for (int c = 0; c < m_game.cols(); ++c) {
            int i = r * m_game.cols() + c;
            sf::Vector2f p{
                topLeft.x + c * (tile + gap),
                topLeft.y + r * (tile + gap)
            };
            drawCard(i, p, tile);
        }
    }

    // Gameplay buttons
    m_btnRestart.draw(m_win);
    m_btnMenu.draw(m_win);

    // Show stored best for this difficulty
    if (auto best = m_board.get(diffKey())) {
        std::ostringstream bb;
        bb << "Best: " << std::fixed << std::setprecision(1) << best->bestTimeSec
           << "s, " << best->bestMoves << " moves";
        auto bt = makeText(bb.str(), 18);
        bt.setPosition({70.f, (float)m_win.getSize().y - 124.f});
        bt.setFillColor(sf::Color(200, 200, 210, 200));
        m_win.draw(bt);
    }
}

// Draw win overlay on top of gameplay screen.
// It calls drawPlaying() first, then draws the "You Win" panel on top.
void UI::drawWin() const {
    drawPlaying();

    RoundedRect panel({520.f, 220.f}, 22.f, 14);
    panel.setPosition({(float)m_win.getSize().x * 0.5f - 260.f, 150.f});
    panel.setFillColor(sf::Color(25, 25, 40, 230));
    panel.setOutlineThickness(1.f);
    panel.setOutlineColor(sf::Color(255, 255, 255, 40));
    m_win.draw(panel);

    auto t = makeText("You Win!", 42);
    t.setPosition({(float)m_win.getSize().x * 0.5f - 110.f, 175.f});
    m_win.draw(t);

    std::ostringstream ss;
    ss << "Time: " << std::fixed << std::setprecision(1) << m_timeSec
       << "s   Moves: " << m_game.moves();
    auto s = makeText(ss.str(), 20);
    s.setPosition({(float)m_win.getSize().x * 0.5f - 190.f, 230.f});
    s.setFillColor(sf::Color(210, 210, 220, 220));
    m_win.draw(s);

    auto hint = makeText("Restart or go back to menu.", 18);
    hint.setPosition({(float)m_win.getSize().x * 0.5f - 160.f, 270.f});
    hint.setFillColor(sf::Color(200, 200, 210, 200));
    m_win.draw(hint);
}
