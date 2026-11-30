// Unit tests for scoring and the solver. Run with: make test
#include <iostream>
#include <random>
#include <set>

#include "Code.h"

namespace {
int checks = 0, failures = 0;

#define CHECK(condition)                                                                      \
    do {                                                                                      \
        ++checks;                                                                             \
        if (!(condition)) {                                                                   \
            ++failures;                                                                       \
            std::cerr << __FILE__ << ':' << __LINE__ << ": check failed: " #condition << '\n'; \
        }                                                                                     \
    } while (0)

void scoresGuessesCorrectly() {
    CHECK(score("1234", "1234") == (Feedback{4, 0}));
    CHECK(score("1234", "5678") == (Feedback{0, 0}));
    CHECK(score("1234", "4321") == (Feedback{0, 4}));
    CHECK(score("1234", "1243") == (Feedback{2, 2}));
    CHECK(score("4072", "4720") == (Feedback{1, 3}));
    CHECK(score("4072", "4089") == (Feedback{2, 0}));
    CHECK(score("905", "590") == (Feedback{0, 3}));
}

void validatesCodes() {
    CHECK(isValidCode("0123", 4));
    CHECK(isValidCode("987", 3));
    CHECK(!isValidCode("1123", 4));  // repeated digit
    CHECK(!isValidCode("123", 4));   // too short
    CHECK(!isValidCode("12a4", 4));  // not a digit
}

void rejectsImpossibleFeedback() {
    CHECK(isPossibleFeedback({1, 2}, 4));
    CHECK(isPossibleFeedback({4, 0}, 4));
    CHECK(!isPossibleFeedback({3, 1}, 4));  // the fourth digit would have to be locked too
    CHECK(!isPossibleFeedback({2, 3}, 4));  // more than 4 digits
}

void generatesEveryCode() {
    CHECK(allCodes(3).size() == 720u);   // 10 x 9 x 8
    CHECK(allCodes(4).size() == 5040u);  // 10 x 9 x 8 x 7
    const auto codes = allCodes(4);
    CHECK(std::set<std::string>(codes.begin(), codes.end()).size() == codes.size());
    CHECK(codes.front() == "0123");
    std::mt19937 rng(1);
    for (int i = 0; i < 100; ++i) CHECK(isValidCode(randomCode(5, rng), 5));
}

void eliminationKeepsOnlyConsistentCodes() {
    Solver s(4);
    s.record("0123", {0, 0});  // none of 0, 1, 2, 3 are in the code
    CHECK(s.remaining() == 360u);  // 6 x 5 x 4 x 3 codes from the digits 4-9
    CHECK(!s.nextGuess().empty());
}

void guessesTheCodeOnceOnlyOneFits() {
    const std::string secret = "9805";
    Solver s(4);
    while (s.remaining() > 1) {
        const std::string g = s.nextGuess();
        s.record(g, score(secret, g));
    }
    CHECK(s.nextGuess() == secret);
}

int worstCase(int length) {
    int worst = 0;
    for (const std::string& secret : allCodes(length)) {
        Solver s(length);
        int guesses = 0;
        while (guesses < 20) {
            const std::string g = s.nextGuess();
            ++guesses;
            const Feedback f = score(secret, g);
            if (f.locked == length) break;
            s.record(g, f);
        }
        worst = std::max(worst, guesses);
    }
    return worst;
}

void cracksEveryCodeQuickly() {
    const int worst3 = worstCase(3), worst4 = worstCase(4);
    std::cout << "  worst case: " << worst3 << " guesses for 3 digits, " << worst4 << " for 4 digits\n";
    CHECK(worst3 <= 6);
    CHECK(worst4 <= 7);
}

void detectsContradictions() {
    Solver s(3);
    s.record("012", {3, 0});  // "it's 012"...
    s.record("012", {0, 0});  // ..."none of those digits"
    CHECK(s.contradiction());
    CHECK(s.nextGuess().empty());
}
}  // namespace

int main() {
    scoresGuessesCorrectly();
    validatesCodes();
    rejectsImpossibleFeedback();
    generatesEveryCode();
    eliminationKeepsOnlyConsistentCodes();
    guessesTheCodeOnceOnlyOneFits();
    cracksEveryCodeQuickly();
    detectsContradictions();

    std::cout << (failures == 0 ? "All " : "") << checks - failures << '/' << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
