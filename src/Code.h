#pragma once

#include <random>
#include <string>
#include <vector>

// A code is a string of distinct digits, e.g. "4072".

struct Feedback {
    int locked = 0;  // right digit in the right position
    int loose = 0;   // right digit in the wrong position
    bool operator==(const Feedback& o) const { return locked == o.locked && loose == o.loose; }
    bool operator!=(const Feedback& o) const { return !(*this == o); }
};

Feedback score(const std::string& secret, const std::string& guess);
bool isValidCode(const std::string& code, int length);
bool isPossibleFeedback(Feedback f, int length);
std::vector<std::string> allCodes(int length);  // every code of that length, in order
std::string randomCode(int length, std::mt19937& rng);

// Cracks a code by elimination. It keeps the list of codes that are still
// consistent with every answer so far, and each turn picks the guess whose
// worst possible answer leaves the fewest candidates (a minimax strategy).
// Once few candidates remain it also considers "probe" guesses that cannot
// be the answer themselves but split the candidates more evenly.
class Solver {
public:
    explicit Solver(int length);

    std::string nextGuess() const;  // empty if the answers contradict each other
    void record(const std::string& guess, Feedback feedback);

    std::size_t remaining() const { return candidates_.size(); }
    bool contradiction() const { return candidates_.empty(); }
    int guessesRecorded() const { return guesses_; }

private:
    std::string bestGuess() const;

    int length_;
    std::vector<std::string> candidates_;  // kept in sorted order
    int guesses_ = 0;
    std::string history_;    // the answers so far, e.g. "01;20;" (used as a cache key)
    bool ownGuesses_ = true;  // every recorded guess was this solver's own suggestion
    mutable std::string lastSuggestion_;
};
