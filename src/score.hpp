#pragma once
// score.hpp
// Header for the "best score" storage system.
//
// What lives here:
// - BestScore: a simple struct that represents one saved best run
// - ScoreStore: a small class that loads/saves best scores to a text file
//
// This header contains only declarations (no file I/O code here).
// The actual implementation is in score.cpp.

#include <string> // std::string
#include <vector> // std::vector

// Represents the best score for a specific board size (rows x cols).
// We store:
// - rows, cols: board dimensions
// - moves: how many moves the player used
// - seconds: how long it took (integer seconds)
// - valid: if false, this record should be treated as "no score available yet"
struct BestScore {
    int rows = 0;       // number of rows in the board
    int cols = 0;       // number of columns in the board
    int moves = 0;      // best (lowest) number of moves
    int seconds = 0;    // best (lowest) time in seconds
    bool valid = false; // whether this struct currently holds a real score
};

// Handles reading/writing best scores to a file.
// File format is plain text (one record per line), which makes it easy to debug.
class ScoreStore {
public:
    // Create a score store that reads/writes from "path".
    // If you don’t pass anything, it uses "best_scores.txt" in the working directory.
    explicit ScoreStore(std::string path = "best_scores.txt");

    // Return the best score for a particular board size.
    // If none exists, returns BestScore{... valid=false }.
    BestScore bestFor(int rows, int cols) const;

    // Submit a new run for a board size.
    // If it's better than the stored best, it replaces the stored one.
    void submit(int rows, int cols, int moves, int seconds);

private:
    // Path to the text file that stores the results.
    std::string m_path;

    // Compare two results and return true if (movesA, secA) is better than (movesB, secB).
    // Rule: lower moves wins; time breaks ties.
    static bool better(int movesA, int secA, int movesB, int secB);

    // Load all saved best scores from a file into memory.
    static std::vector<BestScore> loadAll(const std::string& path);

    // Save the list of best scores back to the file (overwrites old contents).
    static void saveAll(const std::string& path, const std::vector<BestScore>& list);
};
