#pragma once
// RoundedRect.hpp
// A simple rounded-rectangle shape implemented as an sf::ConvexShape.
//
// SFML does not ship with a built-in rounded rectangle.
// The usual workaround is: approximate the rounded corners using many points,
// then feed those points to sf::ConvexShape.
//
// This class builds a rectangle where each corner is an arc made of `cornerPoints`
// points. More points = smoother corners, fewer points = more polygon-like.

#include <SFML/Graphics.hpp>  // sf::ConvexShape, sf::Vector2f
#include <cmath>              // std::sin, std::cos
#include <algorithm>          // std::min, std::max

class RoundedRect : public sf::ConvexShape {
public:
    // Default constructor:
    // Leaves size/radius as 0, so it won't render anything until you set them.
    RoundedRect() = default;

    // Convenience constructor:
    // Builds a rounded rectangle immediately from size + radius.
    // cornerPoints controls how smooth each corner arc is.
    RoundedRect(sf::Vector2f size, float radius, int cornerPoints = 10) {
        setSize(size);
        setRadius(radius);
        setCornerPointCount(cornerPoints);
        rebuild(); // create points for the convex shape
    }

    // Set rectangle size. Negative sizes don't make sense, so we clamp to 0.
    // Any change to geometry requires rebuilding the points.
    void setSize(sf::Vector2f s) {
        m_size = { std::max(0.f, s.x), std::max(0.f, s.y) };
        rebuild();
    }

    // Set corner radius. Radius can't be negative, so clamp to 0.
    // Any change to geometry requires rebuilding the points.
    void setRadius(float r) {
        m_radius = std::max(0.f, r);
        rebuild();
    }

    // Set how many points will be used to approximate each corner arc.
    // Minimum 2 points, otherwise you can't form an arc.
    void setCornerPointCount(int n) {
        m_cornerPoints = std::max(2, n);
        rebuild();
    }

    // Read-only accessors for current settings.
    sf::Vector2f getSize() const { return m_size; }
    float getRadius() const { return m_radius; }

private:
    // Stored geometry parameters.
    sf::Vector2f m_size{ 0.f, 0.f }; // width/height of the rectangle
    float m_radius{ 0.f };           // corner radius
    int m_cornerPoints{ 10 };        // points per corner arc

    // Rebuilds the convex polygon points based on m_size, m_radius, m_cornerPoints.
    // The shape is built by concatenating 4 corner arcs:
    //   top-right, bottom-right, bottom-left, top-left
    void rebuild() {
        const float w = m_size.x;
        const float h = m_size.y;

        // If size is invalid or empty, remove all points (shape becomes invisible).
        if (w <= 0.f || h <= 0.f) {
            setPointCount(0);
            return;
        }

        // Radius can't be bigger than half the shortest dimension,
        // otherwise arcs would overlap weirdly.
        float r = std::min(m_radius, std::min(w, h) * 0.5f);

        // We build 4 arcs, each made of `cp` points => total points = 4 * cp.
        const int cp = m_cornerPoints;
        const int count = cp * 4;
        setPointCount(count);

        // Helper lambda that fills `cp` points for a corner arc.
        //
        // center: where the arc is centered
        // startAngleDeg/endAngleDeg: arc sweep (in degrees)
        // baseIndex: where to start writing points in the convex shape array
        auto arc = [&](sf::Vector2f center, float startAngleDeg, float endAngleDeg, int baseIndex) {
            // Convert degrees to radians because sin/cos expect radians.
            const float start = startAngleDeg * 3.1415926535f / 180.f;
            const float end   = endAngleDeg   * 3.1415926535f / 180.f;

            for (int i = 0; i < cp; ++i) {
                // t goes from 0..1 across the arc.
                // (cp == 1) check is technically unnecessary because cp >= 2,
                // but it doesn't hurt and keeps the math safe.
                float t = (cp == 1) ? 0.f : (float)i / (float)(cp - 1);

                // Linear interpolation of angle from start -> end.
                float a = start + (end - start) * t;

                // Convert polar (radius r, angle a) into x/y around center.
                sf::Vector2f p{ center.x + std::cos(a) * r, center.y + std::sin(a) * r };

                // Store the point in the convex polygon.
                setPoint(baseIndex + i, p);
            }
        };

        // Fill arcs in clockwise order.
        // Angles are chosen so that each corner sweeps 90 degrees.
        arc({ w - r, r },       -90.f,   0.f, 0 * cp); // top-right
        arc({ w - r, h - r },     0.f,  90.f, 1 * cp); // bottom-right
        arc({ r, h - r },        90.f, 180.f, 2 * cp); // bottom-left
        arc({ r, r },           180.f, 270.f, 3 * cp); // top-left
    }
};
