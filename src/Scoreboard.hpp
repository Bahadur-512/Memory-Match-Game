// Scoreboard.hpp
// Declares the Scoreboard class.
//
// Purpose:
// - Keep track of the "best" result for each difficulty setting.
// - Difficulty is stored as a string key like "4x4", "6x6", "8x8".
// - Best result here is primarily based on time, with moves as a tiebreaker.
// - Data is persisted to a plain text file (default: scores.txt).

#pragma once

#include <string>         // std::string for filenames and difficulty keys
#include <unordered_map>  // std::unordered_map for fast key -> score lookup
#include <optional>       // std::optional to represent "maybe we have a score"

// A single saved score entry for one difficulty key.
struct ScoreEntry {
    // Best completion time (seconds) recorded for this key.
    float bestTimeSec{0.f};

    // Best number of moves recorded for this key.
    int bestMoves{0};

    // If false, this entry should be treated as "not set".
    // (Useful when we want to store something but still mark as empty.)
    bool valid{false};
};

// Scoreboard manages a map of difficulty -> best score,
// and handles loading/saving them to a file.
class Scoreboard {
public:
    // Create a scoreboard tied to a file on disk.
    // If you don't pass a filename, it defaults to "scores.txt".
    explicit Scoreboard(const std::string& file = "scores.txt");

    // Read scores from the file into memory (m_map).
    // If the file doesn't exist, it just leaves the map empty.
    void load();

    // Write all current scores (m_map) back to the file.
    // This overwrites the file each time.
    void save() const;

    // Get the best score for a difficulty key (ex: "4x4").
    // Returns std::nullopt if there is no saved score for that key.
    std::optional<ScoreEntry> get(const std::string& key) const;

    // Compare the new result against the stored best for this key.
    // If the new result is better, update the stored entry and save to disk.
    void updateIfBetter(const std::string& key, float timeSec, int moves);

private:
    // Path to the score file on disk (ex: "scores.txt").
    std::string m_file;

    // In-memory cache: difficulty key -> best score entry.
    std::unordered_map<std::string, ScoreEntry> m_map;
};
