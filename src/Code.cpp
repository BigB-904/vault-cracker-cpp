#include "Code.h"

#include <algorithm>
#include <climits>
#include <map>
#include <utility>

Feedback score(const std::string& secret, const std::string& guess) {
    Feedback f;
    bool inSecret[10] = {};
    for (char c : secret) inSecret[c - '0'] = true;
    for (std::size_t i = 0; i < guess.size() && i < secret.size(); ++i) {
        if (guess[i] == secret[i]) ++f.locked;
        else if (inSecret[guess[i] - '0']) ++f.loose;
    }
    return f;
}

bool isValidCode(const std::string& code, int length) {
    if (static_cast<int>(code.size()) != length) return false;
    bool seen[10] = {};
    for (char c : code) {
        if (c < '0' || c > '9' || seen[c - '0']) return false;
        seen[c - '0'] = true;
    }
    return true;
}

bool isPossibleFeedback(Feedback f, int length) {
    if (f.locked < 0 || f.loose < 0 || f.locked + f.loose > length) return false;
    // With distinct digits, if every digit but one is locked and the last is
    // present too, it must also be in the right place.
    return !(f.locked == length - 1 && f.loose == 1);
}

namespace {
void buildCodes(int length, std::string& current, bool used[10], std::vector<std::string>& out) {
    if (static_cast<int>(current.size()) == length) {
        out.push_back(current);
        return;
    }
    for (int d = 0; d <= 9; ++d) {
        if (used[d]) continue;
        used[d] = true;
        current.push_back(static_cast<char>('0' + d));
        buildCodes(length, current, used, out);
        current.pop_back();
        used[d] = false;
    }
}

// The solver is deterministic: its next guess depends only on the answers it
// has received so far. Caching guesses by that answer history means each
// decision is computed once, which makes solving every possible code fast.
std::map<std::string, std::string>& guessCache() {
    static std::map<std::string, std::string> cache;
    return cache;
}

const std::vector<std::string>& codesOfLength(int length) {
    static std::map<int, std::vector<std::string>> codes;
    auto it = codes.find(length);
    if (it == codes.end()) it = codes.emplace(length, allCodes(length)).first;
    return it->second;
}

constexpr std::size_t PROBE_THRESHOLD = 500;  // consider non-candidate guesses below this many candidates
}  // namespace

std::vector<std::string> allCodes(int length) {
    std::vector<std::string> codes;
    std::string current;
    bool used[10] = {};
    buildCodes(length, current, used, codes);
    return codes;
}

std::string randomCode(int length, std::mt19937& rng) {
    std::string digits = "0123456789";
    std::shuffle(digits.begin(), digits.end(), rng);
    return digits.substr(0, static_cast<std::size_t>(length));
}

Solver::Solver(int length) : length_(length), candidates_(allCodes(length)) {}

std::string Solver::nextGuess() const {
    if (candidates_.empty()) return lastSuggestion_ = "";
    // Every opening is equally good (all codes are symmetric before any answer),
    // and with one or two candidates left, guessing one of them is optimal.
    if (guesses_ == 0 || candidates_.size() <= 2) return lastSuggestion_ = candidates_.front();

    if (ownGuesses_) {
        const std::string key = std::to_string(length_) + '|' + history_;
        auto& cache = guessCache();
        auto it = cache.find(key);
        if (it != cache.end()) return lastSuggestion_ = it->second;
        return lastSuggestion_ = cache[key] = bestGuess();
    }
    return lastSuggestion_ = bestGuess();
}

std::string Solver::bestGuess() const {
    // Candidates are tried first so that, on a tie, a guess that might win outright is preferred
    std::vector<const std::string*> pool;
    for (const std::string& c : candidates_) pool.push_back(&c);
    if (candidates_.size() <= PROBE_THRESHOLD) {
        for (const std::string& code : codesOfLength(length_))
            if (!std::binary_search(candidates_.begin(), candidates_.end(), code)) pool.push_back(&code);
    }

    const int buckets = (length_ + 1) * (length_ + 1);
    std::vector<int> counts(static_cast<std::size_t>(buckets));
    int bestWorst = INT_MAX;
    const std::string* best = pool.front();

    for (const std::string* guess : pool) {
        std::fill(counts.begin(), counts.end(), 0);
        int worst = 0;
        for (const std::string& secret : candidates_) {
            const Feedback f = score(secret, *guess);
            const int c = ++counts[static_cast<std::size_t>(f.locked * (length_ + 1) + f.loose)];
            worst = std::max(worst, c);
            if (worst >= bestWorst) break;  // already no better than the best found: skip the rest
        }
        if (worst < bestWorst) {
            bestWorst = worst;
            best = guess;
        }
    }
    return *best;
}

void Solver::record(const std::string& guess, Feedback feedback) {
    if (guess != lastSuggestion_) ownGuesses_ = false;  // the cache only applies to the solver's own line of play
    history_ += std::to_string(feedback.locked) + std::to_string(feedback.loose) + ';';
    ++guesses_;
    candidates_.erase(std::remove_if(candidates_.begin(), candidates_.end(),
                                     [&](const std::string& c) { return score(c, guess) != feedback; }),
                      candidates_.end());
}
