// Scoreboard.cpp
// Implements the Scoreboard class.
//
// Scoreboard is a lightweight "best score" manager used by the UI.
// It stores best results per difficulty key (like "4x4", "6x6").
//
// File format (scores.txt):
//   <key> <bestTimeSec> <bestMoves>
// Example:
//   4x4 12.5 18
//   6x6 44.2 60

#include "Scoreboard.hpp"
#include <fstream>   // std::ifstream, std::ofstream
#include <sstream>   // std::istringstream

// Constructor: just store the filename that we will load/save.
Scoreboard::Scoreboard(const std::string& file) : m_file(file) {}

// Load scores from disk into the in-memory map.
// This clears any previous data and rebuilds it from the file.
void Scoreboard::load() {
    // Start clean every time we load (avoids duplicates / stale values)
    m_map.clear();

    // Open the score file for reading
    std::ifstream in(m_file);

    // If file doesn't exist yet, that's fine (no saved scores yet).
    if (!in) return;

    std::string line;
    while (std::getline(in, line)) {
        // Parse one line: key time moves
        std::istringstream ss(line);

        std::string key;
        float t;
        int m;

        // If the line is malformed, skip it safely.
        if (!(ss >> key >> t >> m)) continue;

        // Build an entry and store it in the map under its key.
        // If the key already exists, this overwrites it (latest wins).
        ScoreEntry e;
        e.bestTimeSec = t;
        e.bestMoves = m;
        e.valid = true;

        m_map[key] = e;
    }
}

// Save the current in-memory map back to disk.
// This overwrites the file every time (simple and safe).
void Scoreboard::save() const {
    // Open output file, truncating (clearing) previous contents.
    std::ofstream out(m_file, std::ios::trunc);

    // If we can't open the file (permissions, etc.), do nothing.
    if (!out) return;

    // Write each entry as: key time moves
    for (const auto& kv : m_map) {
        const auto& key = kv.first;
        const auto& e = kv.second;

        // Ignore invalid entries (shouldn’t happen much, but safe).
        if (!e.valid) continue;

        out << key << " " << e.bestTimeSec << " " << e.bestMoves << "\n";
    }
}

// Return the saved best score for a key.
// We return std::optional so caller can easily check "do we have one?"
std::optional<ScoreEntry> Scoreboard::get(const std::string& key) const {
    // Look up the key in our map
    auto it = m_map.find(key);

    // Not found -> no saved score for that difficulty
    if (it == m_map.end()) return std::nullopt;

    // Found but marked invalid -> treat it as "no score"
    if (!it->second.valid) return std::nullopt;

    // Return a copy of the stored entry
    return it->second;
}

// Update the best score for a key if the new run is better.
// Rule used here:
// - Lower time is better
// - If time ties exactly, lower moves wins
void Scoreboard::updateIfBetter(const std::string& key, float timeSec, int moves) {
    auto it = m_map.find(key);

    // If there's no existing score, or it isn't valid, store this run immediately.
    if (it == m_map.end() || !it->second.valid) {
        // Brace-init: bestTimeSec=timeSec, bestMoves=moves, valid=true
        m_map[key] = { timeSec, moves, true };

        // Persist to file right away so the best score is not lost on crash/close.
        save();
        return;
    }

    // Reference so we can modify the stored entry directly
    ScoreEntry& cur = it->second;

    // Decide if this run beats the current best
    bool better = false;

    if (timeSec < cur.bestTimeSec) {
        better = true;
    } else if (timeSec == cur.bestTimeSec && moves < cur.bestMoves) {
        better = true;
    }

    // If better, overwrite and save to disk
    if (better) {
        cur.bestTimeSec = timeSec;
        cur.bestMoves = moves;
        cur.valid = true;

        save();
    }
}
