#include "score.hpp"
// score.cpp
// This file implements a tiny "best score" storage system.
//
// The idea:
// - For each board size (rows x cols), we want to store the best result.
// - "Best" is defined as: fewer moves is better; if moves tie, less time is better.
// - Scores are persisted in a plain text file (one score per line).

#include <fstream>   // std::ifstream, std::ofstream
#include <sstream>   // std::istringstream

// Constructor: just store the file path where scores will be saved/loaded.
ScoreStore::ScoreStore(std::string path) : m_path(std::move(path)) {}

// Compare two runs to decide which one is better.
// We treat moves as the primary metric; time breaks ties.
bool ScoreStore::better(int movesA, int secA, int movesB, int secB) {
    // If the number of moves differs, pick the smaller.
    if (movesA != movesB) return movesA < movesB;

    // If moves are equal, pick the faster time.
    return secA < secB;
}

// Read all scores from a file and return them as a vector.
// File format (space-separated):
//   rows cols moves seconds
std::vector<BestScore> ScoreStore::loadAll(const std::string& path) {
    std::vector<BestScore> out;

    // Open the file for reading.
    std::ifstream in(path);
    if (!in.is_open()) return out; // if file doesn't exist yet, just return empty

    // Read line-by-line so corrupt lines don't break everything.
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream ss(line);

        BestScore b{};
        // Try parsing 4 integers. If parsing fails, skip that line.
        if (ss >> b.rows >> b.cols >> b.moves >> b.seconds) {
            b.valid = true;        // mark record as usable
            out.push_back(b);      // store it
        }
    }

    return out;
}

// Save a list of scores back to disk.
// This overwrites the file completely (truncate).
void ScoreStore::saveAll(const std::string& path, const std::vector<BestScore>& list) {
    // Open for writing, truncating old contents.
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return; // if we can't write, silently fail

    // Write only valid records.
    for (const auto& b : list) {
        if (!b.valid) continue;

        // Same format we read in loadAll():
        // rows cols moves seconds
        out << b.rows << " " << b.cols << " " << b.moves << " " << b.seconds << "\n";
    }
}

// Get the best score for a given board size.
// If no score exists yet, returns a default (valid=false).
BestScore ScoreStore::bestFor(int rows, int cols) const {
    // Load everything (small file, so simplest approach is fine).
    auto list = loadAll(m_path);

    // Find the first match for this board size.
    for (const auto& b : list) {
        if (b.valid && b.rows == rows && b.cols == cols) return b;
    }

    // Not found => return empty/default record.
    return BestScore{};
}

// Submit a new run result for a given board size.
// If a record exists, we update it only if the new run is better.
// If no record exists, we add a new one.
void ScoreStore::submit(int rows, int cols, int moves, int seconds) {
    // Load existing records from disk.
    auto list = loadAll(m_path);

    bool found = false;

    // Try to find an existing record for the same board size.
    for (auto& b : list) {
        if (b.valid && b.rows == rows && b.cols == cols) {
            found = true;

            // Update only if the new run is better.
            if (better(moves, seconds, b.moves, b.seconds)) {
                b.moves = moves;
                b.seconds = seconds;
            }
        }
    }

    // If no record existed yet, create a new one.
    if (!found) {
        BestScore b{};
        b.rows = rows;
        b.cols = cols;
        b.moves = moves;
        b.seconds = seconds;
        b.valid = true;
        list.push_back(b);
    }

    // Persist the updated list back to disk.
    saveAll(m_path, list);
}
