// Vault Cracker: a code-breaking logic game for the terminal.
// Crack the vault's secret code from LOCKED / LOOSE clues, or think of a code
// yourself and watch the vault's AI crack it.
#include <algorithm>
#include <cctype>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>

#include "Code.h"
#include "Terminal.h"

namespace {

std::mt19937 rng(std::random_device{}());

std::string trim(const std::string& s) {
    const auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

bool readLine(std::string& line) {
    if (!std::getline(std::cin, line)) return false;
    line = trim(line);
    std::transform(line.begin(), line.end(), line.begin(), [](unsigned char c) { return std::tolower(c); });
    return true;
}

// Returns a number in [low, high], or -1 if input ended.
int askNumber(const std::string& prompt, int low, int high) {
    while (true) {
        std::cout << prompt << std::flush;
        std::string line;
        if (!readLine(line)) return -1;
        try {
            std::size_t used = 0;
            const int value = std::stoi(line, &used);
            if (used == line.size() && value >= low && value <= high) return value;
        } catch (const std::exception&) {
        }
        std::cout << "  Please enter a number from " << low << " to " << high << ".\n";
    }
}

std::string pins(Feedback f, int length) {
    std::string out = "[";
    out += std::string(term::GREEN) + std::string(static_cast<std::size_t>(f.locked), '#') + term::RESET;
    out += std::string(term::YELLOW) + std::string(static_cast<std::size_t>(f.loose), 'o') + term::RESET;
    out += std::string(term::GRAY) + std::string(static_cast<std::size_t>(length - f.locked - f.loose), '-') + term::RESET;
    return out + "]";
}

std::string spaced(const std::string& code) {
    std::string out;
    for (char c : code) {
        if (!out.empty()) out += ' ';
        out += c;
    }
    return out;
}

void title() {
    std::cout << "\n  " << term::BOLD << term::CYAN << "V A U L T   C R A C K E R" << term::RESET << '\n'
              << "  " << term::GRAY << "a code-breaking game of logic and deduction" << term::RESET << "\n";
}

void howToPlay() {
    std::cout << "\n" << term::BOLD << "How to play" << term::RESET << "\n"
              << "  The vault is locked by a secret code of different digits, for example 4 0 7 2.\n"
              << "  After each guess the lock tells you how close you are:\n\n"
              << "    " << term::GREEN << "#" << term::RESET << " LOCKED  a correct digit in the correct position\n"
              << "    " << term::YELLOW << "o" << term::RESET << " LOOSE   a correct digit in the wrong position\n"
              << "    " << term::GRAY << "-" << term::RESET << "         a digit that isn't in the code at all\n\n"
              << "  Example: the code is 4072 and you guess 4720.\n"
              << "    4 is LOCKED; 7, 2 and 0 are all in the code but in the wrong places: 1 locked, 3 loose "
              << pins({1, 3}, 4) << "\n\n"
              << "  The clues don't say WHICH digits are locked, so you have to reason it out.\n"
              << "  Open the vault before you run out of attempts.\n";
}

void playerCracks() {
    std::cout << "\n  1) Easy    3 digits, 10 attempts\n  2) Normal  4 digits, 10 attempts\n  3) Hard    5 digits, 12 attempts\n";
    const int difficulty = askNumber("Choose a difficulty: ", 1, 3);
    if (difficulty < 0) return;
    const int length = difficulty + 2;
    const int maxAttempts = difficulty == 3 ? 12 : 10;
    const std::string secret = randomCode(length, rng);
    Solver tracker(length);  // counts how many codes are still possible after each clue
    bool hintUsed = false;

    std::cout << "\nThe vault has a " << length << "-digit code with no repeated digits. Type 'hint' once per game, or 'quit'.\n";
    for (int attempt = 1; attempt <= maxAttempts; ++attempt) {
        std::string guess;
        while (true) {
            std::cout << "\nAttempt " << attempt << '/' << maxAttempts << " > " << std::flush;
            if (!readLine(guess)) return;
            guess.erase(std::remove(guess.begin(), guess.end(), ' '), guess.end());
            if (guess == "quit") {
                std::cout << "The code was " << term::BOLD << spaced(secret) << term::RESET << ".\n";
                return;
            }
            if (guess == "hint") {
                if (hintUsed) {
                    std::cout << "  You've already used your hint.\n";
                } else {
                    std::uniform_int_distribution<int> pos(0, length - 1);
                    const int i = pos(rng);
                    std::cout << "  Hint: position " << i + 1 << " is " << term::BOLD << secret[static_cast<std::size_t>(i)]
                              << term::RESET << ". (Your score will be halved.)\n";
                    hintUsed = true;
                }
                continue;
            }
            if (isValidCode(guess, length)) break;
            std::cout << "  Enter exactly " << length << " different digits, like " << randomCode(length, rng) << ".\n";
        }

        const Feedback f = score(secret, guess);
        tracker.record(guess, f);
        std::cout << "  " << term::BOLD << spaced(guess) << term::RESET << "   " << pins(f, length) << "   " << f.locked
                  << " locked, " << f.loose << " loose" << term::GRAY << "   (" << tracker.remaining()
                  << (tracker.remaining() == 1 ? " code fits" : " codes still fit") << ")" << term::RESET << '\n';

        if (f.locked == length) {
            int points = (maxAttempts - attempt + 1) * 100 * difficulty;
            if (hintUsed) points /= 2;
            std::cout << "\n  " << term::BOLD << term::GREEN << "*** VAULT OPEN ***" << term::RESET << "  Cracked in "
                      << attempt << (attempt == 1 ? " attempt" : " attempts") << ". Score: " << points << '\n';
            return;
        }
    }
    std::cout << "\n  " << term::BOLD << term::RED << "ALARM!" << term::RESET << " Out of attempts. The code was "
              << term::BOLD << spaced(secret) << term::RESET << ".\n";
}

bool readFeedback(int length, Feedback& f) {
    while (true) {
        std::cout << "  Locked and loose? (e.g. 1 2) > " << std::flush;
        std::string line;
        if (!readLine(line)) return false;
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream in(line);
        if (line.size() == 2 && std::isdigit(static_cast<unsigned char>(line[0])) &&
            std::isdigit(static_cast<unsigned char>(line[1]))) {
            f = {line[0] - '0', line[1] - '0'};
        } else if (!(in >> f.locked >> f.loose)) {
            std::cout << "  Type two numbers: how many are locked, then how many are loose.\n";
            continue;
        }
        if (isPossibleFeedback(f, length)) return true;
        std::cout << "  That combination isn't possible for a " << length << "-digit code. Check again.\n";
    }
}

void aiCracks() {
    const int length = askNumber("\nHow many digits will your code have? (3-5) ", 3, 5);
    if (length < 0) return;
    std::cout << "\nThink of a " << length << "-digit code with no repeated digits and write it down. Don't tell me!\n"
              << "For each guess, tell me how many digits are LOCKED (right place) and LOOSE (wrong place).\n";

    Solver solver(length);
    while (true) {
        const std::string guess = solver.nextGuess();
        if (guess.empty()) {
            std::cout << "\n  " << term::RED << "Those answers contradict each other." << term::RESET
                      << " No code fits all of them. One answer must have been off.\n";
            return;
        }
        std::cout << "\nGuess " << solver.guessesRecorded() + 1 << ": " << term::BOLD << term::CYAN << spaced(guess)
                  << term::RESET << term::GRAY << "   (" << solver.remaining()
                  << (solver.remaining() == 1 ? " possible code)" : " possible codes)") << term::RESET << '\n';
        Feedback f;
        if (!readFeedback(length, f)) return;
        if (f.locked == length) {
            std::cout << "\n  " << term::BOLD << term::GREEN << "Cracked it in " << solver.guessesRecorded() + 1
                      << " guesses!" << term::RESET << " Your code was " << spaced(guess) << ".\n";
            return;
        }
        solver.record(guess, f);
    }
}

void statistics() {
    const int length = askNumber("\nSimulate every possible code of length 3 or 4: ", 3, 4);
    if (length < 0) return;
    const auto codes = allCodes(length);
    std::cout << "The AI will now crack all " << codes.size() << " codes...\n" << std::flush;

    const auto start = std::chrono::steady_clock::now();
    std::map<int, int> histogram;
    long long total = 0;
    for (const std::string& secret : codes) {
        Solver solver(length);
        int guesses = 0;
        while (guesses < 20) {
            const std::string guess = solver.nextGuess();
            ++guesses;
            const Feedback f = score(secret, guess);
            if (f.locked == length) break;
            solver.record(guess, f);
        }
        ++histogram[guesses];
        total += guesses;
    }
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    const int peak = std::max_element(histogram.begin(), histogram.end(),
                                      [](const auto& a, const auto& b) { return a.second < b.second; })->second;
    std::cout << '\n';
    for (const auto& [guesses, count] : histogram) {
        const int bar = std::max(1, count * 40 / peak);
        std::cout << "  " << std::setw(2) << guesses << (guesses == 1 ? " guess   " : " guesses ") << term::CYAN << std::string(static_cast<std::size_t>(bar), '#')
                  << term::RESET << ' ' << count << '\n';
    }
    std::cout << std::fixed << std::setprecision(3) << "\n  Average: " << static_cast<double>(total) / static_cast<double>(codes.size())
              << " guesses   Worst case: " << histogram.rbegin()->first << " guesses   (" << std::setprecision(1) << seconds
              << " s)\n";
}

}  // namespace

int main() {
    term::Session session(false);
    title();
    while (true) {
        std::cout << "\n  1) Crack the vault\n  2) Let the vault crack YOUR code\n  3) Watch the AI solve every possible code\n"
                  << "  4) How to play\n  0) Quit\n";
        const int choice = askNumber("> ", 0, 4);
        switch (choice) {
            case 1: playerCracks(); break;
            case 2: aiCracks(); break;
            case 3: statistics(); break;
            case 4: howToPlay(); break;
            default:
                std::cout << "\nThe vault door swings shut. Goodbye!\n";
                return 0;
        }
    }
}
