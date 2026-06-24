// Button.hpp
// Header for a simple UI Button used in the game.
//
// What a Button contains:
//   - a RoundedRect (our custom shape) as the background
//   - an sf::Text label on top
//   - a hover flag so it can change color when the mouse is over it
//
// The UI code typically does this flow:
//   1) Create buttons with a font + label text
//   2) setPosition / setSize as needed (depends on screen/menu layout)
//   3) Every mouse move: updateHover(mousePos)
//   4) Every frame: draw(window)

#pragma once

#include <SFML/Graphics.hpp> // sf::Text, sf::Color, sf::RenderTarget, sf::Vector2f
#include <string>            // std::string
#include "RoundedRect.hpp"   // our rounded rectangle shape used as the button box

class Button {
public:
    // Constructor:
    // - needs a font reference (SFML text needs a font)
    // - the button caption (text)
    // - optional font size (default 22)
    Button(const sf::Font& font, const std::string& text, unsigned int size = 22);

    // Move the button (top-left position of the box).
    // Also re-centers the label.
    void setPosition(sf::Vector2f p);

    // Resize the button background box.
    // Also re-centers the label.
    void setSize(sf::Vector2f s);

    // Change the displayed text.
    // Also re-centers the label (because text width changes).
    void setText(const std::string& t);

    // Customize colors:
    // - normal background (when not hovered)
    // - hover background (when hovered)
    // - text color
    void setColors(sf::Color normalBg, sf::Color hoverBg, sf::Color text);

    // Hit test: checks whether a point (usually mouse position) is inside the button area.
    bool contains(sf::Vector2f p) const;

    // Updates internal hover state (true if mouse is inside button).
    void updateHover(sf::Vector2f mouse);

    // Draws the button (background + text) to any SFML render target (window, texture, etc.).
    void draw(sf::RenderTarget& rt) const;

private:
    // Background shape (rounded rectangle).
    RoundedRect m_box;

    // The label text drawn on top of the background.
    sf::Text m_label;

    // Default colors (can be changed via setColors()).
    sf::Color m_bgNormal{ 40, 40, 55, 220 };   // background when not hovered
    sf::Color m_bgHover { 70, 70, 95, 235 };   // background when hovered
    sf::Color m_textColor{ 240, 240, 245, 255 }; // label color

    // Hover state (updated via updateHover()).
    bool m_hover{ false };

    // Internal helper: centers the label inside the box.
    // Called after position/size/text changes.
    void layout();
};
