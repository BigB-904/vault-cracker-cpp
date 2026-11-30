# Vault Cracker

A code-breaking logic game for the terminal, written in C++17 with no external libraries.

The vault is sealed with a secret code of different digits. Every guess tells you how many digits are **locked** (right digit, right place) and how many are **loose** (right digit, wrong place), but not *which* ones. Reason it out before the alarm goes off.

Then turn the tables: think of a code yourself and watch the vault's AI crack it. It has never needed more than 7 guesses for a 4-digit code.

```
Attempt 1/10 >   0 1 2 3   [ooo-]   0 locked, 3 loose   (264 codes still fit)
Attempt 2/10 >   4 5 6 7   [----]   0 locked, 0 loose   (88 codes still fit)
Attempt 3/10 >   8 9 0 1   [oo--]   0 locked, 2 loose   (22 codes still fit)
```

## Game modes

1. **Crack the vault.** Easy (3 digits), Normal (4) or Hard (5). After each clue the game shows how many codes still fit everything you've learned, so you can see how much each guess narrowed it down. One hint per game, at the cost of half your score.
2. **Let the vault crack your code.** You pick a secret code, the AI guesses, and you answer with locked/loose counts. It catches impossible answers and contradictions, so you can't cheat.
3. **Watch the AI solve every possible code.** It cracks all 720 three-digit or 5040 four-digit codes and prints a histogram:

```
   1 guess   # 1
   2 guesses # 5
   3 guesses # 41
   4 guesses ######### 517
   5 guesses ######################################## 2149
   6 guesses ####################################### 2133
   7 guesses ### 194

  Average: 5.378 guesses   Worst case: 7 guesses   (1.4 s)
```

## How the AI thinks

A real game against the AI, with the secret code 4 0 7 2:

```
Guess 1: 0 1 2 3   (5040 possible codes)   -> 0 locked, 2 loose
Guess 2: 1 4 3 5   (1260 possible codes)   -> 0 locked, 1 loose
Guess 3: 2 5 1 4   (304 possible codes)    -> 0 locked, 2 loose
Guess 4: 4 2 6 0   (60 possible codes)     -> 1 locked, 2 loose
Guess 5: 4 0 7 2   (8 possible codes)      -> Cracked it in 5 guesses!
```

1. **Elimination.** The AI starts with every possible code. After each answer, it throws away every code that would *not* have produced that same answer. What's left is exactly the set of codes consistent with everything it knows.
2. **Minimax.** For each guess it could make, it works out how the remaining codes would split across every possible answer, and looks at the worst case: the biggest group. It picks the guess whose worst case is smallest, so even the unluckiest answer narrows things down a lot.
3. **Probe guesses.** Once 500 or fewer codes remain, it also considers guesses that *can't* be the answer themselves but split the remaining codes more evenly. This brought the worst case for 4-digit codes down from 8 to 7. On a tie, it prefers a guess that could win outright.
4. **Memoization.** The AI is deterministic: its next guess depends only on the answers so far. Each decision is cached under that answer history, which is why solving all 5040 codes takes about a second.

## Build and run

**Linux, macOS or WSL**

```bash
git clone https://github.com/BigB-904/vault-cracker-cpp.git
cd vault-cracker-cpp
make
./vault-cracker
make test        # unit tests, including "the AI cracks every code within 7 guesses"
```

**Windows** (Visual Studio or any CMake setup)

```bash
cmake -S . -B build
cmake --build build --config Release
build\Release\vault-cracker.exe
```

Or compile directly: `g++ -std=c++17 -O2 src/*.cpp -o vault-cracker`

## Project structure

```
src/
  Code.h / Code.cpp          scoring, code generation and the Solver
  Terminal.h / Terminal.cpp  ANSI colours on Windows and POSIX terminals
  main.cpp                   menus and game modes
tests/
  tests.cpp                  scoring, validation, elimination, worst-case and contradiction tests
```

## Ideas to extend

- Allow repeated digits (scoring then needs a per-digit count instead of a simple yes/no)
- A letters mode that uses words from a dictionary
- A daily vault: the same code for everyone, seeded from the date
- Compare strategies: random consistent guess vs. minimax vs. maximising expected information

## License

[MIT](LICENSE)
