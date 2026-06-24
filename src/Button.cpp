// Button.cpp
// This file implements the Button class.
// A Button is basically:
//   1) a rounded rectangle background (RoundedRect)
//   2) a text label (sf::Text)
// It also tracks a simple hover state so the color can change when the mouse is over it.

#include "Button.hpp"   // Button class + its members
#include <cstdint>      // std::uint8_t (used for alpha conversion)

Button::Button(const sf::Font& font, const std::string& text, unsigned int size)
    // Create the rounded rectangle "box" with a default size and corner styling:
    //  - {280,56}   => button width/height
    //  - 16.f       => corner radius
    //  - 10         => number of points per corner arc (higher = smoother)
    : m_box({280.f, 56.f}, 16.f, 10),
      // Create the label text using the given font, string, and character size.
      m_label(font, text, size)
{
    // Set label color (default text color from Button.hpp).
    m_label.setFillColor(m_textColor);

    // Position the label at the center of the box.
    layout();
}

// Set the top-left position of the button box and re-center the label.
void Button::setPosition(sf::Vector2f p) {
    m_box.setPosition(p);
    layout();
}

// Change the size of the button box and re-center the label.
void Button::setSize(sf::Vector2f s) {
    m_box.setSize(s);
    layout();
}

// Change the label text and re-center it (text width changes).
void Button::setText(const std::string& t) {
    m_label.setString(t);
    layout();
}

// Set normal background color, hover background color, and text color.
void Button::setColors(sf::Color normalBg, sf::Color hoverBg, sf::Color text) {
    m_bgNormal = normalBg;
    m_bgHover = hoverBg;
    m_textColor = text;

    // Update label color immediately.
    m_label.setFillColor(m_textColor);
}

// True if the given point lies inside the button's rectangle area.
bool Button::contains(sf::Vector2f p) const {
    return m_box.getGlobalBounds().contains(p);
}

// Update hover state based on current mouse position.
// UI calls this whenever the mouse moves.
void Button::updateHover(sf::Vector2f mouse) {
    m_hover = contains(mouse);
}

// Draw button background + label.
// Note: This method is const, so we copy m_box into a local 'box' and tint it.
// (We don't want draw() to mutate the actual stored shape.)
void Button::draw(sf::RenderTarget& rt) const {
    // Make a copy so we can change colors/outlines without changing the original.
    RoundedRect box = m_box;

    // Background depends on hover state.
    box.setFillColor(m_hover ? m_bgHover : m_bgNormal);

    // Thin outline for a nice UI border.
    box.setOutlineThickness(1.f);

    // Slightly stronger outline alpha when hovered.
    const auto a = static_cast<std::uint8_t>(m_hover ? 90 : 55);
    box.setOutlineColor(sf::Color(255, 255, 255, a));

    // Draw background then label on top.
    rt.draw(box);
    rt.draw(m_label);
}

// Layout helper: center the label inside the button box.
// This is called whenever the box moves/resizes or the label text changes.
void Button::layout() {
    // Button bounds in world space (includes position).
    const auto b = m_box.getGlobalBounds();

    // Text bounds in local space (depends on characters, font, and size).
    const auto tb = m_label.getLocalBounds();

    // Put the origin at the center of the label bounds
    // so positioning becomes easy (we just place it at the box center).
    m_label.setOrigin({
        tb.position.x + tb.size.x * 0.5f,
        tb.position.y + tb.size.y * 0.5f
    });

    // Set label position to center of the box.
    m_label.setPosition({
        b.position.x + b.size.x * 0.5f,
        b.position.y + b.size.y * 0.5f
    });
}
